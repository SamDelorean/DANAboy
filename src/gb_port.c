/*
 * gb_port.c - lo que el nucleo gb6 (third_party/gb6) esperaba del frontend
 * Mac (system6/) y de la libc, resuelto sin sistema operativo en la Dana:
 * ajustes, arena de codigo JIT, memoria dinamica minima, cadenas, printf
 * reducido, reloj y la "barra de estado" (que aqui va al UART1).
 *
 * Copyright (C) 2026 DANAboy. GPLv3 o posterior (ver COPYING).
 */
#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>
#include "port/stdio.h"
#include "port/stdlib.h"
#include "port/string.h"
#include "port/mac_shim.h"
#include "gb_port.h"

/* ---- Ajustes que en el Mac venian de las preferencias (settings.h). */
int frame_skip = FRAME_SKIP;
int screen_scale = 1;
Boolean sound_enabled = 0;
Boolean stat_ints_enabled = 1;
Boolean limit_fps = 1;
Boolean gbc_enabled = 0;            /* solo DMG: 4 grises */
Boolean ignore_double_speed = 1;

/* ---- Memoria. Mapa (SDRAM desde 0): imagen en 0x2140, pila bajo 1 MiB,
 * arena JIT de 1 MiB a ARENA_END, monticulo pequeno a continuacion.
 * Todo por debajo de 4 MiB, lo mismo que usa EmuTOS en la Dana. */
#define ARENA_START 0x00100000u
#define ARENA_END   0x00380000u
#define HEAP_START  ARENA_END
#define HEAP_END    0x003f0000u

static uint8_t *arena_ptr = (uint8_t *)ARENA_START;
static uint8_t *heap_ptr = (uint8_t *)HEAP_START;

int arena_init(void) { arena_ptr = (uint8_t *)ARENA_START; return 1; }

void *arena_alloc(size_t size)
{
    uint8_t *p = arena_ptr;
    size = (size + 3) & ~(size_t)3;
    if ((uint32_t)p + size > ARENA_END)
        return NULL;
    arena_ptr += size;
    return p;
}

void arena_shrink(void *ptr, size_t old_size, size_t new_size)
{
    old_size = (old_size + 3) & ~(size_t)3;
    new_size = (new_size + 3) & ~(size_t)3;
    if ((uint8_t *)ptr + old_size != arena_ptr || new_size >= old_size)
        return;
    arena_ptr = (uint8_t *)ptr + new_size;
}

void arena_reset(void) { arena_ptr = (uint8_t *)ARENA_START; }
size_t arena_remaining(void) { return ARENA_END - (uint32_t)arena_ptr; }
size_t arena_size(void) { return ARENA_END - ARENA_START; }
void arena_destroy(void) { }

void *malloc(size_t n)
{
    uint8_t *p = heap_ptr;
    n = (n + 3) & ~(size_t)3;
    if ((uint32_t)p + n > HEAP_END)
        return NULL;
    heap_ptr += n;
    return p;
}

void *calloc(size_t n, size_t s)
{
    void *p = malloc(n * s);
    if (p) memset(p, 0, n * s);
    return p;
}

void free(void *p) { (void)p; }

void exit(int code)
{
    char buf[32];
    sprintf(buf, "exit %d", code);
    set_status_bar(buf);
    for (;;)
        __asm__ volatile("stop #0x2700");
}

/* ---- Cadenas (memcpy y memset estan en libgcc.c). */
void *memmove(void *d, const void *s, size_t n)
{
    uint8_t *dp = d;
    const uint8_t *sp = s;
    if (dp < sp) while (n--) *dp++ = *sp++;
    else { dp += n; sp += n; while (n--) *--dp = *--sp; }
    return d;
}

int memcmp(const void *a, const void *b, size_t n)
{
    const uint8_t *x = a, *y = b;
    for (; n; n--, x++, y++)
        if (*x != *y) return *x - *y;
    return 0;
}

size_t strlen(const char *s) { const char *p = s; while (*p) p++; return p - s; }

int strcmp(const char *a, const char *b)
{
    while (*a && *a == *b) { a++; b++; }
    return (uint8_t)*a - (uint8_t)*b;
}

