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

        movs r0,#1
        movs r1,#2
        movs r2,#3
        push {r0,r1,r2}
        pop {r4,r5,r6}
        mov r0,r4
        svc #0x12
        mov r0,r5
        svc #0x12
        mov r0,r6
        svc #0x12
        movs r0,#10
        svc #0x10
        ldr r1, =buf
        movs r0,#0x80
        strb r0,[r1,#0]
        ldrb r0,[r1,#0]
        svc #0x12
        movs r0,#32
        svc #0x10
        movs r2,#0
        ldrsb r0,[r1,r2]
        svc #0x12
        ldr r0, =0x12348001
        strh r0,[r1,#2]
        movs r2,#2
        ldrsh r0,[r1,r2]
        svc #0x12
        movs r0,#0
        svc #0x00
        .ltorg
        .section .bss
        .align 2
buf:    .space 8
