/*
 * main.c - DANAboy: Game Boy emulator (gb6 core) for the AlphaSmart Dana,
 * running without an operating system. Replaces gb6's Mac frontend (system6/).
 *
 * The .gb ROM comes from one of the two SD cards (the first .GB in the
 * root directory, sdcard.c) or, when it is appended to kernel.img
 * (tools/pack_rom.py), from there: start.S moves it to ROM_ADDR.
 *
 * Copyright (C) 2026 DANAboy. GPLv3 or later (see COPYING).
 */
#include "hw.h"
#include "app.h"
#include "gb_port.h"
#include "sound.h"
#include "sdcard.h"
#include "port/stdio.h"
#include "port/string.h"

#include "types.h"
#include "dmg.h"
#include "lcd.h"
#include "rom.h"
#include "mbc.h"
#include "audio.h"
#include "rom_patches.h"
#include "../system6/jit.h"
#include "arena.h"
#include "settings.h"

/* 1:1 Game Boy image in the center of the screen (see README). */
#define GB_X 200
#define GB_Y 8

/* start.S stores here the length of the ROM appended to kernel.img. */
uint32_t rom_len __attribute__((section(".data"))) = 0;

static uint8_t framebuffer[FB_SIZE] __attribute__((aligned(16)));

struct rom rom;
struct lcd lcd;
struct audio audio;
struct dmg dmg;
static u8 gb_wram[WRAM_SIZE] __attribute__((aligned(4)));
static u8 gb_vram[VRAM_SIZE] __attribute__((aligned(4)));
static u8 gb_hram[HRAM_SIZE] __attribute__((aligned(4)));

/* Game Boy registers between blocks (system6/jit.c, global without a header). */
extern struct { u32 d2, d3, d4, d5, d6, d7, a2, a3, a4, a5, a6; } jit_regs;

/* src/gb_glue.S */
extern char glue_read[], glue_read16[], glue_write[], glue_write16[], glue_ei_di[],
    glue_mbc_write[];
extern void *glue_mbc_fn;

static struct { u16 pc; u32 n; } pc_hist[8];
static int force_redraw = 1;
static uint32_t drawn;

/* Generated blocks read jit_context at fixed offsets. */
_Static_assert(__builtin_offsetof(jit_context, wake_limit) == 0x50, "jit_context");
_Static_assert(__builtin_offsetof(jit_context, mbc_write_func) == 0x5c, "jit_context");

/* Called by gb6 for every drawn frame: packed 2 bpp buffer (42 bytes per
 * row, 168 px) with the per-row fine SCX shift. The Dana's LCD uses the
 * same format (0 white, 3 black). */
void lcd_draw(struct lcd *l)
{
    int y;
    int voff = l->row_voff;
    for (y = 0; y < 144; y++) {
        int r = y + voff;
        const uint8_t *src;
        uint8_t *dst;
        int sh, i;
        if (!force_redraw && !l->row_dirty[r])
            continue;
        src = l->pixels + r * 42 + (l->row_scx[r] >> 2);
        dst = framebuffer + (GB_Y + y) * FB_STRIDE + GB_X / 4;
        sh = (l->row_scx[r] & 3) * 2;
        if (!sh) {
            for (i = 0; i < 40; i++) dst[i] = src[i];
        } else {
            for (i = 0; i < 40; i++)
                dst[i] = (uint8_t)((src[i] << sh) | (src[i + 1] >> (8 - sh)));
        }
    }
    force_redraw = 0;
    drawn++;
}

/* Sound: the APU only latches registers here; samples come from sound_frame(). */
void audio_mac_sync(int cycles) { (void)cycles; }
void audio_mac_write(struct audio *a, u16 addr, u8 value) { audio_write(a, addr, value); }

void status_text(const char *s)
{
    int i;
    for (i = 0; i < 63 && s[i]; i++) STATS->status[i] = s[i];
    STATS->status[i] = 0;
}

static void fail(const char *msg)
{
    set_status_bar(msg);
    STATS->state = 4;
    app_draw_text(framebuffer, GB_X + 8, GB_Y + 60, "-----");
    for (;;)
        __asm__ volatile("stop #0x2700");
}

/* ---- Exceptions (start.S): report over UART1 and in STATS->status. */
extern const uint32_t exc_table[46];

static void exc_install(void)
{
    volatile uint32_t *vec;
    __asm__("" : "=a"(vec) : "0"(8));     /* vector 2 (the table is at 0) */
    int v;
    for (v = 0; v < 46; v++) vec[v] = exc_table[v];
}

