/* iss.h -- shared declarations for the Cortex-M0 instruction set simulator.
 *
 * File map (who owns what, see CONTRIBUTIONS.md):
 *   decode.c  : turns a 16/32-bit encoding into an Insn (shared by run + disasm)   [Member A]
 *   disasm.c  : turns an Insn into objdump-style text                              [Member A]
 *   execmem.c : loads, stores, LDM/STM, PUSH/POP                                   [Member A]
 *   exec.c    : step(): arithmetic, logic, shifts, flags, branches, BL/BX/BLX      [Member B]
 *   mem.c     : memory map, faults, the dump loader                                [Member C]
 *   svc.c     : SVC services (console, READ/WRITE, counters, dumps)                [Member C]
 *   trace.c   : the instruction trace                                              [Member C]
 *   main.c    : command line, reset, the run loop                                  [Member C]
 */
#ifndef ISS_H
#define ISS_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ memory map */
#define ROM_BASE  0x00000000u
#define ROM_SIZE  (1u << 20)               /* 1 MB   : read + execute        */
#define RAM_BASE  0x20000000u
#define RAM_SIZE  (256u << 10)             /* 256 KB : read + write + execute */

#define DEFAULT_MAX_INSTR 100000000ull
#define DEFAULT_SEED      2463534242u

/* ------------------------------------------------------------------ faults */
typedef enum { F_UNDEFINED, F_UNALIGNED, F_BUS, F_INVSTATE } FaultKind;

/* Print "FAULT <kind> at pc=0x........" to stderr and exit(255). */
void fault(FaultKind kind, uint32_t pc) __attribute__((noreturn));

/* ------------------------------------------------------------------ CPU state */
extern uint32_t r[16];            /* r[13]=sp, r[14]=lr, r[15]=address of the instruction now executing */
extern int      N, Z, C, V;       /* the four APSR flags, each 0 or 1 */
extern uint64_t instret;          /* instructions retired so far */
extern uint64_t cycles;           /* cycles so far (course cycle model) */
extern uint32_t cur_pc;           /* address of the instruction being executed (used by fault reports) */
extern int      cpu_m0plus;       /* 0 = Cortex-M0 timing, 1 = Cortex-M0+ timing */
extern int      ext_rev16_revsh;  /* 0 = REV16/REVSH raise UNDEFINED (the course rule) */

/* ------------------------------------------------------------------ memory (mem.c) */
extern uint8_t  rom[ROM_SIZE], ram[RAM_SIZE];
extern uint32_t text_lo, text_hi;           /* address range of the dump's .text section [lo, hi) */
extern int      have_text;                  /* 1 if the dump had a .text section */

int      mem_mapped(uint32_t addr);          /* 1 if addr is inside ROM or RAM */
int      mem_is_ram(uint32_t addr);          /* 1 if addr is inside RAM */
uint8_t *mem_ptr(uint32_t addr);             /* pointer to the byte at addr or NULL */
uint16_t fetch16(uint32_t addr);             /* instruction fetch (BUS fault at addr if unmapped) */
uint32_t data_read(uint32_t addr, int size); /* load; faults UNALIGNED / BUS; costs 1 cycle */
void     data_write(uint32_t addr, uint32_t v, int size); /* store; logs for the trace; costs 1 cycle */
int      load_dump(const char *path);        /* 0 on success, nonzero on a load error */
int      load_bin(const char *path);         /* raw binary placed at address 0 */

/* The memory writes made by the instruction now executing (for the trace). */
#define MAX_WRITES 16
typedef struct { uint32_t addr, value; int size; } MemWrite;
extern MemWrite writes[MAX_WRITES];
extern int      nwrites;
extern int      step_cycles;                 /* cycles of the instruction now executing */

