# Problem 2: count uppercase letters, lowercase letters and digits in a string

.data
prompt:   .asciz "Enter a string: "
buf:      .space 256
m_up:     .asciz "Uppercase letters: "
m_low:    .asciz "Lowercase letters: "
m_dig:    .asciz "Digits: "
nl:       .asciz "\n"

.text
.globl main
main:
    la   a0, prompt           # a0 = prompt address
    addi a7, zero, 4          # syscall 4: print string
    ecall                     # print prompt
    la   a0, buf              # a0 = buffer address
    addi a1, zero, 255        # a1 = max characters to read
    addi a7, zero, 8          # syscall 8: read string
    ecall                     # read the string into buf
    la   a0, buf              # a0 = string address
    jal  ra, count_types      # a0 = upper, a1 = lower, a2 = digits
    addi s0, a0, 0            # s0 = uppercase count
    addi s1, a1, 0            # s1 = lowercase count
    addi s2, a2, 0            # s2 = digit count
    la   a0, m_up             # a0 = label
    addi a1, s0, 0            # a1 = value
    jal  ra, print_count      # print uppercase count
    la   a0, m_low            # a0 = label
    addi a1, s1, 0            # a1 = value
    jal  ra, print_count      # print lowercase count
    la   a0, m_dig            # a0 = label
    addi a1, s2, 0            # a1 = value
    jal  ra, print_count      # print digit count
    addi a7, zero, 10         # syscall 10: exit
    ecall                     # exit program

# count_types: a0 = string address
# returns a0 = uppercase, a1 = lowercase, a2 = digits
count_types:
    addi t0, zero, 0          # uppercase = 0
    addi t1, zero, 0          # lowercase = 0
    addi t2, zero, 0          # digits = 0
ct_loop:
    lbu  t3, 0(a0)            # t3 = current character
    beq  t3, zero, ct_done    # end of string
    addi t4, zero, 10         # t4 = newline character
    beq  t3, t4, ct_done      # stop at newline
    addi t4, t3, -65          # t4 = c - 'A'
    sltiu t4, t4, 26          # t4 = 1 if 'A' <= c <= 'Z'
    beq  t4, zero, ct_notup   # not uppercase
    addi t0, t0, 1            # uppercase++
    jal  zero, ct_next        # go to next character
ct_notup:
    addi t4, t3, -97          # t4 = c - 'a'
    sltiu t4, t4, 26          # t4 = 1 if 'a' <= c <= 'z'
    beq  t4, zero, ct_notlow  # not lowercase
    addi t1, t1, 1            # lowercase++
    jal  zero, ct_next        # go to next character
ct_notlow:
    addi t4, t3, -48          # t4 = c - '0'
    sltiu t4, t4, 10          # t4 = 1 if '0' <= c <= '9'
    beq  t4, zero, ct_next    # not a digit
    addi t2, t2, 1            # digits++
ct_next:
    addi a0, a0, 1            # move to next character
    jal  zero, ct_loop        # repeat
ct_done:
    addi a0, t0, 0            # return uppercase in a0
    addi a1, t1, 0            # return lowercase in a1
    addi a2, t2, 0            # return digits in a2
    jalr zero, 0(ra)          # return

# print_count: a0 = label address, a1 = value; prints "label value\n"
print_count:
    addi t0, a1, 0            # t0 = value
    addi a7, zero, 4          # syscall 4: print string
    ecall                     # print label
    addi a0, t0, 0            # a0 = value
    addi a7, zero, 1          # syscall 1: print integer
    ecall                     # print value
    la   a0, nl               # a0 = newline
    addi a7, zero, 4          # syscall 4: print string
    ecall                     # print newline
    jalr zero, 0(ra)          # return
