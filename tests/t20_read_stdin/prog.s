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
        movs r0,#0
        ldr r1,=buf
        movs r2,#5
        svc #0x22
        mov r4,r0
        svc #0x12
        movs r0,#1
        ldr r1,=buf
        mov r2,r4
        svc #0x23
        movs r0,#0
        ldr r1,=buf
        movs r2,#5
        svc #0x22
        svc #0x12
        movs r0,#1
        ldr r1,=buf
        movs r2,#5
        svc #0x22
        svc #0x12
        movs r0,#0
        svc #0x00
        .ltorg
        .section .bss
        .align 2
buf:    .space 8
