@ Hand-written Thumb popcount32 (Cortex-M0), same interface as the C version:
@ r0 = x on entry, r0 = number of 1 bits on return.
@ Idea: LSRS shifts the lowest bit into the carry flag and sets Z when no 1 bits
@ are left; ADCS adds that carry to the count. The ADCS is placed before LSRS in
@ the loop so that LSRS's Z flag still decides the branch.
        .syntax unified
        .cpu cortex-m0
        .thumb
        .text
        .thumb_func
        .global popcount32
popcount32:
        movs    r2, r0          @ r2 = x, Z = (x == 0)
        beq     done            @ x == 0: r0 is already 0
        movs    r1, #0          @ r1 = 0, the constant added by ADCS
        adds    r0, r1, r1      @ count = 0 and C = 0
loop:
        adcs    r0, r1          @ count += C (the bit shifted out last time)
        lsrs    r2, r2, #1      @ C = lowest bit of x, Z = (no bits left)
        bne     loop
        adcs    r0, r1          @ add the last bit
done:
        bx      lr
        .size   popcount32, . - popcount32
