/* sdcard.h - .gb ROM from one of the two SD cards (SPI1). */
#ifndef SDCARD_H
#define SDCARD_H
#include <stdint.h>
int sd_init(int card);                  /* 0 or 1 */
int sd_read(uint32_t lba, uint8_t *buf);
/* Copies the first .GB in the root directory (card 0, else card 1) to dest;
 * returns its size or 0. */
uint32_t sd_load_gb(uint8_t *dest, uint32_t max);
#endif
