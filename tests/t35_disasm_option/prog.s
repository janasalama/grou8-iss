@ --disasm: prints the listing and does not run the program
        .syntax unified
        .cpu cortex-m0
        .thumb
        .section .vectors,"a"
        .word 0x20040000
        .word _start
        .text
        .thumb_func
        .global _start
_start:
        movs r0, #5
        adds r0, r0, #1
        lsls r1, r0, #2
        bl   f
        movs r0, #0
        svc  #0x00
        .thumb_func
f:      bx   lr
