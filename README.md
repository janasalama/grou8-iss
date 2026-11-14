# Cortex-M0 instruction set simulator (CSCE 2303)

A Thumb (ARMv6-M, 43 instructions) simulator in C. One command line, one trace format, one disassembler.

    make                     # builds ./iss  (gcc, no libraries beyond libc)
    ./iss [--disasm] [--trace FILE] [--max-instr N] [--seed N] [--cpu m0|m0plus] [--ext-rev16-revsh] PROGRAM

PROGRAM is a `readelf -x` section dump (or a raw `.bin` loaded at address 0).
Exit status: 0..252 program EXIT, 253 load error, 254 instruction limit, 255 fault.

## What is implemented
* Loader, memory map (ROM 1 MB at 0, RAM 256 KB at 0x20000000), reset from the vector table (lr resets to 0xFFFFFFFF).
* Every one of the 43 instructions, flags N Z C V, all branches, BL/BX/BLX, LDM/STM/PUSH/POP.
* All faults (UNDEFINED, UNALIGNED, BUS, INVSTATE) with the required priority and message.
* All SVC services 0x00-0x43 (console, READ/WRITE, counters, RAND, dumps, TRACE_ON/OFF).
* Instruction trace; `--disasm` listing in objdump style; cycle model (`--cpu m0|m0plus`).
* Bonus-ready: `--ext-rev16-revsh` enables REV16 and REVSH (off by default, because the course says they fault).

## Layout
    src/iss.h      shared declarations          src/exec.c     step(), ALU, shifts, flags, branches
    src/decode.c   one decoder for run+disasm   src/execmem.c  loads, stores, LDM/STM, PUSH/POP
    src/disasm.c   objdump-style text, listing  src/mem.c      memory map, faults, dump loader
    src/svc.c      SVC services                 src/trace.c    trace lines
    src/main.c     options, reset, run loop
    thumb/         the three CP1 Thumb programs (ports of RARS HW3 1.s, 2.s, 4a.s) + build.sh + link.ld
    tests/         18 corner-case tests (mk.py builds, runs and checks them; expected values worked out by hand)
    WALKTHROUGH.md read this before the interview

## Testing
    python3 public-tests/run_tests.py --iss ./iss all     # the course's public tests: 45/45 pass
    python3 tests/mk.py                                   # our own tests: 18/18 pass
Also run once under `-fsanitize=address,undefined` with no reports.

## Sources and influences
Written from the handout and the ARMv6-M manual (DDI 0419). We did not use rp2040js, Unicorn, QEMU or thumbulator.
AI assistance: TODO(team) state exactly how you used AI tools (the handout allows it for learning; you must be able to explain every line).
