.data
data: .word 0xffffffff, 0x00000001, 0x00000001, 0x00000002, 0xffffffff, 0x00000000, 0x00000000, 0x7fffffff, 0xfffffff0, 0x00000003, 0x00000000, 0x00000001, 0xfffffffe, 0x00000000, 0x0000000f, 0x00000012, 0xffffffff, 0x00000005, 0x00000007, 0x00000007, 0xffffffff, 0x00000000, 0xffffffff, 0x00000040, 0xffffffff, 0x00000001, 0x0000000a, 0x0000000a, 0x00000001, 0x00000000, 0xfffffff9, 0x00000009
.text
        .globl main
main:
        la a0, data
        li a1, 16
        jal  ra, sum64
        mv a2, a1
        li a7, 1
        ecall
        li a0, 32
        li a7, 11
        ecall
        mv a0, a2
        li a7, 1
        ecall
        li   a0, 0
        li   a7, 93
        ecall
sum64:
        li   t0, 0
        li   t1, 0
sum64_L1:      lw   t2, 0(a0)
        lw   t3, 4(a0)
        add  t0, t0, t2
        sltu t4, t0, t2
        add  t1, t1, t3
        add  t1, t1, t4
        addi a0, a0, 8
        addi a1, a1, -1
        bnez a1, sum64_L1
        mv   a0, t0
        mv   a1, t1
        ret