/* ------------------------------------------------------------------ decoder (decode.c) */
typedef enum {
    OP_UNDEFINED = 0,
    /* move */
    OP_MOVS_IMM, OP_MOVS_REG, OP_MOV_HI, OP_MVNS,
    /* add / sub / carry / negate / multiply */
    OP_ADDS_REG, OP_ADDS_IMM3, OP_ADDS_IMM8, OP_ADD_HI,
    OP_ADD_RD_SP, OP_ADD_SP_IMM, OP_SUB_SP_IMM, OP_ADR,
    OP_SUBS_REG, OP_SUBS_IMM3, OP_SUBS_IMM8,
    OP_ADCS, OP_SBCS, OP_RSBS, OP_MULS,
    /* logic */
    OP_ANDS, OP_ORRS, OP_EORS, OP_BICS, OP_TST,
    /* shifts */
    OP_LSLS_IMM, OP_LSRS_IMM, OP_ASRS_IMM, OP_LSLS_REG, OP_LSRS_REG, OP_ASRS_REG, OP_RORS_REG,
    /* compare */
    OP_CMP_IMM, OP_CMP_REG, OP_CMP_HI, OP_CMN,
    /* extend / reverse */
    OP_SXTB, OP_SXTH, OP_UXTB, OP_UXTH, OP_REV, OP_REV16, OP_REVSH,
    /* loads */
    OP_LDR_IMM, OP_LDR_REG, OP_LDR_SP, OP_LDR_LIT,
    OP_LDRB_IMM, OP_LDRB_REG, OP_LDRH_IMM, OP_LDRH_REG, OP_LDRSB_REG, OP_LDRSH_REG,
    /* stores */
    OP_STR_IMM, OP_STR_REG, OP_STR_SP,
    OP_STRB_IMM, OP_STRB_REG, OP_STRH_IMM, OP_STRH_REG,
    /* multiple */
    OP_LDM, OP_STM, OP_PUSH, OP_POP,
    /* control */
    OP_B, OP_BCOND, OP_BL, OP_BX, OP_BLX,
    /* system */
    OP_SVC, OP_NOP
} Op;

typedef struct {
    Op       op;
    uint8_t  rd, rn, rm;     /* register numbers used by this encoding (0..15) */
    uint8_t  cond;           /* condition code 0..13 for OP_BCOND */
    uint8_t  size;           /* 2 or 4 bytes */
    uint16_t list;           /* register list for LDM/STM/PUSH/POP (bit 14 = lr, bit 15 = pc) */
    int32_t  imm;            /* immediate or branch offset, already scaled to bytes */
    uint16_t hw1, hw2;       /* the raw encoding (hw2 only for BL) */
} Insn;

int  is_wide(uint16_t hw1);                              /* 1 if hw1 starts a 32-bit instruction */
void decode_hw(uint16_t hw1, uint16_t hw2, Insn *in);    /* pure decode, never faults */

/* ------------------------------------------------------------------ disassembler (disasm.c) */
void format_insn(const Insn *in, uint32_t pc, char *buf, size_t n);
int  run_disasm(void);                                   /* the --disasm listing; returns exit status */

/* ------------------------------------------------------------------ executor (exec.c, execmem.c) */
void step(void);                                         /* execute one instruction */
void exec_mem(const Insn *in, uint32_t *next);           /* loads, stores, multiples (execmem.c) */
void branch_to(uint32_t target, uint32_t *next);          /* plain branch: bit 0 of target ignored */
void write_reg(int i, uint32_t v);                       /* write r0..r12/sp/lr (sp is aligned) */
uint32_t read_reg(int i);                                /* r15 reads as current address + 4 */
void write_pc_bx(uint32_t target, uint32_t *next);       /* BX-style write: bit 0 must be 1, else INVSTATE */
extern int branch_taken;                                 /* set when the instruction changed the pc */

/* ------------------------------------------------------------------ services (svc.c) */
void do_svc(uint32_t n);
extern int  exit_requested;
extern int  exit_status;
extern int  trace_enabled;                               /* TRACE_ON / TRACE_OFF state */
extern uint32_t rand_state;

/* ------------------------------------------------------------------ trace (trace.c) */
extern FILE *trace_file;
void trace_begin(void);                                  /* snapshot registers before an instruction */
void trace_emit(const Insn *in, uint32_t pc);            /* write the line for the instruction just run */

#endif
