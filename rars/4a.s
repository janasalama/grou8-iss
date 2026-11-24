# Problem 5(a) (file 4a.s): recursive Fibonacci
# int fib(unsigned int n) { if (n < 2) return n; else return fib(n-1) + fib(n-2); }

.data
prompt:   .asciz "Enter n (non-negative): "
m_bad:    .asciz "Error: n must be non-negative.\n"
m_res:    .asciz "fib(n) = "
nl:       .asciz "\n"

.text
.globl main
main:
    la   a0, prompt           # a0 = prompt address
    addi a7, zero, 4          # syscall 4: print string
    ecall                     # print prompt
    addi a7, zero, 5          # syscall 5: read integer
    ecall                     # a0 = n
    blt  a0, zero, bad_n      # reject negative input
    jal  ra, fib              # a0 = fib(n)
    addi s0, a0, 0            # s0 = result
    la   a0, m_res            # a0 = label
    addi a7, zero, 4          # syscall 4: print string
    ecall                     # print label
    addi a0, s0, 0            # a0 = result
    addi a7, zero, 1          # syscall 1: print integer
    ecall                     # print result
    la   a0, nl               # a0 = newline
    addi a7, zero, 4          # syscall 4: print string
    ecall                     # print newline
    jal  zero, exit_prog      # finish
bad_n:
    la   a0, m_bad            # a0 = error message
    addi a7, zero, 4          # syscall 4: print string
    ecall                     # print error
exit_prog:
    addi a7, zero, 10         # syscall 10: exit
    ecall                     # exit program

# fib: a0 = n (unsigned), returns a0 = fib(n)
fib:
    addi t0, zero, 2          # t0 = 2
    bgeu a0, t0, fib_rec      # if n >= 2, recurse
    jalr zero, 0(ra)          # n < 2: return n (already in a0)
fib_rec:
    addi sp, sp, -12          # make room on the stack
    sw   ra, 8(sp)            # save return address
    sw   s0, 4(sp)            # save s0
    sw   s1, 0(sp)            # save s1
    addi s0, a0, 0            # s0 = n
    addi a0, s0, -1           # a0 = n - 1
    jal  ra, fib              # a0 = fib(n-1)
    addi s1, a0, 0            # s1 = fib(n-1)
    addi a0, s0, -2           # a0 = n - 2
    jal  ra, fib              # a0 = fib(n-2)
    add  a0, a0, s1           # a0 = fib(n-2) + fib(n-1)
    lw   s1, 0(sp)            # restore s1
    lw   s0, 4(sp)            # restore s0
    lw   ra, 8(sp)            # restore return address
    addi sp, sp, 12           # free the stack space
    jalr zero, 0(ra)          # return
