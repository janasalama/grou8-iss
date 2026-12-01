/* ===== CSCE 2303 bare-metal runtime: leave this block unchanged =====
 * No headers, standard library, libgcc, heap, or operating system.
 * ARM AAPCS passes arguments/results in r0-r3, matching the course SVC ABI.
 * Naked wrappers contain only basic assembly; the SVC preserves other registers.
 */
#define ISS_CALL __attribute__((naked, noinline, unused)) static
ISS_CALL void iss_putchar(int byte)                     { __asm volatile("svc #0x10\n bx lr"); }
ISS_CALL void iss_puts(const char *text)                 { __asm volatile("svc #0x11\n bx lr"); }
ISS_CALL void iss_putint(int value)                     { __asm volatile("svc #0x12\n bx lr"); }
ISS_CALL void iss_puthex(unsigned value)                { __asm volatile("svc #0x13\n bx lr"); }
ISS_CALL int iss_getchar(void)                          { __asm volatile("svc #0x14\n bx lr"); }
ISS_CALL int iss_getint(void)                           { __asm volatile("svc #0x15\n bx lr"); }
ISS_CALL int iss_read(int fd, void *buf, unsigned n)     { __asm volatile("svc #0x22\n bx lr"); }
ISS_CALL int iss_write(int fd, const void *buf, unsigned n) { __asm volatile("svc #0x23\n bx lr"); }
__attribute__((naked, noreturn)) static void iss_exit(int status) {
    __asm volatile("svc #0x00\n1: b 1b");
}
#undef ISS_CALL
extern unsigned char __bss_start__[], __bss_end__[];
int main(void);
__attribute__((noreturn)) void _start(void) {
    /* The dump loader places .data at its RAM address; clear .bss here. */
    for (unsigned char *p = __bss_start__; p < __bss_end__; ++p) *p = 0;
    iss_exit(main());
}
__attribute__((section(".vectors"), used))
static void *const vectors[2] = { (void *)0x20040000, (void *)_start };
/* ===== end of runtime block: write your program below ===== */
/* BONUS (big program): a small "toolbox" run on the simulator.
 * Sections: output helpers, division without a divider, strings, sieve of Eratosthenes,
 * quicksort, 4x4 matrix product, CRC-32, Collatz, GCD, an expression evaluator, and a
 * stack-based RPN calculator. No libraries: the M0 has no divide instruction, so we
 * write our own divide. Every result is printed, so the output can be compared with
 * refiss and with a host build of the same source. */

typedef unsigned int u32;
typedef int i32;

/* ------------------------------------------------------------ output helpers */
static void nl(void) { iss_putchar('\n'); }
static void pstr(const char *s) { iss_puts(s); }
static void pint(i32 v) { iss_putint(v); }
static void label(const char *name) { pstr(name); pstr(": "); }

/* unsigned divide by shift and subtract, one bit at a time (no hardware divide) */
static u32 udivmod(u32 n, u32 d, u32 *rem)
{
    u32 q = 0, r = 0;
    for (int i = 31; i >= 0; i--) {
        r = (r << 1) | ((n >> i) & 1u);
        if (r >= d) { r -= d; q |= (1u << i); }
    }
    if (rem) *rem = r;
    return q;
}
static u32 udiv(u32 n, u32 d) { return udivmod(n, d, 0); }
static u32 umod(u32 n, u32 d) { u32 r; udivmod(n, d, &r); return r; }

/* print an unsigned number in any base from 2 to 16, our own itoa */
static void print_base(u32 v, u32 base)
{
    char buf[34];
    int n = 0;
    if (v == 0) buf[n++] = '0';
    while (v) {
        u32 r;
        v = udivmod(v, base, &r);
        buf[n++] = "0123456789abcdef"[r];
    }
    while (n) iss_putchar(buf[--n]);
}

/* ---------------------------------------------------------------- strings */
static u32 slen(const char *s) { u32 n = 0; while (s[n]) n++; return n; }

static int scmp(const char *a, const char *b)
{
    while (*a && *a == *b) { a++; b++; }
    return (int)(unsigned char)*a - (int)(unsigned char)*b;
}

