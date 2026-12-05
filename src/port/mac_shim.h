/* mac_shim.h - the little of the Mac Toolbox used by the gb6 files copied
 * as is (third_party/gb6). Implemented in src/gb_port.c. */
#ifndef DANABOY_MAC_SHIM_H
#define DANABOY_MAC_SHIM_H
#include <stdint.h>
typedef unsigned char Boolean;
unsigned long TickCount(void);              /* 1/60 s since boot */
void GetDateTime(unsigned long *secs);      /* seconds since 1904 */
void FlushCodeCache(void);                  /* the 68000 has no cache */
Boolean TrapAvailable(short trap);          /* always false */
void set_status_bar(const char *str);
#endif
