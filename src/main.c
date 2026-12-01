#include "iss.h"

// Turns text into a number. Returns 0 if the whole text was a number, 1 if not.
static int parse_u64(const char *s, uint64_t *out)
{
    char *end;
    if (!*s) return 1;   // empty text is not a number
    *out = strtoull(s, &end, 0);
    return *end != 0;   // leftover characters after the number, like "12x", are an error
}

int main(int argc, char **argv)
{
    int disasm = 0;   // 1 if --disasm was given
    const char *trace_path = NULL, *prog = NULL;
    uint64_t max_instr = DEFAULT_MAX_INSTR, seed = DEFAULT_SEED;   // seed = starting value for RAND

    // Go through the arguments one by one.
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (!strcmp(a, "--disasm")) disasm = 1;
        else if (!strcmp(a, "--trace") && i + 1 < argc) trace_path = argv[++i];   // the next argument is the file name
        else if (!strcmp(a, "--max-instr") && i + 1 < argc) {
            if (parse_u64(argv[++i], &max_instr)) { fprintf(stderr, "bad --max-instr\n"); return 253; }
        } else if (!strcmp(a, "--seed") && i + 1 < argc) {   // starting state of the RAND service
            if (parse_u64(argv[++i], &seed)) { fprintf(stderr, "bad --seed\n"); return 253; }
        } else if (!strcmp(a, "--cpu") && i + 1 < argc) {   // m0 or m0plus: only the branch timing differs
            const char *c = argv[++i];
            if (!strcmp(c, "m0")) cpu_m0plus = 0;
            else if (!strcmp(c, "m0plus")) cpu_m0plus = 1;
            else { fprintf(stderr, "--cpu must be m0 or m0plus\n"); return 253; }
        } else if (!strcmp(a, "--ext-rev16-revsh")) ext_rev16_revsh = 1;   // BONUS: REV16 and REVSH
        else if (!strcmp(a, "--ext-exc")) ext_exc = 1;                     // BONUS: SysTick + exception model
        else if (a[0] == '-' && a[1] == '-') { fprintf(stderr, "unknown option %s\n", a); return 253; }
        else prog = a;   // anything else is the program file
    }
    if (!prog) { fprintf(stderr, "usage: iss [--disasm] [--trace FILE] [--max-instr N] [--seed N] [--cpu m0|m0plus] PROGRAM\n"); return 253; }

    if (load_dump(prog)) return 253;   // 253 means the program could not be loaded

    if (disasm) return run_disasm();   // --disasm prints the listing and stops here

    rand_state = (uint32_t)seed;   // RAND starts here
    if (rand_state == 0) rand_state = DEFAULT_SEED;   // xorshift would stay at 0 forever

    // Open the trace file only if --trace was given.
    if (trace_path) {
        trace_file = fopen(trace_path, "w");
        if (!trace_file) { perror(trace_path); return 253; }
    }

    // Reset: read the starting sp and pc from the first two words in ROM (little-endian).
    uint32_t sp0 = (uint32_t)(rom[0] | rom[1] << 8 | rom[2] << 16 | (uint32_t)rom[3] << 24);
    uint32_t pc0 = (uint32_t)(rom[4] | rom[5] << 8 | rom[6] << 16 | (uint32_t)rom[7] << 24);
    r[13] = sp0 & ~3u;   // sp is always a multiple of 4
    r[14] = 0xFFFFFFFFu;   // lr starts as all ones (the public tests expect this)
    r[15] = pc0 & ~1u;   // bit 0 only marks Thumb mode, it is not part of the address
    if (!(pc0 & 1)) fault(F_INVSTATE, r[15]);   // bit 0 clear would mean ARM mode, which does not exist here

    // The main loop: run one instruction at a time until the program calls EXIT.
    while (!exit_requested) {
        if (instret >= max_instr) {   // safety stop for programs that never end
            fprintf(stderr, "LIMIT at pc=0x%08x\n", r[15]);
            if (trace_file) fclose(trace_file);
            fflush(stdout);
            return 254;
        }
        step();
    }
    if (trace_file) fclose(trace_file);
    fflush(stdout);
    return exit_status;
}

