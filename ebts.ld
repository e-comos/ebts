/*
 * ebts.ld - Linker script for E-comOS flat binary
 * Load address: 0x500000
 * Stack: 0x600000 - 0x610000 (64KB, mapped by ebts_load)
 */

OUTPUT_FORMAT(binary)
ENTRY(_start)

SECTIONS {
    /* Code segment: 0x500000 */
    . = 0x500000;

    .text : {
        *(.text.entry)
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

    /* Stack segment: 0x600000 to 0x610000 (64KB) */
    . = 0x600000;
    __stack_bottom = .;
    . += 0x10000;          /* 64KB stack */
    __stack_top = .;

    /DISCARD/ : {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
    }
}/*
 * ebts.ld - Linker script for E-comOS flat binary
 * Load address: 0x500000
 * Stack: 0x600000 - 0x610000 (64KB, mapped by ebts_load)
 */

OUTPUT_FORMAT(binary)
ENTRY(_start)

SECTIONS {
    /* Code segment: 0x500000 */
    . = 0x500000;

    .text : {
        *(.text.entry)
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

    /* Stack segment: 0x600000 to 0x610000 (64KB) */
    . = 0x600000;
    __stack_bottom = .;
    . += 0x10000;          /* 64KB stack */
    __stack_top = .;

    /DISCARD/ : {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
    }
}/*
 * ebts.ld - Linker script for E-comOS flat binary
 * Load address: 0x500000
 * Stack: 0x600000 - 0x610000 (64KB, mapped by ebts_load)
 */

OUTPUT_FORMAT(binary)
ENTRY(_start)

SECTIONS {
    /* Code segment: 0x500000 */
    . = 0x500000;

    .text : {
        *(.text.entry)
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

    /* Stack segment: 0x600000 to 0x610000 (64KB) */
    . = 0x600000;
    __stack_bottom = .;
    . += 0x10000;          /* 64KB stack */
    __stack_top = .;

    /DISCARD/ : {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
    }
}/*
 * ebts.ld - Linker script for E-comOS flat binary
 * Load address: 0x500000
 * Stack: 0x600000 - 0x610000 (64KB, mapped by ebts_load)
 */

OUTPUT_FORMAT(binary)
ENTRY(_start)

SECTIONS {
    /* Code segment: 0x500000 */
    . = 0x500000;

    .text : {
        *(.text.entry)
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

    /* Stack segment: 0x600000 to 0x610000 (64KB) */
    . = 0x600000;
    __stack_bottom = .;
    . += 0x10000;          /* 64KB stack */
    __stack_top = .;

    /DISCARD/ : {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
    }
}/*
 * ebts.ld - Linker script for E-comOS flat binary
 * Load address: 0x500000
 * Stack: 0x600000 - 0x610000 (64KB, mapped by ebts_load)
 */

OUTPUT_FORMAT(binary)
ENTRY(_start)

SECTIONS {
    /* Code segment: 0x500000 */
    . = 0x500000;

    .text : {
        *(.text.entry)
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

    /* Stack segment: 0x600000 to 0x610000 (64KB) */
    . = 0x600000;
    __stack_bottom = .;
    . += 0x10000;          /* 64KB stack */
    __stack_top = .;

    /DISCARD/ : {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
    }
}/*
 * ebts.ld - Linker script for E-comOS flat binary
 * Load address: 0x500000
 * Stack: 0x600000 - 0x610000 (64KB, mapped by ebts_load)
 */

OUTPUT_FORMAT(binary)
ENTRY(_start)

SECTIONS {
    /* Code segment: 0x500000 */
    . = 0x500000;

    .text : {
        *(.text.entry)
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

    /* Stack segment: 0x600000 to 0x610000 (64KB) */
    . = 0x600000;
    __stack_bottom = .;
    . += 0x10000;          /* 64KB stack */
    __stack_top = .;

    /DISCARD/ : {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
    }
}/*
 * ebts.ld - Linker script for E-comOS flat binary
 * Load address: 0x500000
 * Stack: 0x600000 - 0x610000 (64KB, mapped by ebts_load)
 */

OUTPUT_FORMAT(binary)
ENTRY(_start)

SECTIONS {
    /* Code segment: 0x500000 */
    . = 0x500000;

    .text : {
        *(.text.entry)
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

    /* Stack segment: 0x600000 to 0x610000 (64KB) */
    . = 0x600000;
    __stack_bottom = .;
    . += 0x10000;          /* 64KB stack */
    __stack_top = .;

    /DISCARD/ : {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
    }
}/*
 * ebts.ld - Linker script for E-comOS flat binary
 * Load address: 0x500000
 * Stack: 0x600000 - 0x610000 (64KB, mapped by ebts_load)
 */

OUTPUT_FORMAT(binary)
ENTRY(_start)

SECTIONS {
    /* Code segment: 0x500000 */
    . = 0x500000;

    .text : {
        *(.text.entry)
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

    /* Stack segment: 0x600000 to 0x610000 (64KB) */
    . = 0x600000;
    __stack_bottom = .;
    . += 0x10000;          /* 64KB stack */
    __stack_top = .;

    /DISCARD/ : {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
    }
}/*
 * ebts.ld - Linker script for E-comOS flat binary
 * Load address: 0x500000
 * Stack: 0x600000 - 0x610000 (64KB, mapped by ebts_load)
 */

OUTPUT_FORMAT(binary)
ENTRY(_start)

SECTIONS {
    /* Code segment: 0x500000 */
    . = 0x500000;

    .text : {
        *(.text.entry)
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

    /* Stack segment: 0x600000 to 0x610000 (64KB) */
    . = 0x600000;
    __stack_bottom = .;
    . += 0x10000;          /* 64KB stack */
    __stack_top = .;

    /DISCARD/ : {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
    }
}
