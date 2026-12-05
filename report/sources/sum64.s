@ main(void) is not used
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
        svc  #0x31
        mov  r4, r0
        svc  #0x30
        mov  r5, r0
        ldr r0, =data
        movs r1, #16
        bl   func
        mov  r6, r0
        mov  r7, r1
        svc  #0x31
        mov  r8, r0
        svc  #0x30
        subs r5, r0, r5
        mov  r0, r8
        subs r4, r0, r4
        movs r0, r4
        svc  #0x12
        movs r0, #32
        svc  #0x10
        movs r0, r5
        svc  #0x12
        movs r0, #32
        svc  #0x10
        movs r0, r6
        svc  #0x12
        movs r0, #32
        svc  #0x10
        movs r0, r7
        svc  #0x12
        movs r0, #10
        svc  #0x10
        movs r0, #0
        svc  #0x00
        .ltorg
        .data
        .balign 4
data:
        .word 0xffffffff, 0x00000001
        .word 0x00000001, 0x00000002
        .word 0xffffffff, 0x00000000
        .word 0x00000000, 0x7fffffff
        .word 0xfffffff0, 0x00000003
        .word 0x00000000, 0x00000001
        .word 0xfffffffe, 0x00000000
        .word 0x0000000f, 0x00000012
        .word 0xffffffff, 0x00000005
        .word 0x00000007, 0x00000007
        .word 0xffffffff, 0x00000000
        .word 0xffffffff, 0x00000040
        .word 0xffffffff, 0x00000001
        .word 0x0000000a, 0x0000000a
        .word 0x00000001, 0x00000000
        .word 0xfffffff9, 0x00000009

        .text

        .thumb_func
        .global func
func:   push    {r4, r5}
        movs    r2, #0
        movs    r3, #0
1:      ldr     r4, [r0, #0]
        ldr     r5, [r0, #4]
        adds    r2, r2, r4
        adcs    r3, r5
        adds    r0, #8
        subs    r1, #1
        bne     1b
        movs    r0, r2
        movs    r1, r3
        pop     {r4, r5}
        bx      lr
