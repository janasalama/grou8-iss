#!/bin/sh
# GNU (handout compiler) build: arm-none-eabi-gcc 13.2.1, riscv-none-elf-gcc 13.2.0
A=/tmp/gcc13/arm/bin/arm-none-eabi; R=/tmp/gcc13/rv/bin/riscv-none-elf
T="-mcpu=cortex-m0 -mthumb"
LINK="-nostdlib -Wl,--section-start=.vectors=0 -Wl,-Ttext=0x100 -Wl,-Tdata=0x20000000"
dumpit(){ $A-readelf -x .vectors -x .text -x .rodata -x .data $1 > $2 2>/dev/null; }
# $1=src.s [obj.o]  -> $1 base .dump
asm_build(){ b=${1%.s}; $A-gcc $T $LINK -x assembler $1 -x none $2 -o gnu/$b.elf && dumpit gnu/$b.elf gnu/$b.dump; }