/* ---- Archivos: no hay sistema de archivos (sin partidas guardadas). */
FILE *fopen(const char *name, const char *mode) { (void)name; (void)mode; return NULL; }
size_t fread(void *p, size_t s, size_t n, FILE *f) { (void)p; (void)s; (void)n; (void)f; return 0; }
size_t fwrite(const void *p, size_t s, size_t n, FILE *f) { (void)p; (void)s; (void)n; (void)f; return 0; }
int fclose(FILE *f) { (void)f; return 0; }
int fseek(FILE *f, long off, int whence) { (void)f; (void)off; (void)whence; return -1; }
long ftell(FILE *f) { (void)f; return -1; }

/* ---- printf reducido: %d %u %x %X %s %c y %%, con l, ancho y relleno 0. */
int vsnprintf(char *buf, size_t n, const char *fmt, va_list ap)
{
    size_t o = 0;
#define PUT(c) do { if (o + 1 < n) buf[o] = (c); o++; } while (0)
    for (; *fmt; fmt++) {
        char tmp[12];
        int width = 0, zero = 0, neg = 0, len = 0, base = 10, upper = 0;
        uint32_t v;
        const char *s;
        if (*fmt != '%') { PUT(*fmt); continue; }
        fmt++;
        if (*fmt == '0') { zero = 1; fmt++; }
        while (*fmt >= '0' && *fmt <= '9') width = width * 10 + (*fmt++ - '0');
        while (*fmt == 'l') fmt++;
        switch (*fmt) {
        case 's':
            s = va_arg(ap, const char *);
            if (!s) s = "(null)";
            while (*s) PUT(*s++);
            continue;
        case 'c': PUT((char)va_arg(ap, int)); continue;
        case '%': PUT('%'); continue;
        case 'd': {
            int32_t sv = va_arg(ap, int32_t);
            if (sv < 0) { neg = 1; v = -(uint32_t)sv; } else v = sv;
            break;
        }
        case 'X': upper = 1; /* fallthrough */
        case 'x': base = 16; /* fallthrough */
        case 'u': v = va_arg(ap, uint32_t); break;
        default: PUT('%'); PUT(*fmt); continue;
        }
        do {
            int d = base == 16 ? (int)(v & 15) : (int)(v % 10);
            tmp[len++] = d < 10 ? '0' + d : (upper ? 'A' : 'a') + d - 10;
            v = base == 16 ? v >> 4 : v / 10;
        } while (v && len < (int)sizeof tmp);
        if (neg) width--;
        if (neg && zero) PUT('-');
        while (width-- > len) PUT(zero ? '0' : ' ');
        if (neg && !zero) PUT('-');
        while (len) PUT(tmp[--len]);
    }
    if (n) buf[o < n ? o : n - 1] = 0;
#undef PUT
    return (int)o;
}

int sprintf(char *buf, const char *fmt, ...)
{
    va_list ap;
    int r;
    va_start(ap, fmt);
    r = vsnprintf(buf, 256, fmt, ap);
    va_end(ap);
    return r;
}

int printf(const char *fmt, ...)
{
    char buf[128];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    uart_puts(buf);
    return 0;
}

int fprintf(FILE *f, const char *fmt, ...)
{
    char buf[128];
    va_list ap;
    (void)f;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    uart_puts(buf);
    return 0;
}

/* ---- Toolbox. */
unsigned long TickCount(void) { return clock_ticks60(); }

void GetDateTime(unsigned long *secs)
{
    /* Sin RTC propio: 1 de enero de 2026 mas el tiempo desde el arranque. */
    *secs = 3849984000ul + clock_ticks60() / 60;
}

void FlushCodeCache(void) { }
Boolean TrapAvailable(short trap) { (void)trap; return 0; }

/* La barra de estado del Mac: aqui una linea en el UART1 y, si trae
 * "FPS", la cifra en pantalla. */
void set_status_bar(const char *str)
{
    uart_puts(str);
    uart_puts("\n");
    status_text(str);
}

/* debug.c del Mac: sin depurador en la Dana. */
struct code_block;
void debug_log_block(struct code_block *block) { (void)block; }
