@ --trace: one line per instruction, checked against expected.trace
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
        movs r0, #5
        movs r1, #3
        adds r2, r0, r1
        push {r2}
        pop  {r3}
        movs r0, #0
        svc  #0x00
