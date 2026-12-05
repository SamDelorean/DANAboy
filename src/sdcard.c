/*
 * sdcard.c - lectura de la tarjeta SD de la ranura que usa EmuTOS (SPI1,
 * CS en PJ3, alimentacion en PB5) y busqueda de la ROM .gb en FAT16/FAT32.
 *
 * La puesta en marcha de SPI1 esta adaptada de spi_initialise() y sendrecv()
 * de bios/dana.c de EmuTOS (rama `dana` de davidgiven/emutos), Copyright (C)
 * 2013-2021 The EmuTOS development team, autor David Given, GPL v2 o
 * posterior. El protocolo SD (CMD0/8/55/41/58/16/17) y el lector FAT son
 * propios. Solo lectura.
 *
 * Copyright (C) 2026 DANAboy. GPLv3 o posterior (ver COPYING).
 */
#include <stdint.h>
#include "sdcard.h"
#include "gb_port.h"
#include "port/stdio.h"

#define R8(a)  (*(volatile uint8_t  *)(a))
#define R16(a) (*(volatile uint16_t *)(a))

#define PBDATA   R8 (0xfffff409)
#define PBDIR    R8 (0xfffff408)
#define PBPUEN   R8 (0xfffff40a)
#define PBSEL    R8 (0xfffff40b)
#define PFDIR    R8 (0xfffff428)
#define PFDATA   R8 (0xfffff429)
#define PFPUEN   R8 (0xfffff42a)
#define PFSEL    R8 (0xfffff42b)
#define PKDIR    R8 (0xfffff440)
#define PKDATA   R8 (0xfffff441)
#define PKPUEN   R8 (0xfffff442)
#define PKSEL    R8 (0xfffff443)
#define PJDIR    R8 (0xfffff438)
#define PJDATA   R8 (0xfffff439)
#define PJPUEN   R8 (0xfffff43a)
#define PJSEL    R8 (0xfffff43b)
#define SPIRXD   R16(0xfffff700)
#define SPITXD   R16(0xfffff702)
#define SPICONT1 R16(0xfffff704)
#define SPIINTCS R16(0xfffff706)
#define SPITEST  R16(0xfffff708)
#define SPISPC   R16(0xfffff70a)
#define PLLFSR   R16(0xfffff202)

static void delay_ms(int ms)
{
    /* PLLFSR bit 15 cambia a 32768 Hz: 33 flancos ~ 1 ms. */
    int edges = ms * 33;
    uint16_t then = PLLFSR & 0x8000;
    while (edges > 0) {
        uint16_t now = PLLFSR & 0x8000;
        if (now != then) { then = now; edges--; }
    }
}

static int card;                    /* 0: PJ3/PB5, 1: PF2/PK5 */

static void spi_init(void)
{
    PBDATA &= ~(1 << 5);            /* las dos tarjetas apagadas */
    PBDIR |= 1 << 5;
    PBPUEN &= ~(1 << 5);
    PBSEL |= 1 << 5;
    PKDATA &= ~(1 << 5);
    PKDIR |= 1 << 5;
    PKPUEN &= ~(1 << 5);
    PKSEL |= 1 << 5;
    PJDATA |= 0x08;                 /* CS de ambas en alto */
    PJDIR |= 0x08;
    PJPUEN &= 0xf3;
    PJSEL |= 0x08;
    PFDATA |= 0x04;
    PFDIR |= 0x04;
    PFPUEN &= ~0x04;
    PFSEL |= 0x04;
    delay_ms(100);
    if (card == 0) PBDATA |= 1 << 5; else PKDATA |= 1 << 5;
    delay_ms(100);
    PJDIR &= 0xf8;                  /* PJ0-2 a SPI1 */
    PJPUEN &= 0xf8;
    PJSEL &= 0xf8;
    SPISPC = 0;
    SPIINTCS = 0;
    SPICONT1 = (1 << 10) | (1 << 9) | 7 | (5 << 13);   /* maestro, 8 bits, /256 */
    SPITEST = 0;
}

static uint8_t xfer(uint8_t c)
{
    while (SPIINTCS & (1 << 2))
        ;
    SPITXD = c;
    SPICONT1 |= 1 << 8;
    while (SPICONT1 & (1 << 8))
        ;
    return (uint8_t)SPIRXD;
}

static void cs(int on)
{
    if (card == 0) { if (on) PJDATA &= ~0x08; else PJDATA |= 0x08; }
    else { if (on) PFDATA &= ~0x04; else PFDATA |= 0x04; }
}

static uint8_t cmd(uint8_t c, uint32_t arg, uint8_t crc)
{
    uint8_t r;
    int i;
    xfer(0xff);
    xfer(0x40 | c);
    xfer(arg >> 24); xfer(arg >> 16); xfer(arg >> 8); xfer(arg);
    xfer(crc);
    for (i = 0; i < 16; i++) {
        r = xfer(0xff);
        if (!(r & 0x80)) return r;
    }
    return 0xff;
}

static int sd_hc;                   /* direccion por bloques (SDHC) */

