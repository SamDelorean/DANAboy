/* gb_port.h - glue between the gb6 core and the DANAboy program. */
#ifndef GB_PORT_H
#define GB_PORT_H
#include <stdint.h>

#ifndef SOUND
#define SOUND 1                 /* gb6 APU through PWM1 */
#endif
#ifndef FRAME_SKIP
#define FRAME_SKIP 1            /* draw 1 of every FRAME_SKIP+1 frames */
#endif

/* Memory map (SDRAM from 0, everything below 4 MiB like EmuTOS):
 * program at 0x2140, stack below 1 MiB, JIT arena 1-3 MiB, heap,
 * ROM (~700 KB max). Inside kernel.img the ROM can't exceed ~140 KB;
 * from the SD card (sdcard.c) up to ROM_MAX fits. */
#define ARENA_START 0x00100000u
#define ARENA_END   0x00300000u
#define HEAP_START  ARENA_END
#define HEAP_END    0x00340000u
#define ROM_ADDR    0x00340000u
#define ROM_MAX     (0x003f0000u - ROM_ADDR)

/* Statistics at a fixed address so the dana-diag script can read them
 * without relying on the UART (see tools/diag/danaboy_gb.lua). */
#define STATS_ADDR 0x1f00
#define STATS_MAGIC 0x44424742u /* "DBGB" */
typedef struct {
    uint32_t magic;
    uint32_t state;             /* 1 starting, 2 emulating, 3 halted, 4 error */
    uint32_t gb_frames;         /* emulated Game Boy frames */
    uint32_t drawn;             /* frames copied to the LCD */
    uint32_t ticks60;           /* own clock (TMR1 at 32 kHz) in 1/60 s */
    uint32_t fps_x10;           /* GB frames per second x10, last second */
    uint32_t arena_used;        /* bytes of JIT code */
    uint32_t buttons;           /* Game Boy buttons pressed */
    uint32_t sysclk;            /* measured Hz (0 without sound) */
    uint32_t sound_rate;        /* PWM1 samples per second */
    uint32_t sound_out;         /* samples handed to PWM1 */
    uint32_t reserved;
    char status[64];            /* last gb6 status line */
} gb_stats;
#define STATS ((volatile gb_stats *)STATS_ADDR)

void uart_puts(const char *s);
void clock_init(void);
uint32_t clock_ticks60(void);   /* 1/60 s since clock_init */
uint32_t clock_raw32k(void);    /* accumulated count at 32768 Hz */
int clock_ok(void);
void status_text(const char *s);
#endif
