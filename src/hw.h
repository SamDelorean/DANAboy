/* hw.h - interfaz minima con el hardware de la Dana (o con el simulador). */
#ifndef HW_H
#define HW_H
#include <stdint.h>

#define SCREEN_W 560
#define SCREEN_H 160
#define FB_STRIDE (SCREEN_W / 4)            /* 2 bpp: 4 pixeles por byte */
#define FB_SIZE   (FB_STRIDE * SCREEN_H)

/* Estado de la lectura del teclado: hasta 8 codigos fisicos Dana pulsados. */
typedef struct {
    uint8_t keys[8];
    uint8_t touching;                       /* 1 si el lapiz toca */
    int16_t tx, ty;                         /* punto en pixeles de pantalla */
} hw_input;

void hw_init(uint8_t *framebuffer);         /* LCD 2 bpp, ST, lapiz */
void hw_poll(hw_input *in);                 /* lee teclado y tactil */
void hw_wait_frame(void);                   /* ~1/60 s */
#endif
