#include "iss.h"

int is_wide(uint16_t hw1)
{
    unsigned top = hw1 >> 11;
    return top == 0x1D || top == 0x1E || top == 0x1F;
}

/* sign-extend the low `bits` bits of x */
static int32_t sext(uint32_t x, int bits)
{
    uint32_t m = 1u << (bits - 1);
    x &= (1u << bits) - 1;
    return (int32_t)((x ^ m) - m);
}