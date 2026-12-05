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
        movs r0, #15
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

        .text

        .thumb_func
        .global func
func:   push    {r4, r5, lr}
        cmp     r0, #2
        blt     1f
        movs    r4, r0
        subs    r0, #1
        bl      func
        movs    r5, r0
        subs    r0, r4, #2
        bl      func
        adds    r0, r0, r5
1:      pop     {r4, r5, pc}
