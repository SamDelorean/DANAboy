/* sound.h - gb6 APU output through PWM1. */
#ifndef SOUND_H
#define SOUND_H
#include <stdint.h>
struct audio;
void sound_init(void);                  /* measures SYSCLK, sets up PWM1 and its IRQ */
void sound_frame(struct audio *a);      /* once per Game Boy frame */
extern volatile uint32_t sound_samples_out;
extern uint32_t sound_rate, sound_sysclk;
#endif
