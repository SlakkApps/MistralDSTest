ENTRY(_start)

MEMORY
{
    MAIN (rwx) : ORIGIN = 0x02000000, LENGTH = 4M
}

SECTIONS
{
    .text : {
        KEEP(*(.init))
        *(.text*)
        *(.rodata*)
        *(.data*)
        . = ALIGN(4);
    } > MAIN

    __bss_start = .;
    .bss (NOLOAD) : {
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
    } > MAIN
    __bss_end = .;
}

__stack_top = 0x03808000;
