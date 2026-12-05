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
        movs r1, #20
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
        ldr  r6, =data
        movs r7, #20
pr:     ldr  r0, [r6, #0]
        svc  #0x12
        movs r0, #32
        svc  #0x10
        adds r6, #4
        subs r7, #1
        bne  pr
        movs r0, #0
        svc  #0x00
        .ltorg
        .data
        .balign 4
data:  .word 17, -4, 92, 33, 0, 58, -71, 8, 25, 64, 3, 99, -20, 41, 12, 77, 5, -9, 50, 28

        .text

        .thumb_func
        .global func
func:   push    {r4, r5}
        subs    r1, #1
2:      movs    r2, r0
        movs    r3, r1
1:      ldr     r4, [r2, #0]
        ldr     r5, [r2, #4]
        cmp     r4, r5
        ble     3f
        str     r5, [r2, #0]
        str     r4, [r2, #4]
3:      adds    r2, #4
        subs    r3, #1
        bne     1b
        subs    r1, #1
        bne     2b
        pop     {r4, r5}
        bx      lr
