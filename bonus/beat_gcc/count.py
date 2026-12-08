# usage: python3 count.py prog.trace start_hex end_hex  -> instructions per call
import sys
t, lo, hi = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3], 16)
runs, cur = [], 0
for line in open(t):
    pc = int(line.split()[0], 16)
    if lo <= pc < hi: cur += 1
    elif cur: runs.append(cur); cur = 0
if cur: runs.append(cur)
print(runs, "total", sum(runs))
