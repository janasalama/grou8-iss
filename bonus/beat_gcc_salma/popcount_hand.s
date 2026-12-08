@ Hand-written Thumb popcount32 (Salma Gomaa): two bits per loop iteration.
@ LSRS shifts a bit into the carry flag, ADCS adds the carry to the count.
@ The loop is unrolled twice, so it runs half as many times as a one-bit loop.
@ r0 = x on entry, r0 = number of 1 bits on return.
        .syntax unified
        .cpu cortex-m0
        .thumb
        .text
        .thumb_func
        .global popcount32
popcount32:
        lsrs    r2, r0, #1      @ r2 = x >> 1, C = bit 0, Z = (x <= 1)
        beq     done            @ x is 0 or 1: its popcount is x itself, already in r0
        movs    r1, #0          @ r1 = 0 for ADCS (MOVS leaves C alone)
        movs    r0, #0          @ count = 0 (C still holds bit 0)
loop:
        adcs    r0, r1          @ add the pending bit
        lsrs    r2, r2, #1      @ next bit into C
        adcs    r0, r1          @ add it
        lsrs    r2, r2, #1      @ next bit into C, Z = (no bits left)
        bne     loop
        adcs    r0, r1          @ add the last pending bit
done:
        bx      lr
        .size   popcount32, . - popcount32
