/*
 * gb_glue.S - llamadas del codigo JIT de gb6 a C.
 *
 * gb6 se compilo para Retro68, que pasa los argumentos u16/u8 en 2 bytes
 * (sin promocion a int): el codigo generado apila dmg (4), direccion (2) y
 * dato (2, byte alto). GCC de m68k-linux espera 4 bytes por argumento. Estos
 * puentes reordenan la pila y llaman a las funciones de dmg.c. Conservan
 * d2-d7/a2-a6 como cualquier funcion C.
 *
 * Copyright (C) 2026 DANAboy. GPLv3 o posterior (ver COPYING).
 */
    .text
    .globl glue_read, glue_read16, glue_write, glue_write16, glue_ei_di, glue_mbc_write
    .globl glue_mbc_fn

| u8 dmg_read(void *dmg, u16 addr): pila 4=dmg 8=addr.w
glue_read:
    moveq   #0, %d0
    movew   8(%sp), %d0
    movel   %d0, -(%sp)
    movel   8(%sp), -(%sp)
    jsr     dmg_read
    addql   #8, %sp
    rts

glue_read16:
    moveq   #0, %d0
    movew   8(%sp), %d0
    movel   %d0, -(%sp)
    movel   8(%sp), -(%sp)
    jsr     dmg_read16
    addql   #8, %sp
    rts

| void dmg_ei_di(void *dmg, u16 enabled): pila 4=dmg 8=enabled.w
glue_ei_di:
    moveq   #0, %d0
    movew   8(%sp), %d0
    movel   %d0, -(%sp)
    movel   8(%sp), -(%sp)
    jsr     dmg_ei_di
    addql   #8, %sp
    rts

| void dmg_write(void *dmg, u16 addr, u8 data): pila 4=dmg 8=addr.w 10=dato (byte alto)
glue_write:
    lea     dmg_write, %a0
    bras    write_common
| int mbc->write(struct dmg *, u16, u8): misma pila
glue_mbc_write:
    movel   glue_mbc_fn, %a0
write_common:
    moveq   #0, %d0
    moveb   10(%sp), %d0
    movel   %d0, -(%sp)
    moveq   #0, %d0
    movew   12(%sp), %d0
    movel   %d0, -(%sp)
    movel   12(%sp), -(%sp)
    jsr     (%a0)
    lea     12(%sp), %sp
    rts

| void dmg_write16(void *dmg, u16 addr, u16 data): pila 4=dmg 8=addr.w 10=data.w
glue_write16:
    moveq   #0, %d0
    movew   10(%sp), %d0
    movel   %d0, -(%sp)
    moveq   #0, %d0
    movew   12(%sp), %d0
    movel   %d0, -(%sp)
    movel   12(%sp), -(%sp)
    jsr     dmg_write16
    lea     12(%sp), %sp
    rts

    .data
    .balign 2
glue_mbc_fn:
    .long   0

    .section .note.GNU-stack,"",%progbits
