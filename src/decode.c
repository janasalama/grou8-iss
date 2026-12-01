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

void decode_hw(uint16_t hw, uint16_t hw2, Insn *in)
{
    memset(in, 0, sizeof *in);
    in->hw1 = hw;
    in->size = 2;
    in->op = OP_UNDEFINED;

    unsigned top5 = hw >> 11;

    // 32-bit instructions: only BL
    if (is_wide(hw)) {
        in->size = 4;
        in->hw2 = hw2;
        /* BL is hw1 = 11110 S imm10 and hw2 = 11 J1 1 J2 imm11. Everything else that starts
           with 11101 / 11110 / 11111 (MSR, MRS, DSB, DMB, ISB, UDF.W ...) is outside our subset. */
        if (top5 == 0x1E && (hw2 & 0xD000) == 0xD000) {
            uint32_t S     = (hw >> 10) & 1;
            uint32_t imm10 = hw & 0x3FF;
            uint32_t J1    = (hw2 >> 13) & 1;
            uint32_t J2    = (hw2 >> 11) & 1;
            uint32_t imm11 = hw2 & 0x7FF;
            uint32_t I1    = !(J1 ^ S);            // the inversion people forget 
            uint32_t I2    = !(J2 ^ S);
            uint32_t off   = (S << 24) | (I1 << 23) | (I2 << 22) | (imm10 << 12) | (imm11 << 1);
            in->op  = OP_BL;
            in->imm = sext(off, 25);
        }
        return;
    }

    // Common field extractions (not every encoding uses all of them).
    unsigned lo3  = hw & 7;            // bits 2..0   
    unsigned mid3 = (hw >> 3) & 7;     // bits 5..3   
    unsigned hi3  = (hw >> 6) & 7;     // bits 8..6   
    unsigned r8   = (hw >> 8) & 7;     // bits 10..8  
    unsigned imm5 = (hw >> 6) & 31;    // bits 10..6  
    unsigned imm8 = hw & 0xFF;

    switch (top5) {

    //shifts by immediate
    case 0x00:                                       // LSLS Rd, Rm, #imm5 
        in->rd = lo3; in->rm = mid3;
        if (imm5 == 0) { in->op = OP_MOVS_REG; }     // LSLS #0 is the encoding of MOVS Rd,Rm 
        else           { in->op = OP_LSLS_IMM; in->imm = imm5; }
        return;
    case 0x01:                                       // LSRS Rd, Rm, #imm5 (0 means 32) 
        in->op = OP_LSRS_IMM; in->rd = lo3; in->rm = mid3; in->imm = imm5 ? imm5 : 32;
        return;
    case 0x02:                                       // ASRS Rd, Rm, #imm5 (0 means 32) 
        in->op = OP_ASRS_IMM; in->rd = lo3; in->rm = mid3; in->imm = imm5 ? imm5 : 32;
        return;

    // add / subtract (register or 3-bit immediate) 
    case 0x03:
        in->rd = lo3; in->rn = mid3;
        switch ((hw >> 9) & 3) {
        case 0: in->op = OP_ADDS_REG;  in->rm  = hi3; break;
        case 1: in->op = OP_SUBS_REG;  in->rm  = hi3; break;
        case 2: in->op = OP_ADDS_IMM3; in->imm = hi3; break;
        case 3: in->op = OP_SUBS_IMM3; in->imm = hi3; break;
        }
        return;

    // 8-bit immediate forms
    case 0x04: in->op = OP_MOVS_IMM;  in->rd = r8;              in->imm = imm8; return;
    case 0x05: in->op = OP_CMP_IMM;   in->rn = r8;              in->imm = imm8; return;
    case 0x06: in->op = OP_ADDS_IMM8; in->rd = in->rn = r8;     in->imm = imm8; return;
    case 0x07: in->op = OP_SUBS_IMM8; in->rd = in->rn = r8;     in->imm = imm8; return;

    // data processing and special data 
    case 0x08:
        if ((hw & 0xFC00) == 0x4000) {                           // 010000 oooo: ALU on low registers 
            unsigned opc = (hw >> 6) & 0xF;
            in->rd = in->rn = lo3;                               // Rdn: destination and first operand 
            in->rm = mid3;
            switch (opc) {
            case 0x0: in->op = OP_ANDS;     break;
            case 0x1: in->op = OP_EORS;     break;
            case 0x2: in->op = OP_LSLS_REG; break;
            case 0x3: in->op = OP_LSRS_REG; break;
            case 0x4: in->op = OP_ASRS_REG; break;
            case 0x5: in->op = OP_ADCS;     break;
            case 0x6: in->op = OP_SBCS;     break;
            case 0x7: in->op = OP_RORS_REG; break;
            case 0x8: in->op = OP_TST;      break;
            case 0x9: in->op = OP_RSBS; in->rd = lo3; in->rn = mid3; break;   // RSBS Rd, Rn, #0 (NEGS) 
            case 0xA: in->op = OP_CMP_REG;  break;
            case 0xB: in->op = OP_CMN;      break;
            case 0xC: in->op = OP_ORRS;     break;
            case 0xD: in->op = OP_MULS;     break;                // MULS Rdn, Rm, Rdn 
            case 0xE: in->op = OP_BICS;     break;
            case 0xF: in->op = OP_MVNS;     in->rd = lo3; break;  // MVNS Rd, Rm 
            }
        } else {                                                  // 010001 oo: special data / branch exchange 
            unsigned rdn = lo3 | ((hw >> 4) & 8);                 // DN bit gives the 4th bit of Rdn 
            unsigned rm  = (hw >> 3) & 15;
            switch ((hw >> 8) & 3) {
            case 0: in->op = OP_ADD_HI; in->rd = in->rn = rdn; in->rm = rm; break;   // ADD Rdn, Rm (no flags) 
            case 1: in->op = OP_CMP_HI; in->rn = rdn; in->rm = rm; break;
            case 2:
                if (hw == 0x46C0) in->op = OP_NOP;                // mov r8, r8 is how the assembler writes NOP 
                else { in->op = OP_MOV_HI; in->rd = rdn; in->rm = rm; }                // MOV Rd, Rm (no flags) 
                break;
            case 3:
                if ((hw & 7) == 0) { in->op = (hw & 0x80) ? OP_BLX : OP_BX; in->rm = rm; }
                break;                                            // else UNDEFINED
            }
        }
        return;

    // LDR literal 
    case 0x09: in->op = OP_LDR_LIT; in->rd = r8; in->imm = imm8 << 2; return;

    // load/store, register offset 
    case 0x0A: case 0x0B: {
        static const Op tab[8] = { OP_STR_REG, OP_STRH_REG, OP_STRB_REG, OP_LDRSB_REG,
                                   OP_LDR_REG, OP_LDRH_REG, OP_LDRB_REG, OP_LDRSH_REG };
        in->op = tab[(hw >> 9) & 7]; in->rd = lo3; in->rn = mid3; in->rm = hi3;   /* rd = Rt */
        return;
    }

    // load/store, 5-bit immediate offset 
    case 0x0C: in->op = OP_STR_IMM;   in->rd = lo3; in->rn = mid3; in->imm = imm5 << 2; return;
    case 0x0D: in->op = OP_LDR_IMM;   in->rd = lo3; in->rn = mid3; in->imm = imm5 << 2; return;
    case 0x0E: in->op = OP_STRB_IMM;  in->rd = lo3; in->rn = mid3; in->imm = imm5;      return;
    case 0x0F: in->op = OP_LDRB_IMM;  in->rd = lo3; in->rn = mid3; in->imm = imm5;      return;
    case 0x10: in->op = OP_STRH_IMM;  in->rd = lo3; in->rn = mid3; in->imm = imm5 << 1; return;
    case 0x11: in->op = OP_LDRH_IMM;  in->rd = lo3; in->rn = mid3; in->imm = imm5 << 1; return;

    // sp-relative load/store, ADR, ADD Rd,sp,#imm 
    case 0x12: in->op = OP_STR_SP;    in->rd = r8; in->imm = imm8 << 2; return;
    case 0x13: in->op = OP_LDR_SP;    in->rd = r8; in->imm = imm8 << 2; return;
    case 0x14: in->op = OP_ADR;       in->rd = r8; in->imm = imm8 << 2; return;
    case 0x15: in->op = OP_ADD_RD_SP; in->rd = r8; in->imm = imm8 << 2; return;

    // miscellaneous 1011 xxxx 
    case 0x16: case 0x17:
        if ((hw & 0xFF00) == 0xB000) {                             // ADD/SUB sp, sp, #imm7*4 
            in->op  = (hw & 0x80) ? OP_SUB_SP_IMM : OP_ADD_SP_IMM;
            in->imm = (hw & 0x7F) << 2;
        } else if ((hw & 0xFF00) == 0xB200) {                      // SXTH SXTB UXTH UXTB 
            static const Op tab[4] = { OP_SXTH, OP_SXTB, OP_UXTH, OP_UXTB };
            in->op = tab[(hw >> 6) & 3]; in->rd = lo3; in->rm = mid3;
        } else if ((hw & 0xFE00) == 0xB400) {                      // PUSH {list[,lr]} 
            in->op = OP_PUSH; in->list = (hw & 0xFF) | ((hw & 0x100) ? (1u << 14) : 0);
        } else if ((hw & 0xFE00) == 0xBC00) {                      // POP {list[,pc]} 
            in->op = OP_POP;  in->list = (hw & 0xFF) | ((hw & 0x100) ? (1u << 15) : 0);
        } else if ((hw & 0xFF00) == 0xBA00) {                      // REV, REV16, REVSH 
            unsigned k = (hw >> 6) & 3;
            in->rd = lo3; in->rm = mid3;
            if (k == 0) in->op = OP_REV;
            else if (ext_rev16_revsh && k == 1) in->op = OP_REV16;   // BONUS: only with --ext-rev16-revsh
            else if (ext_rev16_revsh && k == 3) in->op = OP_REVSH;
        } else if (hw == 0xBF00) {
            in->op = OP_NOP;                                       // NOP; YIELD/WFE/WFI/SEV stay undefined 
        }
        return;

    // LDM / STM 
    case 0x18: in->op = OP_STM; in->rn = r8; in->list = imm8; return;
    case 0x19: in->op = OP_LDM; in->rn = r8; in->list = imm8; return;

    // conditional branch / SVC
    case 0x1A: case 0x1B: {
        unsigned cond = (hw >> 8) & 0xF;
        if (cond == 0xE) return;                                   // permanently undefined
        if (cond == 0xF) { in->op = OP_SVC; in->imm = imm8; return; }
        in->op = OP_BCOND; in->cond = cond; in->imm = sext(imm8, 8) * 2;
        return;
    }

    // unconditional branch
    case 0x1C: in->op = OP_B; in->imm = sext(hw & 0x7FF, 11) * 2; return;
    }
}
