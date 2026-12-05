/* sdcard.h - ROM .gb desde la tarjeta SD (SPI1, la ranura de EmuTOS). */
#ifndef SDCARD_H
#define SDCARD_H
#include <stdint.h>
int sd_init(void);
int sd_read(uint32_t lba, uint8_t *buf);
/* Copia la primera .GB del directorio raiz a dest; devuelve su tamano o 0. */
uint32_t sd_load_gb(uint8_t *dest, uint32_t max);
#endif
