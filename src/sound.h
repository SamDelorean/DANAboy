/* sound.h - salida del APU de gb6 por PWM1. */
#ifndef SOUND_H
#define SOUND_H
#include <stdint.h>
struct audio;
void sound_init(void);                  /* mide SYSCLK, programa PWM1 e IRQ */
void sound_frame(struct audio *a);      /* una vez por cuadro Game Boy */
extern volatile uint32_t sound_samples_out;
extern uint32_t sound_rate, sound_sysclk;
#endif
