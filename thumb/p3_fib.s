@ main(void) is not used: this image enters at _start.
@ CP1 program 3 (port of RARS HW3 Problem 5a): recursive Fibonacci. Member C.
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
        ldr     r0, =prompt
        svc     #0x11             @ PUTS
        svc     #0x15             @ GETINT -> r0 = n
        cmp     r0, #0
        blt     bad               @ negative n is not allowed
        bl      fib
        mov     r4, r0            @ keep the answer
        ldr     r0, =m_res
        svc     #0x11
        mov     r0, r4
        svc     #0x12
        ldr     r0, =nl
        svc     #0x11
        b       done
bad:    ldr     r0, =m_bad
        svc     #0x11
done:   movs    r0, #0
        svc     #0x00

@ fib(r0 = n, unsigned) -> r0.  Frame: [sp]=r4, [sp+4]=r5, [sp+8]=lr
        .thumb_func
fib:
        cmp     r0, #2
        bhs     1f                @ n >= 2 (unsigned): recurse
        bx      lr                @ fib(0)=0, fib(1)=1 = n
1:      push    {r4, r5, lr}
        mov     r4, r0            @ r4 = n
        subs    r0, r0, #1
        bl      fib               @ fib(n-1)
        mov     r5, r0
        subs    r0, r4, #2
        bl      fib               @ fib(n-2)
        adds    r0, r0, r5
        pop     {r4, r5, pc}

        .ltorg
        .section .rodata
prompt: .asciz "Enter n (non-negative): "
m_bad:  .asciz "Error: n must be non-negative.\n"
m_res:  .asciz "fib(n) = "
nl:     .asciz "\n"