static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static uint32_t rd32(const uint8_t *p) { return (uint32_t)rd16(p) << 16 | rd16(p + 2); }

void exc_report(const uint8_t *regs)
{
    char buf[96];
    uint16_t n = rd16(regs + 64);
    const uint8_t *f = regs + 66;
    int r;
    if (n == 2 || n == 3)   /* bus / address error: 68000 long frame */
        sprintf(buf, "EXC %u PC=%08x SR=%04x ADDR=%08x IR=%04x FC=%04x", n, rd32(f + 10),
                rd16(f + 8), rd32(f + 2), rd16(f + 6), rd16(f));
    else
        sprintf(buf, "EXC %u PC=%08x SR=%04x", n, rd32(f + 2), rd16(f));
    STATS->state = 5;
    set_status_bar(buf);
    for (r = 0; r < 16; r++) {
        sprintf(buf, "%c%d=%08x%s", r < 8 ? 'D' : 'A', r & 7, rd32(regs + r * 4), (r & 3) == 3 ? "\n" : " ");
        uart_puts(buf);
    }
    sprintf(buf, "frames=%u bank=%u\n", (unsigned)dmg.frames_rendered, jit_ctx.current_rom_bank);
    uart_puts(buf);
    app_draw_text(framebuffer, GB_X + 8, GB_Y + 60, "-----");
}

/* Like on_rom_bank_switch in system6/emulator.c: the JIT looks up blocks
 * for the active bank. */
static void on_rom_bank_switch(int bank)
{
    jit_ctx.current_rom_bank = (u8)bank;
}

static void clear_gb_area(void)
{
    int y, i;
    for (y = 0; y < 144; y++)
        for (i = 0; i < 40; i++)
            framebuffer[(GB_Y + y) * FB_STRIDE + GB_X / 4 + i] = 0;
}

static void load_rom(void)
{
    char title[17];
    const struct rom_patch_list *patches;
    rom.data = (uint8_t *)ROM_ADDR;
    rom.length = rom_len;
    if (rom.length)
        uart_puts("ROM: inside kernel.img\n");
    else
        rom.length = sd_load_gb(rom.data, ROM_MAX);
    if (rom.length < 0x150)
        fail("ROM: none found (not in kernel.img, no .GB on the cards)");
    rom_get_title(&rom, title);
    {
        uint32_t sum = 0, i;
        for (i = 0; i < rom.length; i++) sum += rom.data[i];
        printf("ROM checksum %08x\n", sum);
    }
    printf("ROM \"%s\" %u bytes, type %02x\n", title, rom.length, rom.data[0x147]);
    patches = patches_find(title);
    if (patches)
        patches_apply(rom.data, rom.length, patches);
    rom.cgb_flag = rom.data[0x143];
    rom.mbc = mbc_new(rom.data[0x147]);
    if (!rom.mbc)
        fail("ROM: unsupported cartridge");
}

/* Game Boy buttons (app.h) -> gb6's P1 register, changes only. */
static void apply_buttons(uint8_t b, uint8_t prev)
{
    static const struct { uint8_t bit; uint8_t field, button; } map[8] = {
        {BTN_RIGHT, FIELD_JOY, BUTTON_RIGHT}, {BTN_LEFT, FIELD_JOY, BUTTON_LEFT},
        {BTN_UP, FIELD_JOY, BUTTON_UP}, {BTN_DOWN, FIELD_JOY, BUTTON_DOWN},
        {BTN_A, FIELD_ACTION, BUTTON_A}, {BTN_B, FIELD_ACTION, BUTTON_B},
        {BTN_SELECT, FIELD_ACTION, BUTTON_SELECT}, {BTN_START, FIELD_ACTION, BUTTON_START},
    };
    int k;
    for (k = 0; k < 8; k++)
        if ((b ^ prev) & map[k].bit)
            dmg_set_button(&dmg, map[k].field, map[k].button, (b & map[k].bit) != 0);
}

static void show_fps(uint32_t fps_x10)
{
    char buf[12];
    sprintf(buf, "%2u.%u FPS", fps_x10 / 10, fps_x10 % 10);
    app_draw_text(framebuffer, 404, 12, buf);
}

