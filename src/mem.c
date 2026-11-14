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



// Read 1, 2 or 4 bytes from memory.
uint32_t data_read(uint32_t addr, int size)
{
    // A word must sit on a multiple of 4 and a halfword on a multiple of 2.
    // We check this first, before we even look at whether the address exists.
    if (addr & (uint32_t)(size - 1)) fault(F_UNALIGNED, cur_pc);
    uint8_t *p = mem_ptr(addr);
    if (!p) fault(F_BUS, cur_pc);
    step_cycles++;   // every data access costs one cycle
    uint32_t v = 0;
    // Little-endian: the lowest address holds the lowest byte, so we build the value from the top byte down.
    for (int i = size - 1; i >= 0; i--) v = (v << 8) | p[i];
    return v;
}

// Write 1, 2 or 4 bytes to memory.
void data_write(uint32_t addr, uint32_t v, int size)
{
    if (addr & (uint32_t)(size - 1)) fault(F_UNALIGNED, cur_pc);
    if (!mem_is_ram(addr)) fault(F_BUS, cur_pc);   // unmapped addresses and ROM both fault
    step_cycles++;
    // Store the lowest byte first (little-endian).
    for (int i = 0; i < size; i++) ram[addr - RAM_BASE + i] = (uint8_t)(v >> (8 * i));
    if (nwrites < MAX_WRITES) {   // write it down for the trace
        uint32_t mask = size == 4 ? 0xFFFFFFFFu : (1u << (8 * size)) - 1;
        writes[nwrites++] = (MemWrite){ addr, v & mask, size };
    }
}

