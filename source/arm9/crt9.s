    .arm
    .section .init, "ax"
    .global _start

_start:
    ldr     r13, =__stack_top
    mov     r0, #0
    ldr     r1, =__bss_start
    ldr     r2, =__bss_end
1:  cmp     r1, r2
    strlo   r0, [r1], #4
    blo     1b
    bl      main
hang:
    b       hang
