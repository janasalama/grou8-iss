# Building and running

    make                          # needs gcc (or: CC=clang make)
    ./iss program.dump            # run, program output on stdout
    ./iss --trace t.txt program.dump
    ./iss --disasm program.dump
    Options: --max-instr N, --seed N, --cpu m0|m0plus, --ext-rev16-revsh, --ext-exc

## Tests
    make test                                          # our own tests (tests/t01 ... t35), all must pass
    python3 public-tests/run_tests.py --iss ./iss all  # the course public tests (45)

Each folder in tests/ has prog.s (source), prog.dump (what the ISS loads), expected.out and expected.exit,
and optionally input.txt, args.txt, expected.fault, expected.stderr, expected.trace. See tests/run_own.sh.

## Building your own Thumb programs (offline, LLVM)
    sh report/sources/build.sh prog.s      # -> prog.dump (readelf -x format), using report/sources/m0.ld
`m0.ld` reproduces the course layout (.vectors at 0, .text at 0x100, RAM at 0x20000000).
The official dumps come from GNU Arm GCC (Compiler Explorer); both work with `./iss`.
Note: llvm-objdump prints hex immediates and `bhs`, GNU objdump prints decimal and `bcs`; our --disasm follows GNU objdump.

## Comparison study
Sources, scripts and the report are in report/ (see report/sources/).
