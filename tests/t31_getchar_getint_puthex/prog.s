@ GETCHAR, GETINT (twice, with lookahead) and PUTHEX. Input 'Z 255 -5': prints Z0x000000FF0xFFFFFFFB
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
        svc  #0x14              @ r0 = 'Z'
        svc  #0x10              @ PUTCHAR
        svc  #0x15              @ r0 = 255
        svc  #0x13              @ PUTHEX
        svc  #0x15              @ r0 = -5
        svc  #0x13              @ PUTHEX
        movs r0, #0
        svc  #0x00
