/* exc.c -- BONUS (exceptions): SysTick and the M0 exception model, only with --ext-exc.
 *
 * What it models (our own reading of ARMv6-M; the core handout has NO exception model):
 *   - SysTick registers at 0xE000E010 (CSR), 0xE000E014 (RVR), 0xE000E018 (CVR), word access.
 *   - The counter counts down once per CPU cycle (our cycle model). When it reaches 0 it sets
 *     COUNTFLAG and, if TICKINT is set, pends the SysTick exception (number 15).
 *   - Exception entry (before the next instruction): stack r0-r3, r12, lr, the return address and
 *     xPSR (8 words, lowest address = r0); sp is 8-byte aligned; lr = 0xFFFFFFF9 (EXC_RETURN);
 *     pc = vector table word 15 (address 0x3C).
 *   - Exception return: a BX or POP {pc} to 0xFFFFFFF9 unstacks the frame and restores flags.
 * Assumptions we chose (documented in the report): entry costs 16 cycles and return 16 cycles,
 * no priorities (SysTick is the only exception), no PRIMASK (CPSID/CPSIE stay UNDEFINED), VTOR = 0.
 * Without --ext-exc nothing here runs and accesses to 0xE000E0xx are BUS faults as in the handout.
 */
#include "iss.h"

#define SYST_CSR 0xE000E010u
#define SYST_RVR 0xE000E014u
#define SYST_CVR 0xE000E018u
#define EXC_RETURN 0xFFFFFFF9u
#define EXC_CYCLES 16

int ext_exc;                      /* set by --ext-exc */
static int in_handler;            /* 1 while the SysTick handler runs */
static int pending;               /* SysTick exception is pending */
static uint32_t csr, rvr, cvr;    /* csr bit0 ENABLE, bit1 TICKINT, bit16 COUNTFLAG */

int exc_is_systick_reg(uint32_t a) { return a == SYST_CSR || a == SYST_RVR || a == SYST_CVR; }

uint32_t exc_reg_read(uint32_t a)
{
    if (a == SYST_CSR) { uint32_t v = csr | 4u; csr &= ~(1u << 16); return v; }   /* reading clears COUNTFLAG */
    if (a == SYST_RVR) return rvr;
    return cvr;
}

void exc_reg_write(uint32_t a, uint32_t v)
{
    if (a == SYST_CSR) csr = (v & 3u) | (csr & (1u << 16));     /* only ENABLE and TICKINT are writable */
    else if (a == SYST_RVR) rvr = v & 0xFFFFFFu;
    else { cvr = 0; csr &= ~(1u << 16); }                      /* any write to CVR clears it and COUNTFLAG */
}

/* Called after every instruction with the cycles it took. */
void exc_tick(int n)
{
    if (!(csr & 1u)) return;
    for (int i = 0; i < n; i++) {
        if (cvr == 0) cvr = rvr;                      /* reload on the clock after reaching 0 */
        else if (--cvr == 0) { csr |= 1u << 16; if (csr & 2u) pending = 1; }
    }
}

static void stack_word(uint32_t addr, uint32_t v)
{
    if (!mem_is_ram(addr) || (addr & 3)) fault(F_BUS, r[15]);
    for (int i = 0; i < 4; i++) ram[addr - RAM_BASE + i] = (uint8_t)(v >> (8 * i));
}
static uint32_t read_word(uint32_t addr, uint32_t at_pc)   /* ROM or RAM, for the vector table and the frame */
{
    uint8_t *p = mem_ptr(addr);
    if (!p || (addr & 3)) fault(F_BUS, at_pc);
    return (uint32_t)(p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24));
}

/* Called at the start of step(): take the SysTick exception if one is pending. */
void exc_check_entry(void)
{
    if (!pending || in_handler) return;
    pending = 0;
    uint32_t pc_ret = r[15];                                  /* where the interrupted program continues */
    uint32_t align = (r[13] >> 2) & 1u;                       /* remember if sp had to be re-aligned */
    uint32_t frame = (r[13] - 0x20u) & ~4u;                   /* 8 words, 8-byte aligned */
    uint32_t xpsr = ((uint32_t)N << 31) | ((uint32_t)Z << 30) | ((uint32_t)C << 29) | ((uint32_t)V << 28) | (align << 9) | (1u << 24);
    uint32_t vals[8] = { r[0], r[1], r[2], r[3], r[12], r[14], pc_ret, xpsr };
    for (int i = 0; i < 8; i++) stack_word(frame + 4u * (uint32_t)i, vals[i]);
    uint32_t handler = read_word(15u * 4u, pc_ret);           /* vector table entry 15 = SysTick */
    if (!(handler & 1u)) fault(F_INVSTATE, pc_ret);           /* the handler address must have bit 0 set */
    r[13] = frame;
    r[14] = EXC_RETURN;
    r[15] = handler & ~1u;
    in_handler = 1;
    cycles += EXC_CYCLES;
}

/* Called by BX / POP {pc}: if the target is EXC_RETURN inside the handler, unstack and return. */
int exc_try_return(uint32_t target, uint32_t *next)
{
    if (!in_handler || target != EXC_RETURN) return 0;
    uint32_t frame = r[13];
    r[0] = read_word(frame, cur_pc);        r[1] = read_word(frame + 4, cur_pc);
    r[2] = read_word(frame + 8, cur_pc);    r[3] = read_word(frame + 12, cur_pc);
    r[12] = read_word(frame + 16, cur_pc);  r[14] = read_word(frame + 20, cur_pc);
    uint32_t pc_ret = read_word(frame + 24, cur_pc);
    uint32_t xpsr = read_word(frame + 28, cur_pc);
    N = (xpsr >> 31) & 1; Z = (xpsr >> 30) & 1; C = (xpsr >> 29) & 1; V = (xpsr >> 28) & 1;
    r[13] = frame + 0x20u + (((xpsr >> 9) & 1u) ? 4u : 0u);
    *next = pc_ret & ~1u;
    in_handler = 0;
    step_cycles += EXC_CYCLES;
    return 1;
}
