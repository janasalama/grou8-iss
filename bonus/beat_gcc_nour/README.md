# Bonus: beat GCC on popcount32 (Nour Hashem)

Method: **Kernighan's trick.** `x & (x - 1)` clears the lowest 1 bit of x, so the loop runs
once per **1 bit**. GCC's loop runs once per **bit position** up to the highest 1 bit.

Hand-written (popcount_hand.s):

    movs r1, r0 ; beq done          @ x == 0: return 0
    movs r0, #0
    loop: adds r0, #1 ; subs r2, r1, #1 ; ands r1, r2 ; bne loop
    done: bx lr

GCC 13.2.1 `-mcpu=cortex-m0 -mthumb -O2 -ffreestanding -fno-builtin` (popcount.c): 5 instructions
per bit position (movs, ands, adds, lsrs, bne).

## Results (instructions from the first instruction of popcount32 through its bx lr)

k = number of 1 bits, L = position of the highest 1 bit + 1.
GCC: 5 for x = 0, else 6 + 5L. Hand: 3 for x = 0, else 4 + 4k. Since k ≤ L, the hand version is
always shorter.

| Input | Result | GCC -O2 | Hand |
|---|---|---|---|
| 0x00000000 | 0 | 5 | 3 |
| 0x00000001 | 1 | 11 | 8 |
| 0x000000FF | 8 | 46 | 36 |
| 0x80000000 | 1 | 166 | 8 |
| 0x12345678 | 13 | 151 | 56 |
| 0xF0F0F0F0 | 16 | 166 | 68 |
| 0xFFFFFFFF | 32 | 166 | 132 |
| **Total** | | **711** | **311** |

Code size (`.text` of an object containing only the function, `readelf -SW`): GCC **24 bytes**,
hand **16 bytes**.

## Reproduce

    sh build.sh

Builds both versions, links each with harness.s (calls popcount32 on the 7 inputs and prints
`input result`), runs them on our ISS with `--trace` and counts the trace lines inside popcount32
for each call. gcc.dump and hand.dump are the built dumps; both print the same results on refiss.
