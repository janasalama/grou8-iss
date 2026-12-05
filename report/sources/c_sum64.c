typedef unsigned long long u64;
u64 sum64(const u64 *a, int n) { u64 s = 0; for (int i = 0; i < n; i++) s += a[i]; return s; }
