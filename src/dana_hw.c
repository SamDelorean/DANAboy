/*
 * dana_hw.c - LCD, keyboard (ST microcontroller) and touch panel of the
 * AlphaSmart Dana without Palm OS.
 *
 * Adapted from bios/dana.c and bios/dana2.S of EmuTOS (branch `dana` of
 * davidgiven/emutos), Copyright (C) 2013-2021 The EmuTOS development team,
 * author David Given, GPL v2 or later. This version is distributed under
 * GPL v3 or later as part of DANAboy (see COPYING).
 *
 * Changes: 4-gray LCD (2 bpp), polling without interrupts, touch converted
 * to pixels with a fixed provisional calibration.
 */
#include "hw.h"

#define R8(a)  (*(volatile uint8_t  *)(a))
#define R16(a) (*(volatile uint16_t *)(a))
#define R32(a) (*(volatile uint32_t *)(a))

#define IVR      R8 (0xfffff300)
#define ICR      R16(0xfffff302)
#define IMR      R32(0xfffff304)
#define LSSA     R32(0xfffffa00)
#define LVPW     R8 (0xfffffa05)
#define LXMAX    R16(0xfffffa08)
#define LYMAX    R16(0xfffffa0a)
#define LPICF    R8 (0xfffffa20)
#define LPOLCF   R8 (0xfffffa21)
#define LACDRC   R8 (0xfffffa23)
#define LPXCD    R8 (0xfffffa25)
#define LCKCON   R8 (0xfffffa27)
#define LRRA     R16(0xfffffa28)
#define LPOSR    R8 (0xfffffa2d)
#define LGPMR    R8 (0xfffffa33)
#define PBDATA   R8 (0xfffff409)
#define PBSEL    R8 (0xfffff40b)
#define PCPDEN   R8 (0xfffff412)
#define PCSEL    R8 (0xfffff413)
#define PEDATA   R8 (0xfffff421)
#define PESEL    R8 (0xfffff423)
#define PFDIR    R8 (0xfffff428)
#define PFDATA   R8 (0xfffff429)
#define PFSEL    R8 (0xfffff42b)
#define PGDATA   R8 (0xfffff431)
#define PKDIR    R8 (0xfffff440)
#define PKDATA   R8 (0xfffff441)
#define PKSEL    R8 (0xfffff443)
#define PLLFSR   R16(0xfffff202)
#define SPIDATA2 R16(0xfffff800)
#define SPICONT2 R16(0xfffff802)

#define ST_READY (1 << 2)   /* port K */
#define ST_RESET (1 << 6)   /* port B */
#define ST_CS    (1 << 3)   /* port E */
#define PEN_IRQ  (1 << 1)   /* port F, active low */
#define PEN_CS   (1 << 2)   /* port G */

/* Shades 1 and 2 of the 2 bpp mode (0 = white, 3 = black): 1/3 and 2/3 density. */
#define GRAY_PALETTE 0xa4

/* Provisional touch calibration: the ADC range dana-diag uses.
 * It has to be measured on a physical Dana. */
#define PEN_X_MIN 290
#define PEN_X_SPAN 3470
#define PEN_Y_MIN 200
#define PEN_Y_SPAN 3450

static void delay_us(uint32_t us)
{
    /* PLLFSR bit 15 follows the 32 kHz clock. */
    uint32_t ticks = ((us >> 8) + (us >> 4) + us) >> 4;
    uint16_t then = PLLFSR & 0x8000;
    while (ticks--) {
        uint16_t now;
        do now = PLLFSR & 0x8000; while (now == then);
        then = now;
    }
}

/* Repeated writes stretch the pulse, like .rept in dana2.S. */
#define HOLD(stmt) do { int _i; for (_i = 0; _i < 8; _i++) stmt; } while (0)

static void set_lcd_contrast(uint8_t c)
{
    int bit;
    PFDATA &= ~0x40;                    /* data low */
    PKDATA |= 0x40;                     /* clock high */
    HOLD(PKDATA |= 0x08);               /* command high */
    PKDATA &= ~0x08;
    PKDATA &= ~0x40;
    for (bit = 7; bit >= 0; bit--) {
        if (c & (1 << bit)) PFDATA |= 0x40; else PFDATA &= ~0x40;
        HOLD(PKDATA |= 0x40);
        PKDATA &= ~0x40;
    }
    HOLD(PKDATA |= 0x08);
    PKDATA &= ~0x08;
    PKDATA &= ~0x40;
}

static void lcd_init(uint8_t *fb)
{
    PCSEL = 0;
    PCPDEN = 0;
    PFSEL |= 0x01;          /* LCONTRAST */
    PKSEL |= 0x90;          /* LCD power and backlight */
    PKDATA |= 0x90;

    LCKCON = 0;             /* controller off while configuring */
    LSSA = (uint32_t)fb;
    LPICF = 0x09;           /* 4-bit bus, 2 bpp (4 grays) */
    LVPW = SCREEN_W * 2 / 16;   /* line width in 16-bit words */
    LXMAX = SCREEN_W;
    LYMAX = SCREEN_H - 1;
    LPOLCF = 0;
    LACDRC = 0;
    LPXCD = 3;
    LGPMR = GRAY_PALETTE;
    LPOSR = 0;
    LRRA = 0x50;
    LCKCON = 0x80;          /* turn on */
    set_lcd_contrast(100);
}

static uint8_t st_send_recv(uint8_t b)
{
    SPICONT2 = 0x2200;
    PEDATA &= ~ST_CS;
    SPIDATA2 = b;
    SPICONT2 = 0x2307;      /* 8-bit exchange */
    while (!(SPICONT2 & (1 << 7)))
        ;
    PEDATA |= ST_CS;
    return SPIDATA2;
}