int main(void)
{
    hw_input in;
    uint8_t buttons = 0;
    uint32_t last_frames = 0, sec_start, sec_frames = 0;

    exc_install();
    STATS->magic = STATS_MAGIC;
    STATS->state = 1;
    STATS->gb_frames = STATS->drawn = STATS->fps_x10 = 0;
    STATS->status[0] = 0;
    app_init(framebuffer);              /* mockup background */
    clear_gb_area();
    hw_init(framebuffer);
    clock_init();
    printf("\nDANAboy gb6: clock %s\n", clock_ok() ? "OK" : "STOPPED");

    load_rom();
    uart_puts("init lcd\n");
    lcd_init_lut();
    memset(&dmg, 0, sizeof dmg);
    memset(&lcd, 0, sizeof lcd);
    lcd_new(&lcd);
    lcd.row_stride = 1;
    dmg_new(&dmg, &rom, &lcd, gb_wram, gb_vram, gb_hram);
    dmg.rom_bank_switch_hook = on_rom_bank_switch;
    dmg.cgb = NULL;                     /* DMG mode, 4 grays */
    uart_puts("init audio\n");
    audio_init(&audio);
    dmg.audio = &audio;
    uart_puts("init jit\n");

    jit_init(&dmg);
    if (jit_halted)
        fail("JIT: failed to start");
    /* Generated code calls C with the Retro68 convention (gb_glue.S). */
    glue_mbc_fn = jit_ctx.mbc_write_func;
    jit_ctx.read_func = glue_read;
    jit_ctx.read16_func = glue_read16;
    jit_ctx.write_func = glue_write;
    jit_ctx.write16_func = glue_write16;
    jit_ctx.ei_di_func = glue_ei_di;
    jit_ctx.mbc_write_func = glue_mbc_write;
    if (SOUND) {
        sound_init();
        sound_enabled = sound_rate != 0;
        printf("sound: SYSCLK %u Hz, PWM1 %u samples/s\n", sound_sysclk, sound_rate);
        STATS->sysclk = sound_sysclk;
        STATS->sound_rate = sound_rate;
    }
    STATS->state = 2;
    uart_puts("emulating\n");
    sec_start = clock_ticks60();

    for (;;) {
        if (!jit_run(&dmg)) {
            STATS->state = 3;
            fail("JIT: halted");
        }
        {   /* diagnostics: most frequent Game Boy PCs between exits to C */
            u16 pc = (u16)jit_regs.d3;
            int k;
            for (k = 0; k < 8 && pc_hist[k].n && pc_hist[k].pc != pc; k++) ;
            if (k < 8) { pc_hist[k].pc = pc; pc_hist[k].n++; }
        }
        if (dmg.frames_rendered == last_frames)
            continue;

        /* Once per Game Boy frame: input, statistics, pacing. */
        last_frames = dmg.frames_rendered;
        hw_poll(&in);
        {
            uint8_t b = app_buttons(&in);
            if (b != buttons) {
                apply_buttons(b, buttons);
                app_show_buttons(framebuffer, b, buttons);
                buttons = b;
            }
        }
        if (sound_enabled)
            sound_frame(&audio);
        STATS->sound_out = sound_samples_out;
        sec_frames++;
        {
            uint32_t now = clock_ticks60();
            if (now - sec_start >= 60) {
                uint32_t fps_x10 = sec_frames * 600 / (now - sec_start);
                STATS->fps_x10 = fps_x10;
                show_fps(fps_x10);
                printf("FPS %u.%u frames %u drawn %u arena %uk\n", fps_x10 / 10,
                       fps_x10 % 10, last_frames, drawn, (unsigned)(arena_size() - arena_remaining()) / 1024);
                printf("GB pc=%04x bank=%u LCDC=%02x STAT=%02x LY=%02x BGP=%02x IE=%02x IF=%02x IME=%u\n",
                       (unsigned)(jit_regs.d3 & 0xffff), jit_ctx.current_rom_bank,
                       lcd_read(&lcd, REG_LCDC), lcd_read(&lcd, REG_STAT), lcd_read(&lcd, REG_LY),
                       lcd_read(&lcd, REG_BGP), dmg.hram[0x7f], dmg.interrupt_request_mask,
                       dmg.interrupt_enable);
                {
                    int k;
                    for (k = 0; k < 8 && pc_hist[k].n; k++) {
                        printf(" %04x:%u", pc_hist[k].pc, pc_hist[k].n);
                        pc_hist[k].n = 0;
                    }
                    printf("\n");
                }
                sec_start = now;
                sec_frames = 0;
            }
            /* Don't go above 60 frames per second. */
            if (clock_ok() && limit_fps)
                while (clock_ticks60() - sec_start < sec_frames)
                    ;
            STATS->ticks60 = now;
        }
        STATS->gb_frames = last_frames;
        STATS->drawn = drawn;
        STATS->arena_used = arena_size() - arena_remaining();
        STATS->buttons = buttons;
    }
}
