@ main(void) is not used: this image enters at _start.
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
        movs r2,#1
        movs r2,#2
        movs r2,#3
        svc #0x30
        mov r4,r1
        svc #0x12
        movs r0,#10
        svc #0x10
        mov r0,r4
        svc #0x12
        movs r0,#0
        svc #0x00