static void sreverse(char *s)
{
    u32 n = slen(s);
    for (u32 i = 0; i < n / 2; i++) { char t = s[i]; s[i] = s[n - 1 - i]; s[n - 1 - i] = t; }
}

static void scopy(char *dst, const char *src) { while ((*dst++ = *src++)) { } }

static int is_pal(const char *s)
{
    u32 n = slen(s);
    for (u32 i = 0; i < n / 2; i++) if (s[i] != s[n - 1 - i]) return 0;
    return 1;
}

static int count_vowels(const char *s)
{
    int c = 0;
    for (; *s; s++) {
        char ch = *s;
        if (ch >= 'A' && ch <= 'Z') ch = (char)(ch + 32);
        if (ch == 'a' || ch == 'e' || ch == 'i' || ch == 'o' || ch == 'u') c++;
    }
    return c;
}

static i32 parse_int(const char *s)
{
    int neg = 0;
    i32 v = 0;
    if (*s == '-') { neg = 1; s++; }
    while (*s >= '0' && *s <= '9') { v = v * 10 + (*s - '0'); s++; }
    return neg ? -v : v;
}

static void demo_strings(void)
{
    static char work[32];
    static const char *words[4] = { "refiss", "madam", "Cortex-M0", "level" };
    pstr("-- strings\n");
    for (int i = 0; i < 4; i++) {
        pstr(words[i]); pstr(" len="); pint((i32)slen(words[i]));
        pstr(" vowels="); pint(count_vowels(words[i]));
        pstr(" palindrome="); pint(is_pal(words[i])); nl();
    }
    scopy(work, "thumb");
    sreverse(work);
    label("reversed"); pstr(work); nl();
    label("cmp apple banana"); pint(scmp("apple", "banana") < 0); nl();
    label("cmp same same"); pint(scmp("same", "same")); nl();
    label("parse -1234"); pint(parse_int("-1234")); nl();
    label("parse 987"); pint(parse_int("987")); nl();
}

/* ---------------------------------------------------------------- math */
static u32 gcd(u32 a, u32 b) { while (b) { u32 t = umod(a, b); a = b; b = t; } return a; }

static u32 collatz_steps(u32 n)
{
    u32 steps = 0;
    while (n != 1) {
        if (n & 1u) n = 3u * n + 1u; else n >>= 1;
        steps++;
    }
    return steps;
}

static u32 power_mod(u32 base, u32 exp, u32 mod)
{
    u32 result = 1;
    base = umod(base, mod);
    while (exp) {
        if (exp & 1u) result = umod(result * base, mod);
        base = umod(base * base, mod);
        exp >>= 1;
    }
    return result;
}

static void demo_math(void)
{
    pstr("-- math\n");
    label("gcd(1071,462)"); pint((i32)gcd(1071, 462)); nl();
    label("gcd(270,192)"); pint((i32)gcd(270, 192)); nl();
    label("collatz(27)"); pint((i32)collatz_steps(27)); nl();
    label("collatz(97)"); pint((i32)collatz_steps(97)); nl();
    label("3^200 mod 1000"); pint((i32)power_mod(3, 200, 1000)); nl();
    label("7^222 mod 13"); pint((i32)power_mod(7, 222, 13)); nl();
    label("255 in base 2"); print_base(255, 2); nl();
    label("255 in base 16"); print_base(255, 16); nl();
    label("123456 in base 7"); print_base(123456, 7); nl();
    label("1000000 / 7"); pint((i32)udiv(1000000, 7)); pstr(" r "); pint((i32)umod(1000000, 7)); nl();
}

/* ------------------------------------------------------- sieve of Eratosthenes */
#define SIEVE_N 200
static unsigned char composite[SIEVE_N + 1];

