# Problem 1: count and sum of the values in a range (first, last, step)
# Example: 3, 11, 2 -> values 3,5,7,9,11 -> count 5, sum 35

.data
p_first:  .asciz "Enter the first value of the range: "
p_last:   .asciz "Enter the last value of the range: "
p_step:   .asciz "Enter the step (must be positive): "
m_bad:    .asciz "Error: the step must be a positive number.\n"
m_count:  .asciz "Count = "
m_sum:    .asciz "Sum = "
nl:       .asciz "\n"

.text
.globl main
main:
    la   a0, p_first          # a0 = address of prompt
    jal  ra, read_int         # a0 = first value
    addi s0, a0, 0            # s0 = first
    la   a0, p_last           # a0 = address of prompt
    jal  ra, read_int         # a0 = last value
    addi s1, a0, 0            # s1 = last
    la   a0, p_step           # a0 = address of prompt
    jal  ra, read_int         # a0 = step
    addi s2, a0, 0            # s2 = step
    bge  zero, s2, bad_step   # if 0 >= step, step is invalid
    addi a0, s0, 0            # arg0 = first
    addi a1, s1, 0            # arg1 = last
    addi a2, s2, 0            # arg2 = step
    jal  ra, range_stats      # a0 = count, a1 = sum
    jal  ra, print_result     # print count and sum
    jal  zero, exit_prog      # finish
bad_step:
    la   a0, m_bad            # a0 = error message
    addi a7, zero, 4          # syscall 4: print string
    ecall                     # print error
exit_prog:
    addi a7, zero, 10         # syscall 10: exit
    ecall                     # exit program

# read_int: a0 = prompt address, returns a0 = integer entered
read_int:
    addi a7, zero, 4          # syscall 4: print string
    ecall                     # print the prompt
    addi a7, zero, 5          # syscall 5: read integer
    ecall                     # a0 = integer read
    jalr zero, 0(ra)          # return

# range_stats: a0 = first, a1 = last, a2 = step
# returns a0 = count of values, a1 = sum of values
range_stats:
    addi t0, zero, 0          # count = 0
    addi t1, zero, 0          # sum = 0
rs_loop:
    blt  a1, a0, rs_done      # if last < current, stop
    addi t0, t0, 1            # count++
    add  t1, t1, a0           # sum += current
    add  a0, a0, a2           # current += step
    jal  zero, rs_loop        # repeat
rs_done:
    addi a0, t0, 0            # return count in a0
    addi a1, t1, 0            # return sum in a1
    jalr zero, 0(ra)          # return

# print_result: a0 = count, a1 = sum; prints both
print_result:
    addi t0, a0, 0            # t0 = count
    addi t1, a1, 0            # t1 = sum
    la   a0, m_count          # a0 = "Count = "
    addi a7, zero, 4          # syscall 4: print string
    ecall                     # print label
    addi a0, t0, 0            # a0 = count
    addi a7, zero, 1          # syscall 1: print integer
    ecall                     # print count
    la   a0, nl               # a0 = newline
    addi a7, zero, 4          # syscall 4: print string
    ecall                     # print newline
    la   a0, m_sum            # a0 = "Sum = "
    ecall                     # print label (a7 is still 4)
    addi a0, t1, 0            # a0 = sum
    addi a7, zero, 1          # syscall 1: print integer
    ecall                     # print sum
    la   a0, nl               # a0 = newline
    addi a7, zero, 4          # syscall 4: print string
    ecall                     # print newline
    jalr zero, 0(ra)          # return
