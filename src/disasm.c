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

void format_insn(const Insn *in, uint32_t pc, char *buf, size_t n)
{
    const char *rd = regname(in->rd), *rn = regname(in->rn), *rm = regname(in->rm);
    int32_t imm = in->imm;
    char list[96];

    switch (in->op) {
    case OP_MOVS_IMM:  snprintf(buf, n, "movs %s, #%d", rd, imm); break;
    case OP_MOVS_REG:  snprintf(buf, n, "movs %s, %s", rd, rm); break;
    case OP_MOV_HI:    snprintf(buf, n, "mov %s, %s", rd, rm); break;
    case OP_MVNS:      snprintf(buf, n, "mvns %s, %s", rd, rm); break;

    case OP_ADDS_REG:  snprintf(buf, n, "adds %s, %s, %s", rd, rn, rm); break;
    case OP_ADDS_IMM3: snprintf(buf, n, "adds %s, %s, #%d", rd, rn, imm); break;
    case OP_ADDS_IMM8: snprintf(buf, n, "adds %s, #%d", rd, imm); break;
    case OP_ADD_HI:    snprintf(buf, n, "add %s, %s", rd, rm); break;
    case OP_ADD_RD_SP: snprintf(buf, n, "add %s, sp, #%d", rd, imm); break;
    case OP_ADD_SP_IMM:snprintf(buf, n, "add sp, #%d", imm); break;
    case OP_SUB_SP_IMM:snprintf(buf, n, "sub sp, #%d", imm); break;
    case OP_ADR:       snprintf(buf, n, "add %s, pc, #%d", rd, imm); break;   // objdump's spelling of ADR
    case OP_SUBS_REG:  snprintf(buf, n, "subs %s, %s, %s", rd, rn, rm); break;
    case OP_SUBS_IMM3: snprintf(buf, n, "subs %s, %s, #%d", rd, rn, imm); break;
    case OP_SUBS_IMM8: snprintf(buf, n, "subs %s, #%d", rd, imm); break;
    case OP_ADCS:      snprintf(buf, n, "adcs %s, %s", rd, rm); break;
    case OP_SBCS:      snprintf(buf, n, "sbcs %s, %s", rd, rm); break;
    case OP_RSBS:      snprintf(buf, n, "negs %s, %s", rd, rn); break;       // RSBS Rd, Rn, #0 is NEGS
    case OP_MULS:      snprintf(buf, n, "muls %s, %s", rd, rm); break;

    case OP_ANDS:      snprintf(buf, n, "ands %s, %s", rd, rm); break;
    case OP_ORRS:      snprintf(buf, n, "orrs %s, %s", rd, rm); break;
    case OP_EORS:      snprintf(buf, n, "eors %s, %s", rd, rm); break;
    case OP_BICS:      snprintf(buf, n, "bics %s, %s", rd, rm); break;
    case OP_TST:       snprintf(buf, n, "tst %s, %s", rn, rm); break;

    case OP_LSLS_IMM:  snprintf(buf, n, "lsls %s, %s, #%d", rd, rm, imm); break;
    case OP_LSRS_IMM:  snprintf(buf, n, "lsrs %s, %s, #%d", rd, rm, imm); break;
    case OP_ASRS_IMM:  snprintf(buf, n, "asrs %s, %s, #%d", rd, rm, imm); break;
    case OP_LSLS_REG:  snprintf(buf, n, "lsls %s, %s", rd, rm); break;
    case OP_LSRS_REG:  snprintf(buf, n, "lsrs %s, %s", rd, rm); break;
    case OP_ASRS_REG:  snprintf(buf, n, "asrs %s, %s", rd, rm); break;
    case OP_RORS_REG:  snprintf(buf, n, "rors %s, %s", rd, rm); break;

    case OP_CMP_IMM:   snprintf(buf, n, "cmp %s, #%d", rn, imm); break;
    case OP_CMP_REG:
    case OP_CMP_HI:    snprintf(buf, n, "cmp %s, %s", rn, rm); break;
    case OP_CMN:       snprintf(buf, n, "cmn %s, %s", rn, rm); break;

    case OP_SXTB:      snprintf(buf, n, "sxtb %s, %s", rd, rm); break;
    case OP_SXTH:      snprintf(buf, n, "sxth %s, %s", rd, rm); break;
    case OP_UXTB:      snprintf(buf, n, "uxtb %s, %s", rd, rm); break;
    case OP_UXTH:      snprintf(buf, n, "uxth %s, %s", rd, rm); break;
    case OP_REV:       snprintf(buf, n, "rev %s, %s", rd, rm); break;
    case OP_REV16:     snprintf(buf, n, "rev16 %s, %s", rd, rm); break;
    case OP_REVSH:     snprintf(buf, n, "revsh %s, %s", rd, rm); break;

    case OP_LDR_IMM:   snprintf(buf, n, "ldr %s, [%s, #%d]", rd, rn, imm); break;
    case OP_LDR_REG:   snprintf(buf, n, "ldr %s, [%s, %s]", rd, rn, rm); break;
    case OP_LDR_SP:    if (imm) snprintf(buf, n, "ldr %s, [sp, #%d]", rd, imm); else snprintf(buf, n, "ldr %s, [sp]", rd); break;
    case OP_LDR_LIT:   snprintf(buf, n, "ldr %s, [pc, #%d]", rd, imm); break;
    case OP_LDRB_IMM:  snprintf(buf, n, "ldrb %s, [%s, #%d]", rd, rn, imm); break;
    case OP_LDRB_REG:  snprintf(buf, n, "ldrb %s, [%s, %s]", rd, rn, rm); break;
    case OP_LDRH_IMM:  snprintf(buf, n, "ldrh %s, [%s, #%d]", rd, rn, imm); break;
    case OP_LDRH_REG:  snprintf(buf, n, "ldrh %s, [%s, %s]", rd, rn, rm); break;
    case OP_LDRSB_REG: snprintf(buf, n, "ldrsb %s, [%s, %s]", rd, rn, rm); break;
    case OP_LDRSH_REG: snprintf(buf, n, "ldrsh %s, [%s, %s]", rd, rn, rm); break;

    case OP_STR_IMM:   snprintf(buf, n, "str %s, [%s, #%d]", rd, rn, imm); break;
    case OP_STR_REG:   snprintf(buf, n, "str %s, [%s, %s]", rd, rn, rm); break;
    case OP_STR_SP:    if (imm) snprintf(buf, n, "str %s, [sp, #%d]", rd, imm); else snprintf(buf, n, "str %s, [sp]", rd); break;
    case OP_STRB_IMM:  snprintf(buf, n, "strb %s, [%s, #%d]", rd, rn, imm); break;
    case OP_STRB_REG:  snprintf(buf, n, "strb %s, [%s, %s]", rd, rn, rm); break;
    case OP_STRH_IMM:  snprintf(buf, n, "strh %s, [%s, #%d]", rd, rn, imm); break;
    case OP_STRH_REG:  snprintf(buf, n, "strh %s, [%s, %s]", rd, rn, rm); break;

    case OP_LDM:
        reglist(list, sizeof list, in->list);
        snprintf(buf, n, "ldmia %s%s, %s", rn, (in->list & (1u << in->rn)) ? "" : "!", list); break;
    case OP_STM:
        reglist(list, sizeof list, in->list);
        snprintf(buf, n, "stmia %s!, %s", rn, list); break;
    case OP_PUSH: case OP_POP:
        reglist(list, sizeof list, in->list);
        snprintf(buf, n, "%s %s", in->op == OP_PUSH ? "push" : "pop", list); break;

    case OP_B:      snprintf(buf, n, "b %x", pc + 4 + (uint32_t)imm); break;
    case OP_BCOND:  snprintf(buf, n, "b%s %x", condname(in->cond), pc + 4 + (uint32_t)imm); break;
    case OP_BL:     snprintf(buf, n, "bl %x", pc + 4 + (uint32_t)imm); break;
    case OP_BX:     snprintf(buf, n, "bx %s", rm); break;
    case OP_BLX:    snprintf(buf, n, "blx %s", rm); break;

    case OP_SVC:    snprintf(buf, n, "svc %d", imm); break;
    case OP_NOP:    snprintf(buf, n, "nop"); break;

    default:
        if (in->size == 4) snprintf(buf, n, "udf.w #0x%04x%04x", in->hw1, in->hw2);
        else               snprintf(buf, n, ".short 0x%04x", in->hw1);
    }
}