int sd_init(int which)
{
    card = which;
    int i;
    uint8_t r;
    spi_init();
    cs(0);
    for (i = 0; i < 10; i++) xfer(0xff);
    cs(1);
    r = cmd(0, 0, 0x95);
    if (r != 0x01) { cs(0); printf("SD%d: sin tarjeta (CMD0 %02x)\n", card, r); return 0; }
    r = cmd(8, 0x1aa, 0x87);
    if (r == 0x01) { for (i = 0; i < 4; i++) xfer(0xff); }
    for (i = 0; i < 1000; i++) {
        cmd(55, 0, 0x65);
        r = cmd(41, 0x40000000, 0x77);
        if (r == 0) break;
        delay_ms(1);
    }
    if (r) { cs(0); printf("SD%d: no arranca (ACMD41 %02x)\n", card, r); return 0; }
    sd_hc = 0;
    if (cmd(58, 0, 0xfd) == 0) {
        uint8_t ocr0 = xfer(0xff);
        xfer(0xff); xfer(0xff); xfer(0xff);
        sd_hc = (ocr0 & 0x40) != 0;
    }
    cmd(16, 512, 0x15);
    cs(0);
    xfer(0xff);
    SPICONT1 = (SPICONT1 & 0x1fff) | (0 << 13);         /* /8 */
    printf("SD%d: lista (%s)\n", card, sd_hc ? "SDHC" : "SD");
    return 1;
}

int sd_read(uint32_t lba, uint8_t *buf)
{
    int i;
    uint8_t r;
    cs(1);
    r = cmd(17, sd_hc ? lba : lba * 512, 0xff);
    if (r) { cs(0); return 0; }
    for (i = 0; i < 100000; i++) {
        r = xfer(0xff);
        if (r != 0xff) break;
    }
    if (r != 0xfe) { cs(0); return 0; }
    for (i = 0; i < 512; i++) buf[i] = xfer(0xff);
    xfer(0xff); xfer(0xff);         /* CRC */
    cs(0);
    xfer(0xff);
    return 1;
}

/* ---- FAT16/FAT32 de solo lectura: primera .GB del directorio raiz. */

static uint8_t sec[512] __attribute__((aligned(4)));
static uint32_t fat_start, data_start, root_start, root_secs, root_clus;
static uint8_t spc, fat32;

static uint16_t le16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }
static uint32_t le32(const uint8_t *p) { return le16(p) | (uint32_t)le16(p + 2) << 16; }

static int mount(void)
{
    uint32_t part = 0, fatsz, total, rsv;
    if (!sd_read(0, sec)) return 0;
    if (sec[510] != 0x55 || sec[511] != 0xaa) return 0;
    /* MBR o directamente un sector de arranque FAT */
    if (!(sec[0] == 0xeb || sec[0] == 0xe9) || le16(sec + 11) != 512) {
        part = le32(sec + 446 + 8);
        if (!sd_read(part, sec)) return 0;
    }
    if (le16(sec + 11) != 512) return 0;
    spc = sec[13];
    rsv = le16(sec + 14);
    fatsz = le16(sec + 22) ? le16(sec + 22) : le32(sec + 36);
    total = le16(sec + 19) ? le16(sec + 19) : le32(sec + 32);
    (void)total;
    fat_start = part + rsv;
    root_secs = (le16(sec + 17) * 32 + 511) / 512;
    root_start = fat_start + sec[16] * fatsz;
    data_start = root_start + root_secs;
    fat32 = le16(sec + 17) == 0;
    root_clus = fat32 ? le32(sec + 44) : 0;
    return 1;
}

static uint32_t next_cluster(uint32_t c)
{
    uint32_t off = fat32 ? c * 4 : c * 2;
    if (!sd_read(fat_start + off / 512, sec)) return 0x0ffffff7;
    if (fat32) return le32(sec + off % 512) & 0x0fffffff;
    c = le16(sec + off % 512);
    return c >= 0xfff7 ? 0x0ffffff8 | (c & 7) : c;
}

static uint32_t clus_lba(uint32_t c) { return data_start + (c - 2) * spc; }

/* Recorre el directorio raiz; devuelve la entrada de la primera .GB. */
static int find_gb(uint32_t *first, uint32_t *size, char *name)
{
    uint32_t c = root_clus, n = 0, s;
    for (;;) {
        uint32_t lba, count;
        if (fat32) {
            if (c < 2 || c >= 0x0ffffff8) return 0;
            lba = clus_lba(c); count = spc;
        } else {
            if (n) return 0;
            lba = root_start; count = root_secs;
        }
        for (s = 0; s < count; s++) {
            int e;
            if (!sd_read(lba + s, sec)) return 0;
            for (e = 0; e < 16; e++) {
                const uint8_t *d = sec + e * 32;
                if (d[0] == 0) return 0;
                if (d[0] == 0xe5 || (d[11] & 0x18)) continue;   /* borrada, dir, etiqueta */
                if (d[8] == 'G' && d[9] == 'B' && d[10] == ' ') {
                    int i;
                    for (i = 0; i < 11; i++) name[i] = d[i];
                    name[11] = 0;
                    *first = le16(d + 26) | (uint32_t)le16(d + 20) << 16;
                    *size = le32(d + 28);
                    return 1;
                }
            }
        }
        n++;
        if (fat32) c = next_cluster(c);
    }
}

uint32_t sd_load_gb(uint8_t *dest, uint32_t max)
{
    uint32_t c = 0, size = 0, done = 0;
    char name[12];
    int which, found = 0;
    for (which = 0; which < 2 && !found; which++) {
        if (!sd_init(which)) continue;
        if (!mount()) { printf("SD%d: no es FAT16/FAT32\n", which); continue; }
        found = find_gb(&c, &size, name);
        if (!found) printf("SD%d: no hay ningun .GB en la raiz\n", which);
    }
    if (!found) return 0;
    printf("SD%d: %s, %u bytes\n", card, name, size);
    if (size > max) { printf("SD: la ROM no cabe (max %u)\n", max); return 0; }
    while (done < size && c >= 2 && c < 0x0ffffff8) {
        uint32_t s, lba = clus_lba(c);
        for (s = 0; s < spc && done < size; s++) {
            if (!sd_read(lba + s, dest + done)) { printf("SD: error de lectura\n"); return 0; }
            done += 512;
        }
        c = next_cluster(c);
    }
    return done >= size ? size : 0;
}
