/*
 * start.S - DANAboy entry point from DanaRun.
 *
 * DanaRun (davidgiven/emutos, tools/danarun) gathers the image at an
 * arbitrary address and enters byte 0 through TRAP #0, in supervisor mode
 * with interrupts off. This code is position independent until the image
 * sits at LOAD_ADDR.
 *
 * Copyright (C) 2026 DANAboy. GPLv3 or later (see COPYING).
 */
    .cpu 68000
    .section .text.entry,"ax"
    .globl _start
_start:
    movew   #0x2700, %sr            | interrupts off (no Palm OS)
    leal    _start(%pc), %a0        | source: where DanaRun left us
    movel   #__image_start, %a1     | destination: link address
    movel   #__image_end, %d1
    subl    %a1, %d1                | program bytes
    /* If a ROM follows ("GBRM", length, data: tools/pack_rom.py),
     * copy it along with the program. */
    leal    (%a0,%d1.l), %a2
    cmpil   #0x4742524d, (%a2)
    bneb    5f
    movel   4(%a2), %d0
    addl    #8+3, %d0
    andib   #0xfc, %d0
    addl    %d0, %d1
5:  lsrl    #2, %d1                 | size in long words
    movel   #main_start, %a4

    /* Copy the copy routine to 0x1000 (outside both source and destination). */
    leal    copier(%pc), %a2
    movew   #0x1000, %a3
    movew   #(copier_end-copier)/2-1, %d0
1:  movew   (%a2)+, (%a3)+
    dbf     %d0, 1b
    jmp     0x1000

/* a0 = source, a1 = destination, d1 = long words, a4 = next step.
 * memmove semantics: source and destination may overlap. */
copier:
    cmpal   %a0, %a1
    beqb    3f
    bhib    2f
1:  movel   (%a0)+, (%a1)+          | destination below: copy forward
    subql   #1, %d1
    bneb    1b
    brab    3f
2:  movel   %d1, %d0                | destination above: copy backward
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
    /* The ROM landed right after the program, where the BSS goes: move it
     * to ROM_ADDR (src/gb_port.h) before clearing the BSS. */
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

/* Exceptions: each vector 2-47 enters its own stub, which pushes its
 * number and jumps to exc_common -> exc_report(number, frame) in C.
 * With Palm OS gone, a fault would otherwise end in the Palm ROM's handler. */
    .text
    .irp n,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47
exc_stub_\n:
    movew   #\n, -(%sp)
    jmp     exc_common
    .endr
    .globl exc_table
    .balign 4
exc_table:                          | stub addresses, vectors 2-47
    .irp n,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47
    .long   exc_stub_\n
    .endr
exc_common:
    movew   #0x2700, %sr
    moveml  %d0-%d7/%a0-%a7, -(%sp)
    movel   %sp, %a0
    movel   %a0, -(%sp)             | regs (16 longs), then number (word), frame
    jsr     exc_report
1:  stop    #0x2700
    brab    1b
