import textwrap
STR="The quick brown fox jumps over the lazy dog"
ARR=[17,-4,92,33,0,58,-71,8,25,64,3,99,-20,41,12,77,5,-9,50,28]
S64=[0x00000001FFFFFFFF,0x0000000200000001,0x00000000FFFFFFFF,0x7FFFFFFF00000000,0x00000003FFFFFFF0,0x0000000100000000,
     0x00000000FFFFFFFE,0x000000120000000F,0x00000005FFFFFFFF,0x0000000700000007,0x00000000FFFFFFFF,0x00000040FFFFFFFF,
     0x00000001FFFFFFFF,0x0000000A0000000A,0x0000000000000001,0x00000009FFFFFFF9]
FUN={}
FUN['strlen']=("""
        .thumb_func
        .global func
func:   mov     r1, r0
1:      ldrb    r2, [r1, #0]
        adds    r1, #1
        cmp     r2, #0
        bne     1b
        subs    r0, r1, r0
        subs    r0, #1
        bx      lr
""","ldr r0, =data\n        ")
FUN['bsort']=("""
        .thumb_func
        .global func
func:   push    {r4, r5}
        subs    r1, #1
2:      movs    r2, r0
        movs    r3, r1
1:      ldr     r4, [r2, #0]
        ldr     r5, [r2, #4]
        cmp     r4, r5
        ble     3f
        str     r5, [r2, #0]
        str     r4, [r2, #4]
3:      adds    r2, #4
        subs    r3, #1
        bne     1b
        subs    r1, #1
        bne     2b
        pop     {r4, r5}
        bx      lr
""","ldr r0, =data\n        movs r1, #20\n        ")
FUN['fib']=("""
        .thumb_func
        .global func
func:   push    {r4, r5, lr}
        cmp     r0, #2
        blt     1f
        movs    r4, r0
        subs    r0, #1
        bl      func
        movs    r5, r0
        subs    r0, r4, #2
        bl      func
        adds    r0, r0, r5
1:      pop     {r4, r5, pc}
""","movs r0, #15\n        ")
FUN['sum64']=("""
        .thumb_func
        .global func
func:   push    {r4, r5}
        movs    r2, #0
        movs    r3, #0
1:      ldr     r4, [r0, #0]
        ldr     r5, [r0, #4]
        adds    r2, r2, r4
        adcs    r3, r5
        adds    r0, #8
        subs    r1, #1
        bne     1b
        movs    r0, r2
        movs    r1, r3
        pop     {r4, r5}
        bx      lr
""","ldr r0, =data\n        movs r1, #16\n        ")
def data(name):
    if name=='strlen': return 'data:  .asciz "%s"\n'%STR
    if name=='bsort': return '        .balign 4\ndata:  .word '+", ".join(map(str,ARR))+"\n"
    if name=='sum64': return '        .balign 4\ndata:\n'+"".join("        .word 0x%08x, 0x%08x\n"%(v&0xffffffff,v>>32) for v in S64)
    return ""
def harness(name, body):
    args=FUN[name][1] if name in FUN else FUN['strlen'][1]
    if name=='empty': args=EMPTYARGS
    d=data(name)
    after=""
    if name=='bsort': after="""        ldr  r6, =data
        movs r7, #20
pr:     ldr  r0, [r6, #0]
        svc  #0x12
        movs r0, #32
        svc  #0x10
        adds r6, #4
        subs r7, #1
        bne  pr
"""
    return f"""@ main(void) is not used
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
        svc  #0x31
        mov  r4, r0
        svc  #0x30
        mov  r5, r0
        {args}bl   func
        mov  r6, r0
        mov  r7, r1
        svc  #0x31
        mov  r8, r0
        svc  #0x30
        subs r5, r0, r5
        mov  r0, r8
        subs r4, r0, r4
        movs r0, r4
        svc  #0x12
        movs r0, #32
        svc  #0x10
        movs r0, r5
        svc  #0x12
        movs r0, #32
        svc  #0x10
        movs r0, r6
        svc  #0x12
        movs r0, #32
        svc  #0x10
        movs r0, r7
        svc  #0x12
        movs r0, #10
        svc  #0x10
{after}        movs r0, #0
        svc  #0x00
        .ltorg
        .data
{d}"""
EMPTYARGS=""
import sys
for n,(body,args) in FUN.items():
    open(f"{n}.s","w").write(harness(n,body)+"\n        .text\n"+body)
    EMPTYARGS=args
    open(f"empty_{n}.s","w").write(harness('empty',"")+"\n        .text\n        .thumb_func\n        .global func\nfunc:   bx lr\n")
    # data section for empty is absent (args reference data) -> add
    open(f"empty_{n}.s","a").write("        .data\n"+data(n)) if n!='strlen' else open(f"empty_{n}.s","a").write("        .data\n"+data(n)+"        .balign 4\n")
    open(f"func_{n}.s","w").write("        .syntax unified\n        .cpu cortex-m0\n        .thumb\n        .text\n"+body)
