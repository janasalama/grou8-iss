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
        adr r0, msg
        svc #0x11
        movs r0,#0
        svc #0x00
        .balign 4
msg:    .asciz "adr ok"
