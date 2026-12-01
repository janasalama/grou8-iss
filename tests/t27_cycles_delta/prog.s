@ main(void) is not used. CYCLES twice with three plain instructions between: the delta must be 4.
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
        svc  #0x31              @ A = cycles, counting this svc
        mov  r4, r0
        movs r1, #1
        adds r1, #1
        svc  #0x31              @ B = cycles, counting this svc
        subs r0, r0, r4         @ B - A = mov + movs + adds + svc = 4
        svc  #0x12              @ PUTINT
        movs r0, #0
        svc  #0x00
