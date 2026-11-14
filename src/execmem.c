#include "iss.h"

static int popcount16(uint16_t x) { int n = 0; while (x) { n += x & 1; x >>= 1; } return n; }

void exec_mem(const Insn *in, uint32_t *next)
{
    const int rd = in->rd, rn = in->rn, rm = in->rm;   // rd is the "Rt" of loads and stores 
    uint32_t addr, base;

    switch (in->op) {

    // loads 
    case OP_LDR_IMM:   r[rd] = data_read(r[rn] + (uint32_t)in->imm, 4); break;
    case OP_LDR_REG:   r[rd] = data_read(r[rn] + r[rm], 4); break;
    case OP_LDR_SP:    r[rd] = data_read(r[13] + (uint32_t)in->imm, 4); break;
    case OP_LDR_LIT:                                             // base is the pc (+4) rounded DOWN to a multiple of 4 
        r[rd] = data_read(((cur_pc + 4) & ~3u) + (uint32_t)in->imm, 4); break;
    case OP_LDRB_IMM:  r[rd] = data_read(r[rn] + (uint32_t)in->imm, 1); break;
    case OP_LDRB_REG:  r[rd] = data_read(r[rn] + r[rm], 1); break;
    case OP_LDRH_IMM:  r[rd] = data_read(r[rn] + (uint32_t)in->imm, 2); break;
    case OP_LDRH_REG:  r[rd] = data_read(r[rn] + r[rm], 2); break;
    case OP_LDRSB_REG: r[rd] = (uint32_t)(int32_t)(int8_t)data_read(r[rn] + r[rm], 1); break;    // sign-extend
    case OP_LDRSH_REG: r[rd] = (uint32_t)(int32_t)(int16_t)data_read(r[rn] + r[rm], 2); break;

    // stores 
    case OP_STR_IMM:   data_write(r[rn] + (uint32_t)in->imm, r[rd], 4); break;
    case OP_STR_REG:   data_write(r[rn] + r[rm], r[rd], 4); break;
    case OP_STR_SP:    data_write(r[13] + (uint32_t)in->imm, r[rd], 4); break;
    case OP_STRB_IMM:  data_write(r[rn] + (uint32_t)in->imm, r[rd] & 0xFF, 1); break;
    case OP_STRB_REG:  data_write(r[rn] + r[rm], r[rd] & 0xFF, 1); break;
    case OP_STRH_IMM:  data_write(r[rn] + (uint32_t)in->imm, r[rd] & 0xFFFF, 2); break;
    case OP_STRH_REG:  data_write(r[rn] + r[rm], r[rd] & 0xFFFF, 2); break;

    // LDM Rn{!}, {list}: lowest register from the lowest address 
    case OP_LDM:
        base = r[rn];
        if (base & 3) fault(F_UNALIGNED, cur_pc);                // the base must be word aligned 
        addr = base;
        for (int i = 0; i < 8; i++)
            if (in->list & (1u << i)) { r[i] = data_read(addr, 4); addr += 4; }
        if (!(in->list & (1u << rn))) r[rn] = addr;              // write back unless Rn is in the list
        break;

    // STM Rn!, {list}: always writes back
    case OP_STM:
        base = r[rn];
        if (base & 3) fault(F_UNALIGNED, cur_pc);
        addr = base;
        for (int i = 0; i < 8; i++)
            if (in->list & (1u << i)) { data_write(addr, r[i], 4); addr += 4; }
        r[rn] = addr;
        break;

    // PUSH {list[,lr]}: sp goes down first; the lowest-numbered register lands at the lowest address 
    case OP_PUSH: {
        int count = popcount16(in->list);
        uint32_t sp = r[13] - 4u * (uint32_t)count;
        addr = sp;
        for (int i = 0; i < 8; i++)
            if (in->list & (1u << i)) { data_write(addr, r[i], 4); addr += 4; }
        if (in->list & (1u << 14)) data_write(addr, r[14], 4);   // lr goes last, at the highest address
        write_reg(13, sp);
        break;
    }

    // POP {list[,pc]}: loads upwards; popping into pc is a branch and needs bit 0 set
    case OP_POP: {
        int count = popcount16(in->list);
        uint32_t sp = r[13];
        addr = sp;
        for (int i = 0; i < 8; i++)
            if (in->list & (1u << i)) { r[i] = data_read(addr, 4); addr += 4; }
        uint32_t target = 0;
        if (in->list & (1u << 15)) target = data_read(addr, 4);
        write_reg(13, sp + 4u * (uint32_t)count);
        if (in->list & (1u << 15)) write_pc_bx(target, next);
        break;
    }

    default:
        fault(F_UNDEFINED, cur_pc);                              // cannot happen: decode_hw only returns known ops
    }
}