/* Minimal stdio.h for gb6 without an operating system (src/gb_port.c). */
#ifndef DANABOY_STDIO_H
#define DANABOY_STDIO_H
#include <stddef.h>
#include <stdarg.h>
typedef struct dummy_file FILE;
#define stderr ((FILE *)0)
#define stdout ((FILE *)0)
FILE *fopen(const char *name, const char *mode);    /* always NULL */
size_t fread(void *p, size_t s, size_t n, FILE *f);
size_t fwrite(const void *p, size_t s, size_t n, FILE *f);
int fclose(FILE *f);
int fseek(FILE *f, long off, int whence);
long ftell(FILE *f);
#define SEEK_SET 0
#define SEEK_END 2
int printf(const char *fmt, ...);
int fprintf(FILE *f, const char *fmt, ...);
int sprintf(char *buf, const char *fmt, ...);
int vsnprintf(char *buf, size_t n, const char *fmt, va_list ap);
#endif
