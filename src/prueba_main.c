/* main.c - primera prueba de DANAboy: pantalla y controles, sin emulacion. */
#include "hw.h"
#include "app.h"

static uint8_t framebuffer[FB_SIZE] __attribute__((aligned(16)));

int main(void)
{
    hw_input in;
    app_init(framebuffer);
    hw_init(framebuffer);
    for (;;) {
        hw_poll(&in);
        app_step(framebuffer, &in);
        hw_wait_frame();
    }
}
