# Contributions

Each member worked on their own branch (a-decoder, b-exec, c-system), with incremental commits, and the branches were merged into main.
The commit history (`git log --author`) shows who wrote what.

| Member | Owns | Files | CP1 Thumb program | Tests written |
|--------|------|-------|-------------------|---------------|
| A: Salma Gomaa | decoder, disassembler, loads/stores/LDM/STM/PUSH/POP | src/decode.c, src/disasm.c, src/execmem.c | thumb/p1_range.s | t07 to t12 |
| B: Nour Hashem | arithmetic, logic, shifts, flags, branches, BL/BX/BLX | src/exec.c | thumb/p2_chars.s | t01 to t06 |
| C: Jana Salama | loader, memory map, reset, faults, SVC, trace, command line | src/mem.c, src/svc.c, src/trace.c, src/main.c | thumb/p3_fib.s | t13 to t18 |

CP3 contribution (B: Nour Hashem): SVC 0x30 INSTRET and SVC 0x40 DUMP_REGS in src/svc.c; tests t22_instret and t23_dump_regs.
Scope: we are submitting checkpoints CP1 (decoder and disassembler) and CP2 (execution, memory, SVC, trace). Tags: cp1, cp2.
