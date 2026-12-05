#ifndef DANABOY_STDLIB_H
#define DANABOY_STDLIB_H
#include <stddef.h>
void *malloc(size_t n);
void *calloc(size_t n, size_t s);
void free(void *p);
void exit(int code) __attribute__((noreturn));
#endif
