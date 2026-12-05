.data
data: .asciz "The quick brown fox jumps over the lazy dog"
.text
        .globl main
main:
        la a0, data
        jal  ra, strlen
        li a7, 1
        ecall
        li   a0, 0
        li   a7, 93
        ecall
strlen:
        mv   t0, a0
strlen_L1:      lbu  t1, 0(t0)
        addi t0, t0, 1
        bnez t1, strlen_L1
        sub  a0, t0, a0
        addi a0, a0, -1
        ret
