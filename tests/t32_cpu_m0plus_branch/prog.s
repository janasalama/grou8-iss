@ --cpu m0plus: taken branch costs 1 extra. Delta = mov 1 + b (1+1) + svc 1 = 4 (plain M0 would give 5)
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
        b    skip
        nop
skip:
        svc  #0x31
        subs r0, r0, r4
        svc  #0x12              @ PUTINT
        movs r0, #0
        svc  #0x00