static void demo_sieve(void)
{
    int count = 0;
    pstr("-- sieve\n");
    for (u32 i = 2; i * i <= SIEVE_N; i++)
        if (!composite[i])
            for (u32 j = i * i; j <= SIEVE_N; j += i) composite[j] = 1;
    for (u32 i = 2; i <= SIEVE_N; i++) {
        if (!composite[i]) {
            count++;
            if (count <= 15) { pint((i32)i); iss_putchar(' '); }
        }
    }
    nl();
    label("primes up to 200"); pint(count); nl();
}

/* ------------------------------------------------------------- quicksort */
static u32 lcg_state = 12345u;
static u32 lcg_next(void) { lcg_state = lcg_state * 1103515245u + 12345u; return (lcg_state >> 16) & 0x7FFFu; }

static void swap_i(i32 *a, i32 *b) { i32 t = *a; *a = *b; *b = t; }

static void quicksort(i32 *a, i32 lo, i32 hi)
{
    while (lo < hi) {
        i32 pivot = a[(lo + hi) >> 1];
        i32 i = lo, j = hi;
        while (i <= j) {
            while (a[i] < pivot) i++;
            while (a[j] > pivot) j--;
            if (i <= j) { swap_i(&a[i], &a[j]); i++; j--; }
        }
        if (j - lo < hi - i) { quicksort(a, lo, j); lo = i; }
        else { quicksort(a, i, hi); hi = j; }
    }
}

#define NSORT 24
static i32 data[NSORT];

static void print_array(const i32 *a, int n)
{
    for (int i = 0; i < n; i++) { pint(a[i]); if (i + 1 < n) iss_putchar(' '); }
    nl();
}

static void demo_sort(void)
{
    pstr("-- quicksort\n");
    for (int i = 0; i < NSORT; i++) data[i] = (i32)lcg_next() - 16384;
    label("before"); print_array(data, NSORT);
    quicksort(data, 0, NSORT - 1);
    label("after"); print_array(data, NSORT);
    int ok = 1;
    for (int i = 1; i < NSORT; i++) if (data[i - 1] > data[i]) ok = 0;
    label("sorted"); pint(ok); nl();
    label("min"); pint(data[0]); nl();
    label("max"); pint(data[NSORT - 1]); nl();
    label("median"); pint(data[NSORT / 2]); nl();
}

/* --------------------------------------------------------- matrix product */
#define M 4
static i32 ma[M][M], mb[M][M], mc[M][M];

static void matmul(void)
{
    for (int i = 0; i < M; i++)
        for (int j = 0; j < M; j++) {
            i32 s = 0;
            for (int k = 0; k < M; k++) s += ma[i][k] * mb[k][j];
            mc[i][j] = s;
        }
}

static i32 trace_of(i32 m[M][M]) { i32 t = 0; for (int i = 0; i < M; i++) t += m[i][i]; return t; }

static void demo_matrix(void)
{
    pstr("-- matrix\n");
    for (int i = 0; i < M; i++)
        for (int j = 0; j < M; j++) { ma[i][j] = i + j + 1; mb[i][j] = (i == j) ? 2 : (i - j); }
    matmul();
    for (int i = 0; i < M; i++) {
        for (int j = 0; j < M; j++) { pint(mc[i][j]); if (j + 1 < M) iss_putchar(' '); }
        nl();
    }
    label("trace"); pint(trace_of(mc)); nl();
}

/* ----------------------------------------------------------------- CRC-32 */
static u32 crc32(const unsigned char *p, u32 n)
{
    u32 crc = 0xFFFFFFFFu;
    for (u32 i = 0; i < n; i++) {
        crc ^= p[i];
        for (int b = 0; b < 8; b++) crc = (crc & 1u) ? (crc >> 1) ^ 0xEDB88320u : (crc >> 1);
    }
    return ~crc;
}

static void demo_crc(void)
{
    static const char *msgs[3] = { "123456789", "The quick brown fox", "" };
    pstr("-- crc32\n");
    for (int i = 0; i < 3; i++) {
        pstr("\""); pstr(msgs[i]); pstr("\" = ");
        iss_puthex(crc32((const unsigned char *)msgs[i], slen(msgs[i]))); nl();
    }
}

/* ------------------------------------- expression evaluator (recursive descent) */
static const char *ep;
static int eval_error;

