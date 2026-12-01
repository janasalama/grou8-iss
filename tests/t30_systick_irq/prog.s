@ main(void) is not used. BONUS (exceptions): SysTick interrupt-driven program, run with --ext-exc.
@ The handler counts ticks and deliberately wrecks r0-r3 and r12. The main program must still see
@ its own r2, r3, r12 and sp after every interrupt (the hardware stacks and unstacks them).
        .syntax unified
        .cpu cortex-m0
        .thumb
        .section .vectors,"a"
        .word 0x20040000          @ 0: initial sp
        .word _start              @ 1: reset
        .word 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0   @ 2..14: not used
        .word tick_handler        @ 15: SysTick
        .text
        .thumb_func
        .global _start
_start:
        ldr   r2, =0x12345678     @ main's own values, kept in registers
        ldr   r3, =0xCAFEBABE
        ldr   r0, =0x0BADF00D
        mov   r12, r0
        movs  r4, #5              @ phase 1: wait for 5 ticks (sp 8-byte aligned)
        bl    run_ticks
        ldr   r0, =msg_ticks
        svc   #0x11
        ldr   r0, =ticks
        ldr   r0, [r0]
        svc   #0x12
        movs  r0, #10
        svc   #0x10
        bl    show
        ldr   r0, =0x2003FFFC     @ phase 2: sp with bit 2 set, so the frame must be re-aligned
        mov   sp, r0
        movs  r4, #10             @ wait until 10 ticks in total
        bl    run_ticks
        ldr   r0, =msg_ticks
        svc   #0x11
        ldr   r0, =ticks
        ldr   r0, [r0]
        svc   #0x12
        movs  r0, #10
        svc   #0x10
        bl    show
        movs  r0, #0
        svc   #0x00

@ run_ticks: start SysTick (reload 99 = a tick every 100 cycles), spin until ticks >= r4, stop it.
        .thumb_func
run_ticks:
        push  {r5, lr}
        ldr   r5, =0xE000E010     @ SYST_CSR (RVR is +4, CVR is +8)
        movs  r0, #99
        str   r0, [r5, #4]        @ RVR = 99
        movs  r0, #0
        str   r0, [r5, #8]        @ CVR = 0 (clears the counter)
        movs  r0, #7
        str   r0, [r5, #0]        @ CSR = ENABLE | TICKINT | CLKSOURCE
1:      ldr   r0, =ticks
        ldr   r1, [r0]
        cmp   r1, r4
        blt   1b
        movs  r0, #0
        str   r0, [r5, #0]        @ stop SysTick
        pop   {r5, pc}

@ show: print main's r2, r3, r12 and sp: they must be unchanged
        .thumb_func
show:
        push  {r4, lr}
        mov   r4, r12
        movs  r0, r2
        svc   #0x13
        movs  r0, #10
        svc   #0x10
        movs  r0, r3
        svc   #0x13
        movs  r0, #10
        svc   #0x10
        movs  r0, r4
        svc   #0x13
        movs  r0, #10
        svc   #0x10
        mov   r0, sp
        adds  r0, #8              @ sp before the push {r4, lr} above, i.e. the caller's sp
        svc   #0x13
        movs  r0, #10
        svc   #0x10
        pop   {r4, pc}

@ SysTick handler: ticks = ticks + 1, then wreck the caller-saved registers on purpose
        .thumb_func
tick_handler:
        ldr   r0, =ticks
        ldr   r1, [r0]
        adds  r1, #1
        str   r1, [r0]
        ldr   r2, =0xDEADBEEF
        ldr   r3, =0xBADC0DE5
        mov   r12, r2
        movs  r1, #0
        subs  r1, #1              @ also change the flags (N = 1)
        bx    lr                  @ lr = 0xFFFFFFF9: exception return

        .ltorg
        .section .rodata
msg_ticks: .asciz "ticks="
        .data
        .balign 4
ticks:  .word 0
