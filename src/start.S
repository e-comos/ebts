/*
 * start.S - Entry point for E-comOS flat binary
 * Sets RSP to 0x700000 (stack top, mapped by ebts_load)
 * then calls main()
 */

.global _start
.extern main

.section .text.entry, "ax"
_start:
    /* Clear frame pointer for stack trace termination */
    xor %rbp, %rbp

    /* Set RSP to the mapped stack top (0x700000) */
    mov $__stack_top, %rsp
    /* 16-byte alignment per x86_64 ABI */
    and $-16, %rsp

    /* Call C entry point */
    call main

    /* If main returns, hang safely in ring 3 */
.L_hang:
    pause
    jmp .L_hang
