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

        .macro FLAGS_C
        mov r0, r8
        bcc 1f
        mov r0, r9
1:      svc #0x10
        movs r0,#10
        svc #0x10
        .endm
_start:
        movs r0,#'0'
        mov r8,r0
        movs r0,#'1'
        mov r9,r0
        ldr r6, =0x80000001
        movs r1,#0
        mov r0,r6
        movs r3,#0
        adds r3,r3,r3
        asrs r0,r1
        mov r4,r0
        mov r0,r4
        svc #0x13
        movs r0,#32
        svc #0x10
        mov r0,r4
        FLAGS_C
        movs r1,#31
        mov r0,r6
        movs r3,#0
        adds r3,r3,r3
        asrs r0,r1
        mov r4,r0
        mov r0,r4
        svc #0x13
        movs r0,#32
        svc #0x10
        mov r0,r4
        FLAGS_C
        movs r1,#32
        mov r0,r6
        movs r3,#0
        adds r3,r3,r3
        asrs r0,r1
        mov r4,r0
        mov r0,r4
        svc #0x13
        movs r0,#32
        svc #0x10
        mov r0,r4
        FLAGS_C
        movs r1,#33
        mov r0,r6
        movs r3,#0
        adds r3,r3,r3
        asrs r0,r1
        mov r4,r0
        mov r0,r4
        svc #0x13
        movs r0,#32
        svc #0x10
        mov r0,r4
        FLAGS_C
        movs r1,#255
        mov r0,r6
        movs r3,#0
        adds r3,r3,r3
        asrs r0,r1
        mov r4,r0
        mov r0,r4
        svc #0x13
        movs r0,#32
        svc #0x10
        mov r0,r4
        FLAGS_C
        movs r0,#0
        svc #0x00
        .ltorg
