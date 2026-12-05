/* sdcard.h - ROM .gb desde una de las dos tarjetas SD (SPI1). */
#ifndef SDCARD_H
#define SDCARD_H
#include <stdint.h>
int sd_init(int card);                  /* 0 o 1 */
int sd_read(uint32_t lba, uint8_t *buf);
/* Copia la primera .GB del directorio raiz (tarjeta 0, si no la 1) a dest;
 * devuelve su tamano o 0. */
uint32_t sd_load_gb(uint8_t *dest, uint32_t max);
#endif