static void skip_ws(void) { while (*ep == ' ') ep++; }
static i32 parse_expr(void);

static i32 parse_factor(void)
{
    skip_ws();
    if (*ep == '(') {
        ep++;
        i32 v = parse_expr();
        skip_ws();
        if (*ep == ')') ep++; else eval_error = 1;
        return v;
    }
    if (*ep == '-') { ep++; return -parse_factor(); }
    if (*ep >= '0' && *ep <= '9') {
        i32 v = 0;
        while (*ep >= '0' && *ep <= '9') { v = v * 10 + (*ep - '0'); ep++; }
        return v;
    }
    eval_error = 1;
    return 0;
}

static i32 parse_term(void)
{
    i32 v = parse_factor();
    for (;;) {
        skip_ws();
        if (*ep == '*') { ep++; v *= parse_factor(); }
        else if (*ep == '/') {
            ep++;
            i32 d = parse_factor();
            if (d == 0) { eval_error = 2; return 0; }
            int neg = (v < 0) != (d < 0);
            u32 uv = (u32)(v < 0 ? -v : v), ud = (u32)(d < 0 ? -d : d);
            i32 q = (i32)udiv(uv, ud);
            v = neg ? -q : q;
        } else return v;
    }
}

static i32 parse_expr(void)
{
    i32 v = parse_term();
    for (;;) {
        skip_ws();
        if (*ep == '+') { ep++; v += parse_term(); }
        else if (*ep == '-') { ep++; v -= parse_term(); }
        else return v;
    }
}

static void demo_eval(void)
{
    static const char *exprs[6] = { "1 + 2 * 3", "(1 + 2) * 3", "100 / 7 - 3", "-(4 + 5) * 2", "2 * (3 + 4) * (5 - 1)", "8 / (3 - 3)" };
    pstr("-- expressions\n");
    for (int i = 0; i < 6; i++) {
        ep = exprs[i];
        eval_error = 0;
        i32 v = parse_expr();
        pstr(exprs[i]); pstr(" = ");
        if (eval_error == 2) pstr("division by zero");
        else if (eval_error) pstr("error");
        else pint(v);
        nl();
    }
}

/* ------------------------------------------------------------ RPN calculator */
#define STACK_MAX 16
static i32 stack[STACK_MAX];
static int sp_;

static int push(i32 v) { if (sp_ >= STACK_MAX) return 0; stack[sp_++] = v; return 1; }
static int pop(i32 *v) { if (sp_ <= 0) return 0; *v = stack[--sp_]; return 1; }

static int rpn(const char *s, i32 *result)
{
    sp_ = 0;
    while (*s) {
        if (*s == ' ') { s++; continue; }
        if (*s >= '0' && *s <= '9') {
            i32 v = 0;
            while (*s >= '0' && *s <= '9') { v = v * 10 + (*s - '0'); s++; }
            if (!push(v)) return 0;
        } else {
            i32 a, b;
            char op = *s++;
            if (!pop(&b) || !pop(&a)) return 0;
            if (op == '+') a += b; else if (op == '-') a -= b; else if (op == '*') a *= b; else return 0;
            push(a);
        }
    }
    if (sp_ != 1) return 0;
    pop(result);
    return 1;
}

static void demo_rpn(void)
{
    static const char *progs[4] = { "3 4 + 2 *", "5 1 2 + 4 * + 3 -", "2 3 4 * 5 + *", "1 +" };
    pstr("-- rpn\n");
    for (int i = 0; i < 4; i++) {
        i32 r = 0;
        pstr(progs[i]); pstr(" => ");
        if (rpn(progs[i], &r)) pint(r); else pstr("bad program");
        nl();
    }
}

/* ------------------------------------------------------------------- main */
int main(void)
{
    pstr("big program on the Cortex-M0 ISS\n");
    demo_strings();
    demo_math();
    demo_sieve();
    demo_sort();
    demo_matrix();
    demo_crc();
    demo_eval();
    demo_rpn();
    pstr("done\n");
    return 0;
}
