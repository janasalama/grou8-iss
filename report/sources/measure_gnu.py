import subprocess,re,json
ISS="/tmp/sim/repo/iss"
def run(dump,cpu):
    o=subprocess.run([ISS,"--cpu",cpu,dump],capture_output=True,text=True).stdout.split("\n")[0].split()
    return int(o[0]),int(o[1])
def rars(f):
    r=subprocess.run(["java","-jar","/tmp/rars.jar","nc","me","ic",f],capture_output=True,text=True)
    return int(r.stderr.strip().splitlines()[-1])
def trace_count(dump, elf, start_sym="func"):
    syms=subprocess.check_output(["/tmp/gcc13/arm/bin/arm-none-eabi-nm","-n",elf],text=True).splitlines()
    addrs=[(int(l.split()[0],16),l.split()[2]) for l in syms if len(l.split())==3 and l.split()[1] in "tT"]
    a=[x for x in addrs if x[1]==start_sym][0][0]
    nxt=[x[0] for x in addrs if x[0]>a]; b=nxt[0] if nxt else 0x10000
    subprocess.run([ISS,"--trace","/tmp/cmp.tr",dump],capture_output=True)
    n=0
    for l in open("/tmp/cmp.tr"):
        pc=int(l.split()[0],16)
        if a<=pc<b: n+=1
    return n
BX={"m0":3,"m0plus":2}
RVE={"strlen":8,"bsort":190,"fib":7,"sum64":16}
res={}
for n in ("strlen","bsort","fib","sum64"):
    r={}
    for tag,F,E in (("hand","gnu/%s.dump"%n,"gnu/empty_%s.dump"%n),("c","gnu/hx_%s.dump"%n,"empty_%s.dump"%n)):
        for cpu in ("m0","m0plus"):
            fc,fi=run(F,cpu); ec,ei=run(E,cpu)
            cyc=fc-(ec-BX[cpu]); ins=fi-(ei-1)
            r[f"thumb_{tag}_{cpu}"]={"cycles":cyc,"instr":ins,"cpi":round(cyc/ins,3)}
    r["thumb_hand_trace_instr"]=trace_count(f"gnu/{n}.dump",f"gnu/{n}.elf")
    r["rv_hand_instr"]=rars(f"rv_{n}.s")-(rars(f"rv_empty_{n}.s")-1)
    r["rv_c_instr"]=rars(f"gnu/cfrv_{n}.s")-(rars(f"rv_empty_{n}.s")-1)
    res[n]=r
json.dump(res,open("gnu/results.json","w"),indent=1)
for n,r in res.items():
    print(n,json.dumps(r))
