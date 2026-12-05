/*
 * start.S - entrada de DANAboy desde DanaRun.
 *
 * DanaRun (davidgiven/emutos, tools/danarun) junta la imagen en una
 * direccion arbitraria y entra en el byte 0 por TRAP #0, en modo
 * supervisor y con interrupciones apagadas. Este codigo es independiente
 * de posicion hasta que la imagen queda en LOAD_ADDR.
 *
 * Copyright (C) 2026 DANAboy. GPLv3 o posterior (ver COPYING).
 */
    .cpu 68000
    .section .text.entry,"ax"
    .globl _start
_start:
    movew   #0x2700, %sr            | interrupciones apagadas (sin Palm OS)
    leal    _start(%pc), %a0        | origen: donde DanaRun nos dejo
    movel   #__image_start, %a1     | destino: direccion de enlace
    movel   #__image_end, %d1
    subl    %a1, %d1                | bytes del programa
    /* Si detras viene una ROM ("GBRM", longitud, datos: tools/pack_rom.py),
     * se copia junto con el programa. */
    leal    (%a0,%d1.l), %a2
    cmpil   #0x4742524d, (%a2)
    bneb    5f
    movel   4(%a2), %d0
    addl    #8+3, %d0
    andib   #0xfc, %d0
    addl    %d0, %d1
5:  lsrl    #2, %d1                 | tamano en palabras largas
    movel   #main_start, %a4

    /* Copiar la rutina de copia a 0x1000 (fuera del origen y del destino). */
    leal    copier(%pc), %a2
    movew   #0x1000, %a3
    movew   #(copier_end-copier)/2-1, %d0
1:  movew   (%a2)+, (%a3)+
    dbf     %d0, 1b
    jmp     0x1000

/* a0 = origen, a1 = destino, d1 = palabras largas, a4 = siguiente paso.
 * Semantica memmove: el origen y el destino pueden solaparse. */
copier:
    cmpal   %a0, %a1
    beqb    3f
    bhib    2f
1:  movel   (%a0)+, (%a1)+          | destino debajo: hacia delante
    subql   #1, %d1
    bneb    1b
    brab    3f
2:  movel   %d1, %d0                | destino encima: hacia atras
    lsll    #2, %d0
    addal   %d0, %a0
    addal   %d0, %a1
4:  movel   -(%a0), -(%a1)
    subql   #1, %d1
    bneb    4b
3:  jmp     (%a4)
copier_end:

main_start:
    movel   #__stack_top, %sp
    /* La ROM quedo justo despues del programa, donde va el BSS: llevarla a
     * ROM_ADDR (src/gb_port.h) antes de borrar el BSS. */
    movel   #__image_end, %a0
    cmpil   #0x4742524d, (%a0)+
    bneb    7f
    movel   (%a0)+, %d0
    movel   %d0, rom_len
    movel   #0x340000, %a1
    addql   #3, %d0
    lsrl    #2, %d0
6:  movel   (%a0)+, (%a1)+
    subql   #1, %d0
    bneb    6b
7:
    movel   #__bss_start, %a0
    movel   #__bss_end, %a1
1:  cmpal   %a1, %a0
    bccb    2f
    clrl    (%a0)+
    brab    1b
2:  jsr     main
3:  stop    #0x2700
    brab    3b

    .section .note.GNU-stack,"",%progbits
