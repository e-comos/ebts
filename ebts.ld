/*
 * ebts.ld - Linker script for E-comOS flat binary
 * Load address: 0x500000
 * Stack: 0x5FF000-0x5FFFFF
 * Heap:  0x501000-0x5F0000
 */

OUTPUT_FORMAT(binary)

ENTRY(_start)

SECTIONS {
    . = 0x500000;

    .text : {
        *(.text.entry)   /* entry point first */
        *(.text*)
    }

    .rodata : {
        *(.rodata*)
    }

    .data : {
        *(.data*)
    }

    .bss : {
        __bss_start = .;
        *(.bss*)
        *(COMMON)
        __bss_end = .;
    }

    /DISCARD/ : {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
    }
}
