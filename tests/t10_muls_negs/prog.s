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

        movs r0,#7
        movs r1,#6
        muls r0,r1,r0
        svc #0x12
        movs r0,#10
        svc #0x10
        movs r1,#0
        negs r1,r1
        FLAGS
        movs r1,#1
        lsls r1,r1,#31
        negs r1,r1
        FLAGS
        movs r1,#5
        negs r0,r1
        svc #0x12
        movs r0,#0
        svc #0x00
