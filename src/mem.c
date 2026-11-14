#include "iss.h"

// The two memory areas: ROM holds the program, RAM holds data and the stack.
uint8_t rom[ROM_SIZE], ram[RAM_SIZE];
// Where the .text section starts and ends (the disassembler needs this range).
uint32_t text_lo, text_hi;
int      have_text;

// Every memory write the current instruction makes, so the trace can list them.
MemWrite writes[MAX_WRITES];
int      nwrites;
int      step_cycles;

void fault(FaultKind kind, uint32_t pc)
{
    static const char *names[] = { "UNDEFINED", "UNALIGNED", "BUS", "INVSTATE" };
    fprintf(stderr, "FAULT %s at pc=0x%08x\n", names[kind], pc);
    exit(255);   // exit() also flushes stdout and the trace file for us
}
