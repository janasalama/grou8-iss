#include "iss.h"

uint32_t r[16];
int N, Z, C, V;
uint64_t instret, cycles;
uint32_t cur_pc;
int cpu_m0plus;
int ext_rev16_revsh;
int branch_taken;

//registers

//reading r15 gives the current instruction's address + 4 (the pipeline-offset convention of Thumb). Every other register reads normally.
uint32_t read_reg(int i) { return i == 15 ? cur_pc + 4 : r[i]; }

//sp is always a multiple of 4: bits 1 and 0 are cleared on every write.
void write_reg(int i, uint32_t v) { r[i] = (i == 13) ? (v & ~3u) : v; }

//A plain branch (B, BL, MOV pc, ADD pc): bit 0 of the target is ignored.
void branch_to(uint32_t target, uint32_t *next) { *next = target & ~1u; branch_taken = 1; }

//A BX-style branch (BX, BLX, POP {pc}): bit 0 must be 1 (Thumb state), else INVSTATE.
void write_pc_bx(uint32_t target, uint32_t *next)
{
    if (!(target & 1)) fault(F_INVSTATE, cur_pc);
    *next = target & ~1u;
    branch_taken = 1;
}

//flags and arithmetic

static void set_nz(uint32_t v) { N = v >> 31; Z = (v == 0); }

//AddWithCarry(x, y, carry_in) exactly as in the ARM manual:
  //result = x + y + carry_in        (32 bits)
  //C = the sum did not fit in 32 bits (unsigned carry out)
  //V = the signed sum differs from the signed value of the 32-bit result (signed overflow)
  //Subtraction is x + NOT(y) + 1, so after a subtract C = 1 means "no borrow".
static uint32_t add_c(uint32_t x, uint32_t y, uint32_t cin, int *c, int *v)
{
    uint64_t usum = (uint64_t)x + (uint64_t)y + cin;
    int64_t  ssum = (int64_t)(int32_t)x + (int64_t)(int32_t)y + (int64_t)cin;
    uint32_t res  = (uint32_t)usum;
    *c = (int)((usum >> 32) & 1);
    *v = (ssum != (int64_t)(int32_t)res);
    return res;
}

//add/sub-type instruction: result written (or not) and all four flags set.
static void set_nzcv(uint32_t res, int c, int v) { set_nz(res); C = c; V = v; }
