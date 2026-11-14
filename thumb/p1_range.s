@ main(void) is not used: this image enters at _start.
@ CP1 program 1 (port of RARS HW3 Problem 1): count and sum of first, first+step, ... <= last.
@ Same prompts and output as 1.s. Member A.
        .syntax unified
        .cpu    cortex-m0
        .thumb
        .section .vectors, "a"
        .word   0x20040000        @ initial sp: top of RAM
        .word   _start            @ reset vector

        .text
        .thumb_func
        .global _start
_start:
        ldr     r0, =p_first      @ prompt text
        bl      readInt           @ r0 = number typed
        mov     r4, r0            @ r4 = first   (r4-r7 are "saved" registers, like s0-s3)
        ldr     r0, =p_last
        bl      readInt
        mov     r5, r0            @ r5 = last
        ldr     r0, =p_step
        bl      readInt
        mov     r6, r0            @ r6 = step
        cmp     r6, #0            @ step <= 0 would loop forever
        ble     bad
        mov     r0, r4            @ args: r0 = first, r1 = last, r2 = step
        mov     r1, r5
        mov     r2, r6
        bl      rangeStats        @ returns r0 = count, r1 = sum
        bl      printResult
        b       done
bad:    ldr     r0, =m_bad
        svc     #0x11             @ PUTS
done:   movs    r0, #0
        svc     #0x00             @ EXIT 0

@ readInt: r0 = prompt address -> r0 = integer read
        .thumb_func
readInt:
        push    {lr}              @ svc keeps lr, but bl-free leaf could skip; kept for clarity
        svc     #0x11             @ PUTS the prompt
        svc     #0x15             @ GETINT -> r0
        pop     {pc}

@ rangeStats: r0 = first, r1 = last, r2 = step -> r0 = count, r1 = sum
@ The RARS loop used "blt last, cur" (signed): we use "cmp r1, r0 ; blt".
        .thumb_func
rangeStats:
        movs    r3, #0            @ count
        push    {r4}
        movs    r4, #0            @ sum
1:      cmp     r1, r0            @ last - cur
        blt     2f                @ signed: last < cur -> finished
        adds    r3, r3, #1        @ count++
        adds    r4, r4, r0        @ sum += cur
        adds    r0, r0, r2        @ cur += step
        b       1b
2:      mov     r0, r3
        mov     r1, r4
        pop     {r4}
        bx      lr

@ printResult: r0 = count, r1 = sum
        .thumb_func
printResult:
        push    {r4, r5, lr}
        mov     r4, r0
        mov     r5, r1
        ldr     r0, =m_count
        svc     #0x11
        mov     r0, r4
        svc     #0x12             @ PUTINT
        ldr     r0, =nl
        svc     #0x11
        ldr     r0, =m_sum
        svc     #0x11
        mov     r0, r5
        svc     #0x12
        ldr     r0, =nl
        svc     #0x11
        pop     {r4, r5, pc}

        .ltorg
        .section .rodata
p_first: .asciz "Enter the first value of the range: "
p_last:  .asciz "Enter the last value of the range: "
p_step:  .asciz "Enter the step (must be positive): "
m_bad:   .asciz "Error: the step must be a positive number.\n"
m_count: .asciz "Count = "
m_sum:   .asciz "Sum = "
nl:      .asciz "\n"
