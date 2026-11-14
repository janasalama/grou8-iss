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

// Is this address inside RAM? Subtracting first means one comparison is enough.
int mem_is_ram(uint32_t a) { return a - RAM_BASE < RAM_SIZE; }
// Is it inside ROM or RAM? Anything else is unmapped.
int mem_mapped(uint32_t a) { return a - ROM_BASE < ROM_SIZE || mem_is_ram(a); }

// Gives back a pointer to the byte at this address, or NULL if nothing lives there.
uint8_t *mem_ptr(uint32_t a)
{
    if (a - ROM_BASE < ROM_SIZE) return &rom[a - ROM_BASE];
    if (a - RAM_BASE < RAM_SIZE) return &ram[a - RAM_BASE];
    return NULL;
}

// Fetch the 16 bits of an instruction. This is not a data access, so it costs no extra cycle.
uint16_t fetch16(uint32_t addr)
{
    uint8_t *p = mem_ptr(addr);
    if (!p) fault(F_BUS, addr);   // report the address we tried to fetch from
    return (uint16_t)(p[0] | (p[1] << 8));
}


