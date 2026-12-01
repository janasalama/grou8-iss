/* exec.c - one instruction at a time: ALU, shifts, flags, branches.
step() is the heart of the simulator:
    fetch -> decode -> (fault if undefined) -> execute -> retire -> trace
Conventions used:
    - r[15] holds the address of the instruction being executed. Instructions that read "pc" must see that address + 4 (read_reg does this), and branches compute their target from it.
     - `next` is where the pc goes after this instruction; it starts as the next sequential address and a branch overwrites it.
 Flag rules:
     - ADDS SUBS ADCS SBCS RSBS CMP CMN  set N Z C V
    - ANDS ORRS EORS BICS MVNS TST MOVS  set N Z (C and V unchanged)
     - shifts (LSLS LSRS ASRS RORS)       set N Z C (V unchanged)
     - MULS                               sets N Z
     - everything else (high-register MOV/ADD, add/sub sp, ADR, extends, REV, loads, stores, branches, SVC) leaves the flags alone
 */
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
    if (ext_exc && exc_try_return(target, next)) { branch_taken = 1; return; }   //BONUS: EXC_RETURN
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

//shifts. `amt` is the shift amount; the carry flag is updated as the manual says.
//amt == 0 leaves the value AND the carry flag unchanged (register shifts: low byte of Rm == 0;
  //immediate LSLS #0 never reaches here because it is decoded as MOVS).
static uint32_t shl(uint32_t v, uint32_t amt)
{
    if (amt == 0) return v;
    if (amt < 32)  { C = (v >> (32 - amt)) & 1; return v << amt; }
    if (amt == 32) { C = v & 1; return 0; }
    C = 0; return 0;
}
static uint32_t shr(uint32_t v, uint32_t amt)               //logical shift right
{
    if (amt == 0) return v;
    if (amt < 32)  { C = (v >> (amt - 1)) & 1; return v >> amt; }
    if (amt == 32) { C = v >> 31; return 0; }
    C = 0; return 0;
}
static uint32_t sar(uint32_t v, uint32_t amt)               //arithmetic shift right
{
    if (amt == 0) return v;
    if (amt < 32) { C = (v >> (amt - 1)) & 1; return (uint32_t)((int32_t)v >> amt); }
    C = v >> 31;                                            //32 or more: all copies of the sign bit
    return (v >> 31) ? 0xFFFFFFFFu : 0;
}
static uint32_t ror(uint32_t v, uint32_t amt)
{
    if (amt == 0) return v;
    unsigned n = amt & 31;
    if (n == 0) { C = v >> 31; return v; }                  //a multiple of 32: value unchanged, C = bit 31
    uint32_t res = (v >> n) | (v << (32 - n));
    C = res >> 31;
    return res;
}

//conditions
static int cond_true(unsigned cond)
{
    switch (cond) {
    case 0x0: return Z;                  // EQ
    case 0x1: return !Z;                 // NE
    case 0x2: return C;                  // CS / HS
    case 0x3: return !C;                 // CC / LO
    case 0x4: return N;                  // MI
    case 0x5: return !N;                 // PL
    case 0x6: return V;                  // VS
    case 0x7: return !V;                 // VC
    case 0x8: return C && !Z;            // HI
    case 0x9: return !C || Z;            // LS
    case 0xA: return N == V;             // GE
    case 0xB: return N != V;             // LT
    case 0xC: return !Z && N == V;       // GT
    case 0xD: return Z || N != V;        // LE
    }
    return 0;
}

//execute

static uint32_t bswap32(uint32_t x)
{
    return (x >> 24) | ((x >> 8) & 0xFF00u) | ((x << 8) & 0xFF0000u) | (x << 24);
}

