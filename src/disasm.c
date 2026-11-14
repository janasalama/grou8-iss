#include "iss.h"

static const char *regname(int i)
{
    static const char *n[16] = { "r0","r1","r2","r3","r4","r5","r6","r7","r8","r9","r10","r11","r12","sp","lr","pc" };
    return n[i & 15];
}

static const char *condname(int c)
{
    static const char *n[14] = { "eq","ne","cs","cc","mi","pl","vs","vc","hi","ls","ge","lt","gt","le" };
    return n[c];
}

// "{r4, r5, lr}" : low registers in order, then lr (bit 14) or pc (bit 15) 
static void reglist(char *out, size_t n, unsigned list)
{
    size_t k = 0;
    int first = 1;
    out[0] = 0;
    k += (size_t)snprintf(out + k, n - k, "{");
    for (int i = 0; i < 16; i++) {
        if (!(list & (1u << i))) continue;
        k += (size_t)snprintf(out + k, n - k, "%s%s", first ? "" : ", ", regname(i));
        first = 0;
    }
    snprintf(out + k, n - k, "}");
}