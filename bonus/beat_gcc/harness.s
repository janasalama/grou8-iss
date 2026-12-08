@ main(void) is not used: entry is _start.
@ Calls popcount32 on each test input, prints "input -> result" and exits.
        .syntax unified
        .cpu cortex-m0
        .thumb
        .section .vectors, "a"
        .word 0x20040000
        .word _start
        .text
        .thumb_func
        .global _start
_start:
        ldr     r4, =inputs
        movs    r5, #NIN
next:
        ldr     r0, [r4]
        svc     #0x13           @ PUTHEX input
        movs    r0, #32
        svc     #0x10
        ldr     r0, [r4]
        bl      popcount32
        svc     #0x12           @ PUTINT result
        movs    r0, #10
        svc     #0x10
        adds    r4, r4, #4
        subs    r5, r5, #1
        bne     next
        movs    r0, #0
        svc     #0x00
        .ltorg
        .section .rodata
        .align 2
inputs: .word 0x00000000, 0x00000001, 0x000000FF, 0x80000000, 0x12345678, 0xF0F0F0F0, 0xFFFFFFFF
        .equ NIN, 7