// the listing

/* Literal pools sit inside .text. If we decoded their bytes as instructions we could
 * swallow a following real instruction (a 32-bit "BL-looking" word). So first we find
 * every word that an LDR-literal reads and print those as .word. */
int run_disasm(void)
{
    if (!have_text) { fprintf(stderr, "no .text section in the dump\n"); return 253; }
    static uint8_t is_data[ROM_SIZE / 2 + 1];      // one flag per halfword of ROM

    for (uint32_t a = text_lo; a + 1 < text_hi; ) {          // pass 1: find literal targets
        uint16_t hw = fetch16(a), hw2 = (a + 3 < text_hi) ? fetch16(a + 2) : 0;
        Insn in;
        decode_hw(hw, hw2, &in);
        if (in.op == OP_LDR_LIT) {
            uint32_t t = ((a + 4) & ~3u) + (uint32_t)in.imm;
            if (t + 3 < ROM_SIZE) { is_data[t / 2] = is_data[t / 2 + 1] = 1; }
        }
        a += (in.size == 4 && in.op == OP_BL) ? 4 : 2;
    }

    for (uint32_t a = text_lo; a < text_hi; ) {              // pass 2: print 
        if (a + 1 >= text_hi) {                              // a stray odd byte
            printf("%08x: %02x               .byte 0x%02x\n", a, *mem_ptr(a), *mem_ptr(a));
            break;
        }
        if (is_data[a / 2] && a % 4 == 0 && a + 3 < text_hi) {
            uint32_t w = fetch16(a) | ((uint32_t)fetch16(a + 2) << 16);
            printf("%08x: %08x         .word 0x%08x\n", a, w, w);
            a += 4;
            continue;
        }
        uint16_t hw = fetch16(a), hw2 = (a + 3 < text_hi) ? fetch16(a + 2) : 0;
        Insn in;
        decode_hw(hw, hw2, &in);
        char text[128];
        format_insn(&in, a, text, sizeof text);
        if (in.size == 4 && in.op == OP_BL) {
            printf("%08x: %04x%04x     %s\n", a, hw, hw2, text);
            a += 4;
        } else {
            printf("%08x: %04x         %s\n", a, hw, text);
            a += 2;
        }
    }
    return 0;
}
