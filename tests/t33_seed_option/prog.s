@ --seed 1: first xorshift32 value is 0x00042021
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
        svc  #0x32
        svc  #0x13              @ PUTHEX
        movs r0, #0
        svc  #0x00
