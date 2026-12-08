#!/bin/sh
# Rebuild both versions and measure them. Needs arm-none-eabi-gcc (13.2.1 used here) and ../../iss.
# Run from this folder:  sh build.sh
set -e
A=${A:-arm-none-eabi}
L="-nostdlib -Wl,--section-start=.vectors=0 -Wl,-Ttext=0x100 -Wl,-Tdata=0x20000000"
$A-gcc -mcpu=cortex-m0 -mthumb -O2 -ffreestanding -fno-builtin -c popcount.c -o gcc.o
$A-as  -mcpu=cortex-m0 -mthumb popcount_hand.s -o hand.o
echo "code size (.text of the object, readelf -SW):"
for v in gcc hand; do printf "  %-5s %d bytes\n" $v $((0x$($A-readelf -SW $v.o | awk '{for(i=1;i<=NF;i++) if($i==".text") print $(i+4)}'))); done
for v in gcc hand; do
  $A-gcc -mcpu=cortex-m0 -mthumb $L -x assembler harness.s -x none $v.o -o $v.elf
  $A-readelf -x .vectors -x .text -x .rodata $v.elf > $v.dump
  ../../iss --trace $v.trace $v.dump > $v.out
  s=$($A-nm -S $v.elf | awk '$4=="popcount32"{print $1, $2}')
  set -- $s; lo=$1; hi=$(printf '%x' $((0x$1 + 0x$2)))
  echo "$v: instructions inside popcount32 per call (from the trace):"; python3 count.py $v.trace $lo $hi
done
cmp gcc.out hand.out && echo "both versions print the same results:" && cat hand.out
