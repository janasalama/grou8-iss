@ main(void) is not used. Debug-aids demo: fill with RAND, dump, sort with ONLY the sort traced, dump again.
        .syntax unified
        .cpu cortex-m0
        .thumb
        .section .vectors,"a"
        .word 0x20040000
        .word _start
        .text
        .thumb_func
        .global _start
_start:
        svc  #0x43              @ TRACE_OFF: nothing below is traced until we say so
        ldr  r6, =arr
        movs r7, #8
fill:   svc  #0x32              @ RAND -> r0
        lsls r0, r0, #24        @ keep the low byte only (0..255)
        lsrs r0, r0, #24
        stm  r6!, {r0}
        subs r7, #1
        bne  fill
        ldr  r0, =arr
        movs r1, #32
        svc  #0x41              @ DUMP_MEM before sorting
        svc  #0x42              @ TRACE_ON: only the sort is traced
        ldr  r0, =arr
        movs r1, #8
        bl   bsort
        svc  #0x43              @ TRACE_OFF
        ldr  r0, =arr
        movs r1, #32
        svc  #0x41              @ DUMP_MEM after sorting
        movs r0, #0
        svc  #0x00
        .thumb_func
bsort:  push {r4, r5}
        subs r1, #1
2:      movs r2, r0
        movs r3, r1
1:      ldr  r4, [r2, #0]
        ldr  r5, [r2, #4]
        cmp  r4, r5
        ble  3f
        str  r5, [r2, #0]
        str  r4, [r2, #4]
3:      adds r2, #4
        subs r3, #1
        bne  1b
        subs r1, #1
        bne  2b
        pop  {r4, r5}
        bx   lr
        .ltorg
        .bss
        .balign 4
arr:    .space 32
