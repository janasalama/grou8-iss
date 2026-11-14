# Building and running

    make                          # needs gcc (or: CC=clang make)
    ./iss program.dump            # run, program output on stdout
    ./iss --trace t.txt program.dump
    ./iss --disasm program.dump

## Building your own Thumb programs (offline, LLVM)
    cd thumb && sh build.sh p1_range     # -> p1_range.dump (readelf -x format) and p1_range.objdump
`link.ld` reproduces the course layout (.vectors at 0, .text at 0x100, RAM at 0x20000000).
The official dumps come from GNU Arm GCC via Compiler Explorer or tools/build_dump.py; both work with `./iss`.
Note: llvm-objdump prints hex immediates and `bhs`, GNU objdump prints decimal and `bcs`; our --disasm follows GNU objdump
because that is what the grader compares with.

## Tests
    python3 public-tests/run_tests.py --iss ./iss all
    python3 tests/mk.py
