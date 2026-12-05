import subprocess,re,json
A="/tmp/gcc13/arm/bin/arm-none-eabi-"; R="/tmp/gcc13/rv/bin/riscv-none-elf-"
exec(open('rv.py').read().split("import re\ndef named")[0])
FLC=["-O2","-ffreestanding","-fno-builtin","-fno-stack-protector"]
cmap={'strlen':'my_strlen','bsort':'bsort','fib':'fib','sum64':'sum64'}
def sz(readelf,f):
    for l in subprocess.check_output([readelf,"-SW",f],text=True).splitlines():
        m=re.search(r'\]\s+\.text\s+\w+\s+[0-9a-f]+\s+[0-9a-f]+\s+([0-9a-f]+)',l)
        if m: return int(m.group(1),16)
sizes={}
for n,c in cmap.items():
    subprocess.check_call([A+"gcc","-mcpu=cortex-m0","-mthumb","-x","assembler","-c",f"func_{n}.s","-o","gnu/hT.o"])
    subprocess.check_call([R+"gcc","-march=rv32i","-mabi=ilp32","-x","assembler","-c",f"rvfunc_{n}.s","-o","gnu/hR.o"])
    subprocess.check_call([A+"gcc","-mcpu=cortex-m0","-mthumb",*FLC,"-c",f"c_{c}.c","-o","gnu/cT.o"])
    subprocess.check_call([R+"gcc","-march=rv32i","-mabi=ilp32",*FLC,"-c",f"c_{c}.c","-o","gnu/cR.o"])
    sizes[n]=[sz(A+"readelf","gnu/hT.o"),sz(R+"readelf","gnu/hR.o"),sz(A+"readelf","gnu/cT.o"),sz(R+"readelf","gnu/cR.o")]
    asm=subprocess.check_output([R+"gcc","-march=rv32i","-mabi=ilp32",*FLC,f"-D{c}=func","-S",f"c_{c}.c","-o","-"],text=True)
    out=[]
    for l in asm.splitlines():
        s=l.strip()
        if s.startswith(".") and not s.startswith(".L"): continue
        if not s: continue
        s=s.split("#")[0].rstrip().replace(".L","L")
        if s: out.append(s if s.endswith(":") else "        "+s)
    open(f"gnu/cfrv_{n}.s","w").write(prog(n,"\n".join(out)+"\n","func"))
open("gnu/sizes.txt","w").write("".join(f"{n} {' '.join(map(str,v))}\n" for n,v in sizes.items()))
print(sizes)
