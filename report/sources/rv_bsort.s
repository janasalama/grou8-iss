.data
data: .word 17, -4, 92, 33, 0, 58, -71, 8, 25, 64, 3, 99, -20, 41, 12, 77, 5, -9, 50, 28
.text
        .globl main
main:
        la a0, data
        li a1, 20
        jal  ra, bsort
        la t5, data
        li t6, 20
p:      lw a0, 0(t5)
        li a7, 1
        ecall
        li a0, 32
        li a7, 11
        ecall
        addi t5, t5, 4
        addi t6, t6, -1
        bnez t6, p
        li   a0, 0
        li   a7, 93
        ecall
bsort:
        addi a1, a1, -1
bsort_L2:      mv   t0, a0
        mv   t1, a1
bsort_L1:      lw   t2, 0(t0)
        lw   t3, 4(t0)
        ble  t2, t3, bsort_L3
        sw   t3, 0(t0)
        sw   t2, 4(t0)
bsort_L3:      addi t0, t0, 4
        addi t1, t1, -1
        bnez t1, bsort_L1
        addi a1, a1, -1
        bnez a1, bsort_L2
        ret
