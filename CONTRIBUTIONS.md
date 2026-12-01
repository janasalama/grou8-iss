# Contributions

Each member worked on their own branch (a-decoder, b-exec, c-system), with incremental commits, and the branches were merged into main.
The commit history (`git log --author`) shows who wrote what.

| Member | Owns | Files | CP1 Thumb program | Tests written |
|--------|------|-------|-------------------|---------------|
| A: Salma Gomaa | decoder, disassembler, loads/stores/LDM/STM/PUSH/POP | src/decode.c, src/disasm.c, src/execmem.c | thumb/p1_range.s | t07 to t12, t24, t25 |
| B: Nour Hashem | arithmetic, logic, shifts, flags, branches, BL/BX/BLX | src/exec.c | thumb/p2_chars.s | t01 to t06, t22, t23 |
| C: Jana Salama | loader, memory map, reset, faults, SVC, trace, command line | src/mem.c, src/svc.c, src/trace.c, src/main.c | thumb/p3_fib.s | t13 to t18, t19 to t21 |

## CP3 contributions

- A: Salma Gomaa: tests/run_own.sh (runs every test in tests/) and `make test`; tests t24_adr and t25_stm_ldm_roundtrip.
- B: Nour Hashem: SVC 0x30 INSTRET and SVC 0x40 DUMP_REGS in src/svc.c; tests t22_instret and t23_dump_regs.
- C: Jana Salama: SVC 0x22 READ and SVC 0x23 WRITE in src/svc.c; tests t19_write_fds, t20_read_stdin and t21_fault_bus_write_ptr.

Scope: we are submitting checkpoints CP1 (decoder and disassembler), CP2 (execution, memory, SVC, trace) and CP3 (the remaining Core SVC services, all faults). Tags: cp1, cp2, cp3.

## Final checkpoint contributions

- C: Jana Salama: integrated and tested the new SVC services (CYCLES 0x31, RAND 0x32, DUMP_MEM 0x41, TRACE_ON 0x42, TRACE_OFF 0x43), the bonus SysTick exceptions (src/exc.c), the REV16/REVSH switch, tests t26 to t30, the team comparison report, and her reflection. AI note: the code for these extensions and the first draft of the comparison report were produced with substantial help from an AI assistant (Claude); Jana merged them into the repo, ran all tests, and reviewed them.
- A: Salma Gomaa: (Salma to fill in her own line)
- B: Nour Hashem: (Nour to fill in her own line)
