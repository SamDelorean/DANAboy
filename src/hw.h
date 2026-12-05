/* hw.h - minimal interface to the Dana hardware (or to the simulator). */
#ifndef HW_H
#define HW_H
#include <stdint.h>

#define SCREEN_W 560
#define SCREEN_H 160
#define FB_STRIDE (SCREEN_W / 4)            /* 2 bpp: 4 pixels per byte */
#define FB_SIZE   (FB_STRIDE * SCREEN_H)

/* Input state: up to 8 physical Dana key codes held down. */
typedef struct {
    uint8_t keys[8];
    uint8_t touching;                       /* 1 while the pen touches */
    int16_t tx, ty;                         /* point in screen pixels */
} hw_input;

void hw_init(uint8_t *framebuffer);         /* 2 bpp LCD, keyboard controller, pen */
void hw_poll(hw_input *in);                 /* reads keyboard and touch */
void hw_wait_frame(void);                   /* ~1/60 s */
#endif