static void execute(const Insn *in, uint32_t *next)
{
    uint32_t a, b, res;
    int c, v;
    const int rd = in->rd, rn = in->rn, rm = in->rm;

    switch (in->op) {

    //move
    case OP_MOVS_IMM: res = (uint32_t)in->imm; r[rd] = res; set_nz(res); break;
    case OP_MOVS_REG: res = r[rm];             r[rd] = res; set_nz(res); break;      //LSLS #0: C unchanged
    case OP_MVNS:     res = ~r[rm];            r[rd] = res; set_nz(res); break;
    case OP_MOV_HI:                                                                  //no flags
        res = read_reg(rm);
        if (rd == 15) branch_to(res, next); else write_reg(rd, res);
        break;

    //add / subtract
    case OP_ADDS_REG:  res = add_c(r[rn], r[rm], 0, &c, &v);             r[rd] = res; set_nzcv(res, c, v); break;
    case OP_ADDS_IMM3: case OP_ADDS_IMM8:
                       res = add_c(r[rn], (uint32_t)in->imm, 0, &c, &v); r[rd] = res; set_nzcv(res, c, v); break;
    case OP_SUBS_REG:  res = add_c(r[rn], ~r[rm], 1, &c, &v);            r[rd] = res; set_nzcv(res, c, v); break;
    case OP_SUBS_IMM3: case OP_SUBS_IMM8:
                       res = add_c(r[rn], ~(uint32_t)in->imm, 1, &c, &v); r[rd] = res; set_nzcv(res, c, v); break;
    case OP_ADCS:      res = add_c(r[rd], r[rm], C, &c, &v);             r[rd] = res; set_nzcv(res, c, v); break;
    case OP_SBCS:      res = add_c(r[rd], ~r[rm], C, &c, &v);            r[rd] = res; set_nzcv(res, c, v); break;  // Rn - Rm - NOT(C)
    case OP_RSBS:      res = add_c(~r[rn], 0, 1, &c, &v);                r[rd] = res; set_nzcv(res, c, v); break;  // 0 - Rn
    case OP_MULS:      res = r[rd] * r[rm];                              r[rd] = res; set_nz(res); break;

    case OP_ADD_HI:                                                                  //ADD Rdn, Rm: no flags
        res = read_reg(rn) + read_reg(rm);
        if (rd == 15) branch_to(res, next); else write_reg(rd, res);
        break;
    case OP_ADD_RD_SP:  r[rd] = r[13] + (uint32_t)in->imm; break;                    //ADD Rd, sp, #imm
    case OP_ADD_SP_IMM: write_reg(13, r[13] + (uint32_t)in->imm); break;
    case OP_SUB_SP_IMM: write_reg(13, r[13] - (uint32_t)in->imm); break;
    case OP_ADR:        r[rd] = ((cur_pc + 4) & ~3u) + (uint32_t)in->imm; break;     //no memory read, no flags

    //logic
    case OP_ANDS: res = r[rd] & r[rm];  r[rd] = res; set_nz(res); break;
    case OP_ORRS: res = r[rd] | r[rm];  r[rd] = res; set_nz(res); break;
    case OP_EORS: res = r[rd] ^ r[rm];  r[rd] = res; set_nz(res); break;
    case OP_BICS: res = r[rd] & ~r[rm]; r[rd] = res; set_nz(res); break;
    case OP_TST:  set_nz(r[rn] & r[rm]); break;

    //shifts (N, Z and C are set)
    case OP_LSLS_IMM: res = shl(r[rm], (uint32_t)in->imm); r[rd] = res; set_nz(res); break;
    case OP_LSRS_IMM: res = shr(r[rm], (uint32_t)in->imm); r[rd] = res; set_nz(res); break;   //imm 32 came from #0
    case OP_ASRS_IMM: res = sar(r[rm], (uint32_t)in->imm); r[rd] = res; set_nz(res); break;
    case OP_LSLS_REG: res = shl(r[rd], r[rm] & 0xFF); r[rd] = res; set_nz(res); break;       //only the low byte of Rm
    case OP_LSRS_REG: res = shr(r[rd], r[rm] & 0xFF); r[rd] = res; set_nz(res); break;
    case OP_ASRS_REG: res = sar(r[rd], r[rm] & 0xFF); r[rd] = res; set_nz(res); break;
    case OP_RORS_REG: res = ror(r[rd], r[rm] & 0xFF); r[rd] = res; set_nz(res); break;

    //compare (flags only)
    case OP_CMP_IMM: res = add_c(r[rn], ~(uint32_t)in->imm, 1, &c, &v); set_nzcv(res, c, v); break;
    case OP_CMP_REG: res = add_c(r[rn], ~r[rm], 1, &c, &v);             set_nzcv(res, c, v); break;
    case OP_CMP_HI:  a = read_reg(rn); b = read_reg(rm);
                     res = add_c(a, ~b, 1, &c, &v);                     set_nzcv(res, c, v); break;
    case OP_CMN:     res = add_c(r[rn], r[rm], 0, &c, &v);              set_nzcv(res, c, v); break;

    //extend / reverse (no flags)
    case OP_SXTB:  r[rd] = (uint32_t)(int32_t)(int8_t)r[rm];  break;
    case OP_SXTH:  r[rd] = (uint32_t)(int32_t)(int16_t)r[rm]; break;
    case OP_UXTB:  r[rd] = r[rm] & 0xFF;   break;
    case OP_UXTH:  r[rd] = r[rm] & 0xFFFF; break;
    case OP_REV:   r[rd] = bswap32(r[rm]); break;
    case OP_REV16: a = r[rm]; r[rd] = ((a & 0x00FF00FFu) << 8) | ((a >> 8) & 0x00FF00FFu); break;  // bytes swapped in each halfword
    case OP_REVSH: a = r[rm]; r[rd] = (uint32_t)(int32_t)(int16_t)(((a & 0xFF) << 8) | ((a >> 8) & 0xFF)); break;

    //branches
    case OP_B:     branch_to(cur_pc + 4 + (uint32_t)in->imm, next); break;
    case OP_BCOND: if (cond_true(in->cond)) branch_to(cur_pc + 4 + (uint32_t)in->imm, next); break;
    case OP_BL:                                                  //lr = return address with bit 0 set
        r[14] = (cur_pc + 4) | 1;
        branch_to(cur_pc + 4 + (uint32_t)in->imm, next);
        step_cycles += 1;                                        //BL costs one extra cycle (course model)
        break;
    case OP_BX:    write_pc_bx(read_reg(rm), next); break;
    case OP_BLX:   a = read_reg(rm);                             //read the target BEFORE lr changes (BLX lr)
                   if (!(a & 1)) fault(F_INVSTATE, cur_pc);
                   r[14] = (cur_pc + 2) | 1;
                   write_pc_bx(a, next);
                   break;

    //system
    case OP_SVC:   do_svc((uint32_t)in->imm); break;
    case OP_NOP:   break;

    //everything that touches memory
    default:       exec_mem(in, next); break;
    }
}

//step

void step(void)
{
    if (ext_exc) exc_check_entry();           //BONUS: take a pending SysTick exception first
    uint32_t pc = r[15];
    cur_pc = pc;
    nwrites = 0;
    step_cycles = 1;                         //every instruction costs one cycle
    branch_taken = 0;

    uint16_t hw1 = fetch16(pc);              //plus data accesses and branch penalties added below
    uint16_t hw2 = 0;
    if (is_wide(hw1)) hw2 = fetch16(pc + 2); //a failed fetch reports the attempted address

    Insn in;
    decode_hw(hw1, hw2, &in);
    if (in.op == OP_UNDEFINED) fault(F_UNDEFINED, pc);

    if (trace_file) trace_begin();           //remember the registers before the instruction

    uint32_t next = pc + in.size;
    execute(&in, &next);

    if (branch_taken) step_cycles += cpu_m0plus ? 1 : 2;       //taken-branch penalty

    r[15] = next;                            //retire the instruction
    instret++;
    cycles += (uint64_t)step_cycles;
    if (ext_exc) exc_tick(step_cycles);      //BONUS: SysTick counts CPU cycles

    if (trace_file && trace_enabled) trace_emit(&in, pc);
}
