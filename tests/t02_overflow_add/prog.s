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

        movs r4,#1
        lsls r4,r4,#31
        mvns r1,r4
        movs r2,#1
        adds r1,r1,r2
        FLAGS
        adds r4,r4,r4
        FLAGS
        movs r0,#0
        svc #0x00
