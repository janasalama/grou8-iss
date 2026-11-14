@ main(void) is not used: this image enters at _start.
@ CP1 program 2 (port of RARS HW3 Problem 2): count uppercase, lowercase and digits in a string.
@ Same prompt and output as 2.s. Member B.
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
        ldr     r0, =buf          @ r0 = buffer in RAM
        movs    r1, #255          @ max characters
        bl      readLine          @ stores chars up to newline / EOF, NUL terminated
        ldr     r0, =buf
        bl      countTypes        @ r0 = upper, r1 = lower, r2 = digits
        mov     r4, r0
        mov     r5, r1
        mov     r6, r2
        ldr     r0, =m_up
        mov     r1, r4
        bl      printCount
        ldr     r0, =m_low
        mov     r1, r5
        bl      printCount
        ldr     r0, =m_dig
        mov     r1, r6
        bl      printCount
        movs    r0, #0
        svc     #0x00

@ readLine(r0 = buf, r1 = max): RARS ecall 8 keeps the newline; countTypes stops at it anyway.
        .thumb_func
readLine:
        push    {r4, r5, lr}
        mov     r4, r0            @ write pointer
        mov     r5, r1            @ room left
1:      cmp     r5, #0
        beq     3f
        svc     #0x14             @ GETCHAR -> r0 (-1 at EOF)
        cmp     r0, #0
        blt     3f                @ EOF
        strb    r0, [r4, #0]
        adds    r4, r4, #1
        subs    r5, r5, #1
        cmp     r0, #10
        bne     1b                @ stop after the newline
3:      movs    r0, #0
        strb    r0, [r4, #0]      @ terminating NUL
        pop     {r4, r5, pc}

@ countTypes(r0 = string) -> r0 upper, r1 lower, r2 digits
@ Range test trick from the RARS version: (c - 'A') < 26 as an UNSIGNED compare.
        .thumb_func
countTypes:
        push    {r4, r5, r6, lr}
        movs    r1, #0            @ lower
        movs    r2, #0            @ digits
        movs    r3, #0            @ upper
1:      ldrb    r4, [r0, #0]      @ current character
        cmp     r4, #0
        beq     9f
        cmp     r4, #10
        beq     9f
        mov     r5, r4            @ Thumb-1 SUBS only takes #0-7 with 3 registers,
        subs    r5, #65          @ so copy first, then subtract (c - 'A')
        cmp     r5, #26
        bhs     2f                @ unsigned >= 26: not uppercase
        adds    r3, r3, #1
        b       4f
2:      mov     r5, r4
        subs    r5, #97          @ c - 'a'
        cmp     r5, #26
        bhs     3f
        adds    r1, r1, #1
        b       4f
3:      mov     r5, r4
        subs    r5, #48          @ c - '0'
        cmp     r5, #10
        bhs     4f
        adds    r2, r2, #1
4:      adds    r0, r0, #1
        b       1b
9:      mov     r0, r3
        pop     {r4, r5, r6, pc}

@ printCount(r0 = label, r1 = number)
        .thumb_func
printCount:
        push    {r4, lr}
        mov     r4, r1
        svc     #0x11
        mov     r0, r4
        svc     #0x12
        ldr     r0, =nl
        svc     #0x11
        pop     {r4, pc}

        .ltorg
        .section .rodata
prompt: .asciz "Enter a string: "
m_up:   .asciz "Uppercase letters: "
m_low:  .asciz "Lowercase letters: "
m_dig:  .asciz "Digits: "
nl:     .asciz "\n"
        .section .bss
        .align  2
buf:    .space  256
