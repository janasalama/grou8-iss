@ Hand-written Thumb popcount32 (Nour Hashem): Kernighan's method.
@ x & (x - 1) clears the lowest 1 bit, so the loop runs once per 1 bit,
@ not once per bit position like GCC's loop.
@ r0 = x on entry, r0 = number of 1 bits on return.
        .syntax unified
        .cpu cortex-m0
        .thumb
        .text
        .thumb_func
        .global popcount32
popcount32:
        movs    r1, r0          @ r1 = x, Z = (x == 0)
        beq     done            @ x == 0: r0 is already 0
        movs    r0, #0          @ count = 0
loop:
        adds    r0, #1          @ one more 1 bit
        subs    r2, r1, #1      @ r2 = x - 1
        ands    r1, r2          @ x = x & (x - 1): lowest 1 bit cleared, Z = (x == 0)
        bne     loop
done:
        bx      lr
        .size   popcount32, . - popcount32
