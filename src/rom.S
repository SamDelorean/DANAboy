/* rom.S - la ROM Game Boy viaja dentro de kernel.img (make ROM=...).
 * build/rom.gb no se sube al repositorio. GPLv3 o posterior (ver COPYING). */
    .section .data.rom,"aw"
    .balign 4
    .globl rom_image_size, rom_image
rom_image_size:
    .long rom_end - rom_image
    .balign 16
rom_image:
    .incbin "build/rom.gb"
rom_end:
    .balign 4
    .section .note.GNU-stack,"",%progbits