static void st_reset(void)
{
    PKSEL |= ST_READY;
    PBSEL |= ST_RESET;
    PESEL |= ST_CS;
    for (;;) {
        PKDATA &= ~ST_READY;
        PKDIR |= ST_READY;
        delay_us(32);
        PKDIR &= ~ST_READY;
        if (!(PKDATA & ST_READY)) {
            PBDATA |= ST_RESET;
            delay_us(15);
            PBDATA &= ~ST_RESET;
            delay_us(1000);
        } else {
            delay_us(7000);
            if (st_send_recv(0) == 0xaa)
                break;
        }
    }
}

static uint16_t pen_send_recv(uint8_t b)
{
    uint16_t data;
    SPICONT2 = 0x2247;
    SPIDATA2 = b;
    PGDATA &= ~PEN_CS;
    SPICONT2 = 0x2347;      /* 8-bit command */
    while (!(SPICONT2 & (1 << 7)))
        ;
    SPIDATA2 = 0;
    SPICONT2 = 0x224f;
    SPICONT2 = 0x234f;      /* 16-bit read */
    while (!(SPICONT2 & (1 << 7)))
        ;
    PGDATA |= PEN_CS;
    data = SPIDATA2;
    return data;
}

static uint8_t held[8];

static void poll_keyboard(void)
{
    uint8_t op = st_send_recv(0);
    int n, i;
    if (!op || op == 0xff || !(op & 0x40) || (op & 0x10))
        return;                         /* nothing new */
    n = op & 0x0f;
    if (n > 8) n = 8;
    for (i = 0; i < 8; i++) held[i] = 0;
    for (i = 0; i < n; i++) {
        delay_us(32);
        held[i] = st_send_recv(0);
    }
}

static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static void poll_pen(hw_input *in)
{
    uint32_t sx = 0, sy = 0;
    uint16_t count = 0;
    int i;
    in->touching = 0;
    if (PFDATA & PEN_IRQ)
        return;
    for (i = 0; i < 8; i++) {
        int before = !(PFDATA & PEN_IRQ);
        uint16_t x = pen_send_recv(0x90) >> 4;
        uint16_t y = pen_send_recv(0xd0) >> 4;
        if (before && !(PFDATA & PEN_IRQ)) {
            sx += x; sy += y; count++;
        }
    }
    if (!count)
        return;
    sx /= count; sy /= count;
    in->tx = clamp(((int32_t)sx - PEN_X_MIN) * SCREEN_W / PEN_X_SPAN, 0, SCREEN_W - 1);
    in->ty = clamp(((int32_t)sy - PEN_Y_MIN) * SCREEN_H / PEN_Y_SPAN, 0, SCREEN_H - 1);
    in->touching = 1;
}

void hw_init(uint8_t *fb)
{
    IVR = 0x40;
    ICR = 0x8000;
    IMR = 0x00ffffff;       /* all interrupt sources masked */
    lcd_init(fb);
    st_reset();
    /* PF1 is the pen line (active low). It stays an input in its dedicated
     * function (IRQ5, PFSEL bit 1 = 0), as in Palm OS, so PFDATA reflects
     * contact. With PFSEL bit 1 = 1 (GPIO), dana-diag doesn't report the
     * pen. IRQ5 stays masked in IMR; it is only polled.
     * The pull-up is left as Palm OS left it. */
    PFDIR &= ~PEN_IRQ;
    PFSEL &= ~PEN_IRQ;
}

void hw_poll(hw_input *in)
{
    int i;
    poll_keyboard();
    for (i = 0; i < 8; i++) in->keys[i] = held[i];
    poll_pen(in);
}

void hw_wait_frame(void)
{
    delay_us(16667);
}

/* ---- Clock: free-running TMR1 at 32768 Hz (CLK32) and UART1 for messages. */
#include "gb_port.h"

#define TCTL1  R16(0xfffff600)
#define TPRER1 R16(0xfffff602)
#define TCMP1  R16(0xfffff604)
#define TCN1   R16(0xfffff608)
#define TSTAT1 R16(0xfffff60a)
#define UTX1   R16(0xfffff906)
#define UTX1D  R8 (0xfffff907)

static uint16_t clk_last;
static uint32_t clk_acc;
static int clk_works;

void clock_init(void)
{
    int i;
    uint16_t first;
    TCTL1 = 0;
    TPRER1 = 0;
    TCMP1 = 0xffff;
    TCTL1 = 0x0100 | (4 << 1) | 1;  /* FRR, CLK32 source, enabled */
    first = clk_last = TCN1;
    clk_acc = 0;
    /* About 2 ms timed with PLLFSR: the counter must have advanced. */
    for (i = 0; i < 8 && TCN1 == first; i++)
        delay_us(500);
    clk_works = TCN1 != first;
}

int clock_ok(void) { return clk_works; }

uint32_t clock_raw32k(void)
{
    uint16_t now = TCN1;
    clk_acc += (uint16_t)(now - clk_last);
    clk_last = now;
    return clk_acc;
}

uint32_t clock_ticks60(void)
{
    uint32_t t = clock_raw32k();
    /* t * 60 / 32768 without 32-bit overflow for ~18 hours */
    return (t >> 9) * 60 / 64 + ((t & 511) * 60 >> 15);
}

void uart_puts(const char *s)
{
    for (; *s; s++) {
        int spin = 2000;
        while (!(UTX1 & 0x2000) && --spin)
            ;
        UTX1D = (uint8_t)*s;
    }
}
