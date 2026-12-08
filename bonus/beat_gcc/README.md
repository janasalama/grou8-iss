# Bonus: beat GCC on popcount32

Function (given): `popcount32(x)`, the loop that adds `x & 1` and shifts right until `x == 0`.

## The two versions

GCC 13.2.1, `-mcpu=cortex-m0 -mthumb -O2 -ffreestanding -fno-builtin` (popcount.c):

    movs r3, r0 ; movs r0, #0 ; cmp r3, #0 ; beq done
    movs r1, #1
    loop: movs r2, r1 ; ands r2, r3 ; adds r0, r0, r2 ; lsrs r3, r3, #1 ; bne loop
    done: bx lr

Hand-written (popcount_hand.s):

    movs r2, r0 ; beq done
    movs r1, #0 ; adds r0, r1, r1        @ count = 0 and C = 0
    loop: adcs r0, r1 ; lsrs r2, r2, #1 ; bne loop
    adcs r0, r1
    done: bx lr

The trick: `lsrs` moves the lowest bit into the carry flag and sets Z when no bits are left,
and `adcs r0, r1` (r1 = 0) adds that carry to the count. GCC needs 5 instructions per bit
(copy the mask, AND, ADD, shift, branch); the hand version needs 3 (ADCS, LSRS, BNE).
`adcs` is placed before `lsrs` so the branch still sees the Z flag from `lsrs`.

## Results (instructions counted from the first instruction of popcount32 through its bx lr)

L = number of bits up to and including the highest 1 bit of x.
GCC: 5 for x = 0, else 6 + 5L. Hand: 3 for x = 0, else 6 + 3L.

| Input | Result | GCC -O2 | Hand | Saved |
|---|---|---|---|---|
| 0x00000000 | 0 | 5 | 3 | 2 |
| 0x00000001 | 1 | 11 | 9 | 2 |
| 0x000000FF | 8 | 46 | 30 | 16 |
| 0x80000000 | 1 | 166 | 102 | 64 |
| 0x12345678 | 13 | 151 | 93 | 58 |
| 0xF0F0F0F0 | 16 | 166 | 102 | 64 |
| 0xFFFFFFFF | 32 | 166 | 102 | 64 |
| **Total** | | **711** | **441** | **270 (38 % fewer)** |

Fewer instructions on every input, including 0.

Code size (`.text` of an object containing only the function, `readelf -SW`):
GCC **24 bytes** (22 of code plus 2 bytes of alignment padding), hand **18 bytes**. Smaller.

## Reproduce

    sh build.sh

It compiles both versions, links each with harness.s (which calls popcount32 on the 7 inputs and
prints `input result`), runs them on our ISS with `--trace`, and counts the trace lines whose pc
lies inside popcount32 for each call (count.py). gcc.dump and hand.dump are the built dumps,
so they can also be pasted into refiss (both print the same 7 results).
