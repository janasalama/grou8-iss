


// With --trace FILE we write one line for every instruction that runs:
//
//   <pc> <encoding> <changes> NZCV=<flags> ; <disassembly>
//
//   pc     the instruction's address, 8 lowercase hex digits
//   encoding 4 hex digits, or 8 for BL (first halfword first)
//   changes the registers whose value changed, in the order r0 to r12, sp, lr,
//     written like r4=0000000a (pc is left out, the next line shows it);
//            then every memory write in address order, written like [address]=value
//               with 8, 4 or 2 hex digits for a word, halfword or byte
//   NZCV=   the four flags as four binary digits, always printed

//
// How we know what changed: we copy the registers before the instruction runs
// (trace_begin) and compare them with the registers after it (trace_emit).
#include "iss.h"

FILE *trace_file;   // NULL when --trace was not given
static uint32_t snap[16];   // the registers before the instruction

// Call this just before an instruction runs: remember all 16 registers.
void trace_begin(void) { memcpy(snap, r, sizeof snap); }

// Call this just after an instruction ran: write its line.
void trace_emit(const Insn *in, uint32_t pc)
{
    FILE *f = trace_file;

    // The address, then the raw encoding.
    fprintf(f, "%08x ", pc);
    if (in->size == 4) fprintf(f, "%04x%04x", in->hw1, in->hw2);   // BL: both halves
    else               fprintf(f, "%04x", in->hw1);

    // Registers that changed. We stop at 14 (lr), so pc is never listed.
    for (int i = 0; i <= 14; i++) {
        if (snap[i] == r[i]) continue;   // unchanged, so say nothing
        if (i <= 12)      fprintf(f, " r%d=%08x", i, r[i]);
        else if (i == 13) fprintf(f, " sp=%08x", r[i]);
        else              fprintf(f, " lr=%08x", r[i]);
    }

    // Memory writes, sorted by address. There are only a few, so a simple
    // insertion sort is enough.
    MemWrite w[MAX_WRITES];
    int n = nwrites;
    for (int i = 0; i < n; i++) {
        int j = i;
        w[i] = writes[i];
        while (j > 0 && w[j - 1].addr > w[j].addr) {   // move it back until it is in order
            MemWrite t = w[j]; w[j] = w[j - 1]; w[j - 1] = t;
            j--;
        }
    }
    for (int i = 0; i < n; i++)
        fprintf(f, " [%08x]=%0*x", w[i].addr, w[i].size * 2, w[i].value);   // 2 hex digits per byte written

    // The flags, then the disassembly as a comment.
    char text[128];
    format_insn(in, pc, text, sizeof text);
    fprintf(f, " NZCV=%d%d%d%d ; %s\n", N, Z, C, V, text);
}

