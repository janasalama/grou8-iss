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
        ldr r0,=buf
        movs r1,#1
        movs r2,#2
        movs r3,#3
        stm r0!,{r1,r2,r3}
        ldr r5,=buf
        subs r6,r0,r5
        ldm r5!,{r1,r2,r3}
        mov r0,r1
        svc #0x12
        movs r0,#32
        svc #0x10
        mov r0,r2
        svc #0x12
        movs r0,#32
        svc #0x10
        mov r0,r3
        svc #0x12
        movs r0,#32
        svc #0x10
        mov r0,r6
        svc #0x12
        movs r0,#0
        svc #0x00
        .ltorg
        .section .bss
        .align 2
buf:    .space 16
