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

        .macro FLAGS
        mov r0, r8
        bpl 1f
        mov r0, r9
1:      svc #0x10
        mov r0, r8
        bne 2f
        mov r0, r9
2:      svc #0x10
        mov r0, r8
        bcc 3f
        mov r0, r9
3:      svc #0x10
        mov r0, r8
        bvc 4f
        mov r0, r9
4:      svc #0x10
        movs r0,#10
        svc #0x10
        .endm
_start:
        movs r0,#'0'
        mov r8,r0
        movs r0,#'1'
        mov r9,r0

        ldr r0, =data
        ldm r0, {r0, r1}
        svc #0x13
        movs r0,#32
        svc #0x10
        mov r0,r1
        svc #0x13
        movs r0,#10
        svc #0x10
        ldr r2, =data
        ldm r2!, {r3}
        ldr r0, =data
        subs r2,r2,r0
        mov r0,r2
        svc #0x12
        movs r0,#0
        svc #0x00
        .ltorg
        .align 2
data:   .word 0x11
        .word 0x22
