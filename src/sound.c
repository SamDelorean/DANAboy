/*
 * sound.c - sonido de gb6 por PWM1 de la DragonBall VZ (mono, 8 bits).
 *
 * El APU de gb6 (audio_generate) produce muestras sin signo a 11127 Hz.
 * El bucle principal las deja en un anillo una vez por cuadro Game Boy y la
 * interrupcion de PWM1 (FIFO de 5 bytes) las va pasando al hardware.
 * Registros segun DANA-emu src/mame/skeleton/alphasdana_pwm.h (VZ 15.4).
 *
 * Copyright (C) 2026 DANAboy. GPLv3 o posterior (ver COPYING).
 */
#include <stdint.h>
#include "sound.h"
#include "audio.h"

#define AUDIO_SAMPLE_RATE 11127u

#define R8(a)  (*(volatile uint8_t  *)(a))
#define R16(a) (*(volatile uint16_t *)(a))
#define R32(a) (*(volatile uint32_t *)(a))

#define IMR     R32(0xfffff304)
#define PBSEL   R8 (0xfffff40b)
#define PLLFSR  R16(0xfffff202)
#define PWMC1   R16(0xfffff500)     /* 15 CLKSRC, 14-8 PRESCALER, 7 IRQ, 6 IRQEN,
                                       5 FIFOAV, 4 EN, 3-2 REPEAT, 1-0 CLKSEL */
#define PWMS1B  R8 (0xfffff503)     /* una muestra */
#define PWMP1   R16(0xfffff504)     /* periodo en el byte alto */
#define TCTL2   R16(0xfffff610)
#define TPRER2  R16(0xfffff612)
#define TCMP2   R16(0xfffff614)
#define TCN2    R16(0xfffff618)

#define PWM_IRQ   0x0080
#define PWM_IRQEN 0x0040
#define PWM_FIFOAV 0x0020
#define PWM_EN    0x0010
#define IMR_PWM1  (1ul << 7)
#define PWM_VECTOR 70               /* IVR 0x40 + nivel 6 */

#define RING 2048
static volatile uint8_t ring[RING];
static volatile uint16_t ring_rd, ring_wr;
static uint16_t gen_acc;
static int sound_on;
volatile uint32_t sound_samples_out;
uint32_t sound_rate, sound_sysclk;

__attribute__((interrupt_handler)) static void pwm_isr(void)
{
    uint16_t r = ring_rd, w = ring_wr;
    uint16_t c = PWMC1;             /* leer PWMC1 borra el IRQ */
    while ((c & PWM_FIFOAV) && r != w) {
        PWMS1B = ring[r];
        r = (r + 1) & (RING - 1);
        sound_samples_out++;
        c = PWMC1;
    }
    ring_rd = r;
    if (r == w)                     /* sin datos: callar la interrupcion */
        PWMC1 = c & ~(PWM_IRQ | PWM_IRQEN);
}

/* SYSCLK con TMR2 (SYSCLK/256) contra 1/8 s del reloj de 32 kHz (PLLFSR). */
static uint32_t measure_sysclk(void)
{
    uint16_t start, then = PLLFSR & 0x8000;
    int edges = 0;
    TCTL2 = 0;
    TPRER2 = 255;
    TCMP2 = 0xffff;
    TCTL2 = 0x0100 | (1 << 1) | 1;  /* FRR, SYSCLK, encendido */
    while ((PLLFSR & 0x8000) == then) ;
    then ^= 0x8000;
    start = TCN2;
    while (edges < 8192) {          /* 8192 flancos = 4096 periodos = 1/8 s */
        uint16_t now = PLLFSR & 0x8000;
        if (now != then) { then = now; edges++; }
    }
    return (uint32_t)(uint16_t)(TCN2 - start) * 256 * 8;
}

void sound_init(void)
{
    uint32_t step, total, presc;
    volatile uint32_t *vec = 0;
    __asm__("" : "+a"(vec));
    sound_sysclk = measure_sysclk();
    if (sound_sysclk < 1000000)
        return;
    /* 11127 Hz: paso = (PRESCALER+1) * 2 relojes, periodo = PWMP1 + 2 pasos. */
    presc = (sound_sysclk / (2u * 256u * AUDIO_SAMPLE_RATE) + 1) - 1;
    if (presc > 127) presc = 127;
    step = (presc + 1) * 2;
    total = (sound_sysclk / step + AUDIO_SAMPLE_RATE / 2) / AUDIO_SAMPLE_RATE;
    if (total > 256) total = 256;
    if (total < 32) total = 32;
    sound_rate = sound_sysclk / (step * total);

    vec[PWM_VECTOR] = (uint32_t)pwm_isr;
    PBSEL &= ~0x80;                 /* PB7 = PWMO1 */
    PWMC1 = 0;
    PWMC1 = (uint16_t)(presc << 8) | PWM_EN;
    PWMP1 = (uint16_t)((total - 2) << 8);
    IMR &= ~IMR_PWM1;
    __asm__ volatile("andiw #0xf8ff, %%sr\n\t oriw #0x0500, %%sr" ::: "cc");  /* nivel 6 pasa */
    sound_on = 1;
}

/* Una vez por cuadro Game Boy: 11127/60 muestras. */
void sound_frame(struct audio *a)
{
    uint8_t buf[200];
    uint16_t n, i, w, free_;
    if (!sound_on)
        return;
    gen_acc += AUDIO_SAMPLE_RATE;
    n = gen_acc / 60;
    gen_acc %= 60;
    w = ring_wr;
    free_ = (uint16_t)((ring_rd - w - 1) & (RING - 1));
    if (n > free_) n = free_;
    if (n > sizeof buf) n = sizeof buf;
    audio_generate(a, buf, n);
    for (i = 0; i < n; i++) {
        ring[w] = buf[i];
        w = (w + 1) & (RING - 1);
    }
    ring_wr = w;
    if (n)
        PWMC1 = (uint16_t)((PWMC1 & ~PWM_IRQ) | PWM_IRQEN);
}
