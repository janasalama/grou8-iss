# Cortex-M0 Simulator (CSCE 2303, Group 8)

This is our instruction set simulator for the ARM Cortex-M0 (Thumb instructions), written in C.
It reads a small program, runs it one instruction at a time, and can also print a disassembly listing.
We are submitting checkpoints 1, 2 and 3 (tags `cp1`, `cp2` and `cp3`).

## How to build and run

You only need `gcc` and `make`.

    make
    ./iss program.dump

The program file is a `readelf -x` dump of the sections of a compiled Thumb program.

Options:

    ./iss --disasm program.dump          # print the disassembly listing and stop
    ./iss --trace trace.txt program.dump # also write one line per executed instruction
    ./iss --max-instr 1000 program.dump  # stop after 1000 instructions (safety for endless loops)

When the program ends, the simulator exits with:

* 0 to 252: the number the program passed to the EXIT service
* 253: the program file could not be loaded (or bad options)
* 254: the instruction limit was reached
* 255: a fault happened (the message says which one and where)

## What it does

* **Loading and memory.** ROM is 1 MB at address 0 and RAM is 256 KB at 0x20000000. Anything outside that is a bus fault.
* **Reset.** Like the real chip: the first word of the vector table is the starting stack pointer and the second is the first instruction address.
* **Decoding and disassembly.** One decoder is shared by the simulator and the `--disasm` listing, so they always agree.
* **Execution.** The Thumb instructions, with the N, Z, C and V flags, branches, BL/BX/BLX, loads and stores, and PUSH/POP.
* **Faults.** Undefined instruction, unaligned access, bus error and invalid state. An unaligned access is reported before a bus error.
* **SVC services** (the way a program talks to the outside world): EXIT, PUTCHAR, PUTS, PUTINT, PUTHEX, GETCHAR and GETINT, plus READ and WRITE (copy bytes from stdin into memory, and from memory to the screen), INSTRET (how many instructions have run) and DUMP_REGS (print all registers and the flags to stderr).
* **Trace.** Each line shows the address, the instruction, the registers that changed, any memory writes, the flags, and the disassembly.

## Where things are

    src/iss.h       shared declarations
    src/decode.c    decodes one instruction
    src/disasm.c    the disassembly text and the --disasm listing
    src/exec.c      runs one instruction: arithmetic, shifts, flags, branches
    src/execmem.c   loads, stores, LDM/STM, PUSH/POP
    src/mem.c       memory map, faults, dump loader
    src/svc.c       the SVC services
    src/trace.c     the trace lines
    src/main.c      command line, reset and the main loop
    thumb/          the three CP1 programs (range, characters, Fibonacci) with their dumps
    tests/          our 25 tests, one folder each, and run_own.sh which runs them all

Each test folder has `prog.s` (the program), `prog.dump` (what the simulator loads), `expected.out`, `expected.exit`, and `expected.fault` for the fault tests.

## Testing

The course tests:

    python3 public-tests/run_tests.py --iss ./iss cp1
    python3 public-tests/run_tests.py --iss ./iss cp2
    python3 public-tests/run_tests.py --iss ./iss cp3

All of our own tests at once:

    make test

Our own tests, one by one:

    ./iss tests/t13_fault_unaligned_ldr/prog.dump

and compare the output and the exit code with that folder's `expected.out` and `expected.exit`.

## Who did what

See `CONTRIBUTIONS.md`.

## Sources and AI assistance

We wrote this from the course handout and the ARMv6-M Architecture Reference Manual.


We used an AI assistant (Claude) as a learning aid. It helped us understand instructions we weren't familiar with and identify bugs.

Then each of us wrote our own part of the source files, one commit at a time.


## Final checkpoint

### Build and run
    make                      # builds ./iss
    ./iss prog.dump           # run a program
    make test                 # our own tests: 30 passed, 0 failed

Options added for the final: `--cpu m0|m0plus` (branch timing), `--seed N` (RAND seed).
Bonus switches (off by default): `--ext-exc` (SysTick exceptions), `--ext-rev16-revsh`.

### New SVC services (required)
| n    | name      | what it does |
|------|-----------|--------------|
| 0x31 | CYCLES    | r0/r1 = cycle count (low/high), counting this SVC |
| 0x32 | RAND      | r0 = next xorshift32 number |
| 0x41 | DUMP_MEM  | dump r1 bytes from address r0 to stderr, 16 per row |
| 0x42 | TRACE_ON  | resume trace output |
| 0x43 | TRACE_OFF | pause trace output |

### Bonuses (marked as bonus)
- BONUS exceptions: SysTick interrupt in `src/exc.c`, switch `--ext-exc`, test t30_systick_irq (our own conventions).
- BONUS big program: tests/t29_big_program (351 lines of C).
- BONUS REV16/REVSH: switch `--ext-rev16-revsh`, test t28_rev16_revsh.
- Not done: bug hunting, beat the compiler, find our mistakes.

### Report and reflections
- Comparison study: `report/Comparison_Study_Group8.pdf`
- Reflections: `reflection_Jana.md`, `reflection_Salma.md`, `reflection_Nour.md`

## Final checkpoint

### Build and run
    make                      # builds ./iss
    ./iss prog.dump           # run a program
    make test                 # our own tests: 30 passed, 0 failed

Options added for the final: `--cpu m0|m0plus` (branch timing), `--seed N` (RAND seed).
Bonus switches (off by default): `--ext-exc` (SysTick exceptions), `--ext-rev16-revsh`.

### New SVC services (required)
| n    | name      | what it does |
|------|-----------|--------------|
| 0x31 | CYCLES    | r0/r1 = cycle count (low/high), counting this SVC |
| 0x32 | RAND      | r0 = next xorshift32 number |
| 0x41 | DUMP_MEM  | dump r1 bytes from address r0 to stderr, 16 per row |
| 0x42 | TRACE_ON  | resume trace output |
| 0x43 | TRACE_OFF | pause trace output |

### Bonuses (marked as bonus)
- BONUS exceptions: SysTick interrupt in `src/exc.c`, switch `--ext-exc`, test t30_systick_irq (our own conventions).
- BONUS big program: tests/t29_big_program (351 lines of C).
- BONUS REV16/REVSH: switch `--ext-rev16-revsh`, test t28_rev16_revsh.
- Not done: bug hunting, beat the compiler, find our mistakes.

### Report and reflections
- Comparison study: `report/Comparison_Study_Group8.pdf`
- Reflections: `reflection_Jana.md`, `reflection_Salma.md`, `reflection_Nour.md`
