#ifndef APP_H
#define APP_H
#include "hw.h"

/* Botones Game Boy, en el orden del registro P1 (bits 0-7). */
enum { BTN_RIGHT = 1, BTN_LEFT = 2, BTN_UP = 4, BTN_DOWN = 8,
       BTN_A = 16, BTN_B = 32, BTN_SELECT = 64, BTN_START = 128 };

uint8_t app_buttons(const hw_input *in);   /* teclado + tactil -> botones */
void app_init(uint8_t *fb);
void app_step(uint8_t *fb, const hw_input *in);
void app_show_buttons(uint8_t *fb, uint8_t b, uint8_t prev);
void app_draw_text(uint8_t *fb, int x, int y, const char *s);
#endif
