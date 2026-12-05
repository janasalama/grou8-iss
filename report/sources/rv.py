exec(open('gen.py').read().split('FUN={}')[0].replace('import textwrap',''))
F={}
F['strlen']="""strlen:
        mv   t0, a0
1:      lbu  t1, 0(t0)
        addi t0, t0, 1
        bnez t1, 1b
        sub  a0, t0, a0
        addi a0, a0, -1
        ret
"""
F['bsort']="""bsort:
        addi a1, a1, -1
2:      mv   t0, a0
        mv   t1, a1
1:      lw   t2, 0(t0)
        lw   t3, 4(t0)
        ble  t2, t3, 3f
        sw   t3, 0(t0)
        sw   t2, 4(t0)
3:      addi t0, t0, 4
        addi t1, t1, -1
        bnez t1, 1b
        addi a1, a1, -1
        bnez a1, 2b
        ret
"""
F['fib']="""fib:
        addi sp, sp, -12
        sw   ra, 8(sp)
        sw   s0, 4(sp)
        sw   s1, 0(sp)
        li   t0, 2
        blt  a0, t0, 1f
        mv   s0, a0
        addi a0, a0, -1
        jal  ra, fib
        mv   s1, a0
        addi a0, s0, -2
        jal  ra, fib
        add  a0, a0, s1
1:      lw   ra, 8(sp)
        lw   s0, 4(sp)
        lw   s1, 0(sp)
        addi sp, sp, 12
        ret
"""
F['sum64']="""sum64:
        li   t0, 0
        li   t1, 0
1:      lw   t2, 0(a0)
        lw   t3, 4(a0)
        add  t0, t0, t2
        sltu t4, t0, t2
        add  t1, t1, t3
        add  t1, t1, t4
        addi a0, a0, 8
        addi a1, a1, -1
        bnez a1, 1b
        mv   a0, t0
        mv   a1, t1
        ret
"""
ARGS={'strlen':"la a0, data",'bsort':"la a0, data\n        li a1, 20",'fib':"li a0, 15",'sum64':"la a0, data\n        li a1, 16"}
def dat(n):
    if n=='strlen': return 'data: .asciz "%s"\n'%STR
    if n=='bsort': return 'data: .word '+", ".join(map(str,ARR))+"\n"
    if n=='sum64': return 'data: .word '+", ".join("0x%08x, 0x%08x"%(v&0xffffffff,v>>32) for v in S64)+"\n"
    return ""
def prog(n, body, fname):
    pr=""
    if n=='sum64': pr="""        mv a2, a1
        li a7, 1
        ecall
        li a0, 32
        li a7, 11
        ecall
        mv a0, a2
        li a7, 1
        ecall
"""
    elif n=='bsort': pr="""        la t5, data
        li t6, 20
p:      lw a0, 0(t5)
        li a7, 1
        ecall
        li a0, 32
        li a7, 11
        ecall
        addi t5, t5, 4
        addi t6, t6, -1
        bnez t6, p
"""
    else: pr="""        li a7, 1
        ecall
"""
    return f""".data
{dat(n)}.text
        .globl main
main:
        {ARGS[n]}
        jal  ra, {fname}
{pr}        li   a0, 0
        li   a7, 93
        ecall
{body}"""
import re
def named(n,t):
    t=re.sub(r'^(\d):',lambda m:f'{n}_L{m.group(1)}:',t,flags=re.M)
    return re.sub(r'\b(\d)[bf]\b',lambda m:f'{n}_L{m.group(1)}',t)
for n in F:
    F[n]=named(n,F[n])
    open(f"rv_{n}.s","w").write(prog(n,F[n],n))
    open(f"rv_empty_{n}.s","w").write(prog(n,f"{n}:\n        ret\n",n))
    open(f"rvfunc_{n}.s","w").write("        .text\n        .globl %s\n"%n+F[n])
