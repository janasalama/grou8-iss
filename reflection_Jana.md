# Reflection: Jana Salama (Member C: loader, memory, faults, SVC, trace, exceptions)

Questions answered: 1, 3, 4 and 5.

**Q1. What a flags register buys and costs.** It buys cheap multi-word arithmetic and one shared way to test any comparison. It costs hidden state that has to be saved and restored whenever control changes under the program. I met this when writing the SysTick bonus in `src/exc.c`: on exception entry I build the xPSR word (`N << 31 | Z << 30 | C << 29 | V << 28 | ...`) and stack it with `r0`-`r3`, `r12`, `lr` and the return address, and on exception return I unpack it again. RV32I has no flags to stack, so there is one fewer thing in the frame. On a pipelined core the flags are also another register that every ALU instruction may write, so the branch unit has to wait for or forward them.

**Q3. Three places I missed x0** (from `thumb/p3_fib.s` against `rars/4a.s`).
1. `blt a0, zero, bad_n` became `cmp r0, #0` then `blt bad`: one instruction became two.
2. `jalr zero, 0(ra)` (a return that throws the link away) became `bx lr`.
3. `addi t0, zero, 2` then `bgeu a0, t0, fib_rec` needed a temporary register just to hold 2. Thumb folds the constant into `cmp r0, #2` and `bhs 1f`, so no temporary is used.

**Q4. Literal pool against `lui` + `addi`.** `p3_fib.s` loads four addresses with `ldr r0, =label`. Each is a 2-byte instruction plus a 4-byte pool word, with one data read at run time. To load 0x12345678, the pool needs 6 bytes, 1 instruction and 1 memory read. `lui` + `addi` needs 8 bytes, 2 instructions and no memory read. In the course cycle model both cost 2 cycles (1 + 1 data access for the load, 1 + 1 for the pair). The pool saves 2 bytes per constant but spends a data-bus access and forces `.ltorg` to keep the word within reach.

**Q5. PUSH/POP against `sw`/`lw`.** In `p3_fib.s` the recursive case is `push {r4, r5, lr}` and `pop {r4, r5, pc}`, one 2-byte instruction each. `rars/4a.s` needs `addi sp, sp, -12` and three `sw` (16 bytes), then three `lw`, `addi` and `ret`. Our report's fib(15) measurement shows 14,794 Thumb instructions against 28,605 for RV32I. Cycles tell a different story: in our model a `push` of three registers costs 1 + 3 = 4 cycles, exactly what `addi` plus three `sw` would cost, so Thumb needed 38,468 cycles (CPI 2.60). On a simple five-stage pipeline with one memory port the transfers still go one word per cycle, so PUSH/POP is clearly smaller but not faster: the saving is code size and instruction fetch.
