/* controls_test_main.c - first DANAboy test: screen and controls, no emulation. */
#include "hw.h"
#include "app.h"

/* start.S writes the length of an appended ROM here; unused in this test. */
uint32_t rom_len __attribute__((section(".data"))) = 0;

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
