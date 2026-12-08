# Bonus: beat GCC on popcount32 (Salma Gomaa)

Method: **shift into the carry, two bits per iteration.** `lsrs` moves the lowest bit into the C
flag, `adcs r0, r1` (r1 = 0) adds C to the count. The loop body handles two bits, so the loop
runs half as often, and an early exit handles x = 0 and x = 1 (their popcount is x itself).

Hand-written (popcount_hand.s):

    lsrs r2, r0, #1 ; beq done       @ x <= 1: popcount = x, already in r0
    movs r1, #0 ; movs r0, #0        @ MOVS leaves C (bit 0) alone
    loop: adcs r0, r1 ; lsrs r2, r2, #1 ; adcs r0, r1 ; lsrs r2, r2, #1 ; bne loop
    adcs r0, r1
    done: bx lr

GCC 13.2.1 `-mcpu=cortex-m0 -mthumb -O2 -ffreestanding -fno-builtin` (popcount.c): 5 instructions
per bit position (movs, ands, adds, lsrs, bne).

## Results (instructions from the first instruction of popcount32 through its bx lr)

| Input | Result | GCC -O2 | Hand |
|---|---|---|---|
| 0x00000000 | 0 | 5 | 3 |
| 0x00000001 | 1 | 11 | 3 |
| 0x000000FF | 8 | 46 | 26 |
| 0x80000000 | 1 | 166 | 86 |
| 0x12345678 | 13 | 151 | 76 |
| 0xF0F0F0F0 | 16 | 166 | 86 |
| 0xFFFFFFFF | 32 | 166 | 86 |
| **Total** | | **711** | **366** |

About 2.5 instructions per bit position against GCC's 5.

Code size (`.text` of an object containing only the function, `readelf -SW`): GCC **24 bytes**,
hand **22 bytes**.

## Reproduce

    sh build.sh

Builds both versions, links each with harness.s (calls popcount32 on the 7 inputs and prints
`input result`), runs them on our ISS with `--trace` and counts the trace lines inside popcount32
for each call. gcc.dump and hand.dump are the built dumps; both print the same results on refiss.
