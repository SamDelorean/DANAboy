/*
 * main.c - DANAboy: emulador de Game Boy (nucleo gb6) en la AlphaSmart Dana,
 * sin sistema operativo. Sustituye al frontend Mac de gb6 (system6/).
 *
 * La ROM .gb viaja al final de kernel.img (tools/pack_rom.py); DanaRun la
 * carga de la tarjeta junto con el programa y start.S la lleva a ROM_ADDR.
 *
 * Copyright (C) 2026 DANAboy. GPLv3 o posterior (ver COPYING).
 */
#include "hw.h"
#include "app.h"
#include "gb_port.h"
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

/* Imagen Game Boy 1:1 en el centro de la pantalla (ver README). */
#define GB_X 200
#define GB_Y 8

/* start.S deja aqui la ROM que viene detras de kernel.img. */
uint32_t rom_len __attribute__((section(".data"))) = 0;

static uint8_t framebuffer[FB_SIZE] __attribute__((aligned(16)));

struct rom rom;
struct lcd lcd;
struct audio audio;
struct dmg dmg;
static u8 gb_wram[WRAM_SIZE] __attribute__((aligned(4)));
static u8 gb_vram[VRAM_SIZE] __attribute__((aligned(4)));
static u8 gb_hram[HRAM_SIZE] __attribute__((aligned(4)));

static int force_redraw = 1;
static uint32_t drawn;

/* El jit_context lo leen bloques generados por desplazamiento fijo. */
_Static_assert(__builtin_offsetof(jit_context, wake_limit) == 0x50, "jit_context");
_Static_assert(__builtin_offsetof(jit_context, mbc_write_func) == 0x5c, "jit_context");

/* Llamada por gb6 en cada cuadro dibujado: buffer empaquetado de 2 bpp
 * (42 bytes por fila, 168 px) con el desplazamiento fino de SCX por fila.
 * El LCD de la Dana usa el mismo formato (0 blanco, 3 negro). */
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

/* Sonido: por ahora el APU de gb6 solo guarda los registros. */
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
    if (rom.length < 0x150)
        fail("ROM: falta (make ROM=...)");
    rom_get_title(&rom, title);
    printf("ROM \"%s\" %u bytes, tipo %02x\n", title, rom.length, rom.data[0x147]);
    patches = patches_find(title);
    if (patches)
        patches_apply(rom.data, rom.length, patches);
    rom.cgb_flag = rom.data[0x143];
    rom.mbc = mbc_new(rom.data[0x147]);
    if (!rom.mbc)
        fail("ROM: cartucho no soportado");
}

/* Botones Game Boy (app.h) -> registro P1 de gb6, solo los cambios. */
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

    STATS->magic = STATS_MAGIC;
    STATS->state = 1;
    app_init(framebuffer);              /* fondo de la maqueta */
    clear_gb_area();
    hw_init(framebuffer);
    clock_init();
    printf("\nDANAboy gb6: reloj %s\n", clock_ok() ? "OK" : "PARADO");

    load_rom();
    lcd_init_lut();
    memset(&dmg, 0, sizeof dmg);
    memset(&lcd, 0, sizeof lcd);
    lcd_new(&lcd);
    lcd.row_stride = 1;
    dmg_new(&dmg, &rom, &lcd, gb_wram, gb_vram, gb_hram);
    dmg.cgb = NULL;                     /* modo DMG, 4 grises */
    audio_init(&audio);
    dmg.audio = &audio;

    jit_init(&dmg);
    if (jit_halted)
        fail("JIT: no arranca");
    STATS->state = 2;
    sec_start = clock_ticks60();

    for (;;) {
        if (!jit_run(&dmg)) {
            STATS->state = 3;
            fail("JIT: detenido");
        }
        if (dmg.frames_rendered == last_frames)
            continue;

        /* Una vez por cuadro Game Boy: entradas, estadisticas, ritmo. */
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
        sec_frames++;
        {
            uint32_t now = clock_ticks60();
            if (now - sec_start >= 60) {
                uint32_t fps_x10 = sec_frames * 600 / (now - sec_start);
                STATS->fps_x10 = fps_x10;
                show_fps(fps_x10);
                printf("FPS %u.%u cuadros %u dibujados %u arena %uk\n", fps_x10 / 10,
                       fps_x10 % 10, last_frames, drawn, (unsigned)(arena_size() - arena_remaining()) / 1024);
                sec_start = now;
                sec_frames = 0;
            }
            /* No pasar de 60 cuadros por segundo. */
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
