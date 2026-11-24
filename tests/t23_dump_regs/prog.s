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
        movs r0,#5
        movs r1,#7
        cmp r0,r1
        svc #0x40
        movs r0,#0
        svc #0x00
