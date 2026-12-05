.data
.text
        .globl main
main:
        li a0, 15
        jal  ra, fib
        li a7, 1
        ecall
        li   a0, 0
        li   a7, 93
        ecall
fib:
        addi sp, sp, -12
        sw   ra, 8(sp)
        sw   s0, 4(sp)
        sw   s1, 0(sp)
        li   t0, 2
        blt  a0, t0, fib_L1
        mv   s0, a0
        addi a0, a0, -1
        jal  ra, fib
        mv   s1, a0
        addi a0, s0, -2
        jal  ra, fib
        add  a0, a0, s1
fib_L1:      lw   ra, 8(sp)
        lw   s0, 4(sp)
        lw   s1, 0(sp)
        addi sp, sp, 12
        ret
