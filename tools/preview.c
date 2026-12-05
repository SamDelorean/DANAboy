/*
 * preview.c - desktop simulator of the controls test: runs src/app.c with
 * scripted input and saves PGM screenshots (4 grays) of the 2 bpp framebuffer.
 *   cc -I src -o preview tools/preview.c src/app.c && ./preview DIR
 */
#include <stdio.h>
#include <string.h>
#include "hw.h"
#include "app.h"

static uint8_t fb[FB_SIZE];

static void save(const char *dir, const char *name)
{
    char path[512];
    FILE *f;
    int x, y;
    snprintf(path, sizeof path, "%s/%s.pgm", dir, name);
    f = fopen(path, "wb");
    fprintf(f, "P5 %d %d 255\n", SCREEN_W, SCREEN_H);
    for (y = 0; y < SCREEN_H; y++)
        for (x = 0; x < SCREEN_W; x++) {
            int v = (fb[y * FB_STRIDE + x / 4] >> (6 - (x & 3) * 2)) & 3;
            fputc(255 - v * 85, f);
        }
    fclose(f);
}

static void run(hw_input *in, int frames) { while (frames--) app_step(fb, in); }

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : ".";
    hw_input in;
    memset(&in, 0, sizeof in);
    app_init(fb);
    run(&in, 1);
    save(dir, "1_idle");

    in.keys[0] = 0x71; in.keys[1] = 0x46;        /* Right + Left Alt (A) */
    run(&in, 20);
    save(dir, "2_keyboard_right_A");

    memset(&in, 0, sizeof in);
    in.touching = 1; in.tx = 70; in.ty = 70;     /* top-left corner of the D-pad */
    run(&in, 15);
    save(dir, "3_touch_diagonal");

    memset(&in, 0, sizeof in);
    in.keys[0] = 0x5b; in.keys[1] = 0x69;        /* 1 (Start) + Right Shift (Select) */
    in.touching = 1; in.tx = 428; in.ty = 124;   /* B by touch */
    run(&in, 2);
    save(dir, "4_start_select_B");

    memset(&in, 0, sizeof in);
    in.touching = 1; in.tx = 300; in.ty = 80;    /* pen inside the play field */
    run(&in, 1);
    save(dir, "5_pen_in_field");
    return 0;
}
