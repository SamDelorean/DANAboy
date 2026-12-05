/* mac_shim.h - lo poco de la Toolbox de Mac que usan los archivos de gb6
 * copiados tal cual (third_party/gb6). Implementado en src/gb_port.c. */
#ifndef DANABOY_MAC_SHIM_H
#define DANABOY_MAC_SHIM_H
#include <stdint.h>
typedef unsigned char Boolean;
unsigned long TickCount(void);              /* 1/60 s desde el arranque */
void GetDateTime(unsigned long *secs);      /* segundos desde 1904 */
void FlushCodeCache(void);                  /* el 68000 no tiene cache */
Boolean TrapAvailable(short trap);          /* siempre falso */
void set_status_bar(const char *str);
#endif
