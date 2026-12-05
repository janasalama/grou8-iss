#!/bin/sh
# usage: build.sh prog.s [extra.o...]  -> prog.dump   (clang+lld stand-in for arm-none-eabi-gcc)
set -e
s=$1; b=${s%.*}; shift
clang --target=thumbv6m-none-eabi -mcpu=cortex-m0 -x assembler -c $s -o $b.o
ld.lld -nostdlib -T "$(dirname "$0")/m0.ld" $b.o "$@" -o $b.elf
llvm-readelf -x .vectors -x .text -x .rodata -x .data $b.elf > $b.dump 2>/dev/null || true
