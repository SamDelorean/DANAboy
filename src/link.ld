/* DANAboy: flat image for DanaRun (kernel.img).
 * DanaRun loads it at an arbitrary address and jumps to byte 0;
 * start.S copies it to LOAD_ADDR before running absolute code. */
OUTPUT_FORMAT("elf32-m68k")
ENTRY(_start)
LOAD_ADDR = 0x2140;          /* the same one EmuTOS uses on the Dana */
SECTIONS
{
    . = LOAD_ADDR;
    __image_start = .;
    .text : { KEEP(*(.text.entry)) *(.text .text.*) }
    .rodata : { *(.rodata .rodata.*) }
    .data : { *(.data .data.*) . = ALIGN(4); }
    __image_end = .;
    .bss (NOLOAD) : { __bss_start = .; *(.bss .bss.* COMMON) . = ALIGN(4); __bss_end = .; }
    __stack_top = 0x100000;  /* 1 MiB: well below the end of SDRAM (8/16 MiB) */
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
