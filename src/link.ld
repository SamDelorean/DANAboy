/* DANAboy: imagen plana para DanaRun (kernel.img).
 * DanaRun la carga en una direccion arbitraria y salta al byte 0;
 * start.S la copia a LOAD_ADDR antes de ejecutar codigo absoluto. */
OUTPUT_FORMAT("elf32-m68k")
ENTRY(_start)
LOAD_ADDR = 0x2140;          /* la misma que usa EmuTOS en la Dana */
SECTIONS
{
    . = LOAD_ADDR;
    __image_start = .;
    .text : { KEEP(*(.text.entry)) *(.text .text.*) }
    .rodata : { *(.rodata .rodata.*) }
    .data : { *(.data .data.*) . = ALIGN(4); }
    __image_end = .;
    .bss (NOLOAD) : { __bss_start = .; *(.bss .bss.* COMMON) . = ALIGN(4); __bss_end = .; }
    __stack_top = 0x100000;  /* 1 MiB: muy por debajo de la SDRAM (8/16 MiB) */
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
