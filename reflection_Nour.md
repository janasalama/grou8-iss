# Reflection: Nour Hashem (Member B: arithmetic, logic, shifts, flags, branches)

Questions answered: 1, 2, 3 and 7.

**Q1. What flags buy and cost.** `ADDS` then `ADCS` adds two 64-bit numbers in two instructions, because my `add_c` in `exec.c` produces the carry out of one add and `OP_ADCS` feeds it into the next. RV32I has no flags, so `sum64` needs `add`, `sltu`, then two more `add`s. In our measurements that is 7 instructions per element on Thumb against 9 on RV32I (119 against 149 for sixteen elements). The cost is that flags are extra state every flag-setting instruction writes and later ones read. My code shows how awkward it gets: `set_nz` changes only N and Z, `set_nzcv` changes all four, and `LSLS #0` (decoded as `MOVS`) must leave C untouched. An out-of-order core has to rename N, Z, C and V, and merge partial updates, to avoid false dependencies between instructions that never needed each other's flags.

**Q2. An extra move from the low registers and small immediates.** In `countTypes` (`thumb/p2_chars.s`), `c - 'A'` is one instruction in RARS (`addi t4, t3, -65`). The 3-operand form of `SUBS` only takes immediates 0-7, so I wrote `mov r5, r4` then `subs r5, #65`. I do this three times (for 65, 97 and 48), so every character costs up to three extra moves. I did not check GCC's output for this one; this example comes from my own hand-written code.

**Q3. Three places I missed x0.**
1. `beq t3, zero, ct_done` became `cmp r4, #0` then `beq 9f`: one instruction became two.
2. `addi t0, zero, 0` to clear a counter became `movs r3, #0`, which also writes N and Z as a side effect.
3. `addi a7, zero, 4` before every `ecall` (six times in `rars/2.s`) disappears: the service number is inside `svc #0x11`, so no register needs to be loaded.

**Q7. Array loop addressing.** The string loop in `countTypes` uses register + immediate: `ldrb r4, [r0, #0]` then `adds r0, r0, #1`. RARS does the same with `lbu t3, 0(a0)` and `addi a0, a0, 1`, so this loop costs the same on both. I never needed register + register. If I had indexed `buf[i]` with an index, a word array would need `lsls r2, r1, #2` first, because the M0 has no scaled index; RV32I needs `slli` and `add` before `lw`. The limits are the same on both ISAs, but the M0's immediate range is smaller: bytes 0-31, words 0-124, and no negative offsets.
