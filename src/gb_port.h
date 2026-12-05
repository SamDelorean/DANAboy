/* gb_port.h - enlace entre el nucleo gb6 y el programa DANAboy. */
#ifndef GB_PORT_H
#define GB_PORT_H
#include <stdint.h>

#ifndef FRAME_SKIP
#define FRAME_SKIP 1            /* dibuja 1 de cada FRAME_SKIP+1 cuadros */
#endif

/* Estadisticas en una direccion fija para que el guion de dana-diag las lea
 * sin depender del UART (ver tools/diag/danaboy_gb.lua). */
#define STATS_ADDR 0x1f00
#define STATS_MAGIC 0x44424742u /* "DBGB" */
typedef struct {
    uint32_t magic;
    uint32_t state;             /* 1 arrancando, 2 emulando, 3 detenido, 4 error */
    uint32_t gb_frames;         /* cuadros Game Boy emulados */
    uint32_t drawn;             /* cuadros copiados al LCD */
    uint32_t ticks60;           /* reloj propio (TMR1 a 32 kHz) en 1/60 s */
    uint32_t fps_x10;           /* cuadros GB por segundo x10, ultimo segundo */
    uint32_t arena_used;        /* bytes de codigo JIT */
    uint32_t buttons;           /* botones Game Boy pulsados */
    char status[64];            /* ultima linea de estado de gb6 */
} gb_stats;
#define STATS ((volatile gb_stats *)STATS_ADDR)

void uart_puts(const char *s);
void clock_init(void);
uint32_t clock_ticks60(void);   /* 1/60 s desde clock_init */
uint32_t clock_raw32k(void);    /* contador acumulado a 32768 Hz */
int clock_ok(void);
void status_text(const char *s);
#endif
