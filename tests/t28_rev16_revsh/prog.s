@ main(void) is not used. BONUS (interview challenge): REV16 and REVSH, run with --ext-rev16-revsh.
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
        ldr   r0, =0x12345678
        rev16 r1, r0            @ swap the two bytes inside each halfword: 0x34127856
        mov   r4, r0
        movs  r0, r1
        svc   #0x13
        movs  r0, #10
        svc   #0x10
        revsh r2, r4            @ swap the low halfword, then sign-extend: 0x00007856
        movs  r0, r2
        svc   #0x13
        movs  r0, #10
        svc   #0x10
        ldr   r3, =0x000080FF
        revsh r3, r3            @ 0xFF80 has bit 15 set, so sign-extended: 0xFFFFFF80
        movs  r0, r3
        svc   #0x13
        movs  r0, #10
        svc   #0x10
        movs  r0, #0
        svc   #0x00
        .ltorg
