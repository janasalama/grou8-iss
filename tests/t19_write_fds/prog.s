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
        movs r0,#1
        ldr r1,=msg
        movs r2,#3
        svc #0x23
        svc #0x12
        movs r0,#10
        svc #0x10
        movs r0,#3
        ldr r1,=msg
        movs r2,#3
        svc #0x23
        svc #0x12
        movs r0,#0
        svc #0x00
        .ltorg
        .section .rodata
msg:    .ascii "hi\n"
