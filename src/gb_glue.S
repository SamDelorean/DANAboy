/*
 * gb_glue.S - calls from gb6's JIT code into C.
 *
 * gb6 was built with Retro68, which passes u16/u8 arguments in 2 bytes
 * (no promotion to int): the generated code pushes dmg (4), address (2) and
 * data (2, high byte). m68k-linux GCC expects 4 bytes per argument. These
 * bridges rearrange the stack and call the dmg.c functions. They preserve
 * d2-d7/a2-a6 like any C function.
 *
 * Copyright (C) 2026 DANAboy. GPLv3 or later (see COPYING).
 */
    .text
    .globl glue_read, glue_read16, glue_write, glue_write16, glue_ei_di, glue_mbc_write
    .globl glue_mbc_fn

| u8 dmg_read(void *dmg, u16 addr): stack 4=dmg 8=addr.w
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

| void dmg_ei_di(void *dmg, u16 enabled): stack 4=dmg 8=enabled.w
glue_ei_di:
    moveq   #0, %d0
    movew   8(%sp), %d0
    movel   %d0, -(%sp)
    movel   8(%sp), -(%sp)
    jsr     dmg_ei_di
    addql   #8, %sp
    rts

| void dmg_write(void *dmg, u16 addr, u8 data): stack 4=dmg 8=addr.w 10=data (high byte)
glue_write:
    lea     dmg_write, %a0
    bras    write_common
| int mbc->write(struct dmg *, u16, u8): same stack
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

| void dmg_write16(void *dmg, u16 addr, u16 data): stack 4=dmg 8=addr.w 10=data.w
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
