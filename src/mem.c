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
    if (ext_exc && size == 4 && exc_is_systick_reg(addr)) { step_cycles++; return exc_reg_read(addr); }   // BONUS: SysTick registers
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
    if (ext_exc && size == 4 && exc_is_systick_reg(addr)) { step_cycles++; exc_reg_write(addr, v); return; }   // BONUS: SysTick registers
    if (!mem_is_ram(addr)) fault(F_BUS, cur_pc);   // unmapped addresses and ROM both fault
    step_cycles++;
    // Store the lowest byte first (little-endian).
    for (int i = 0; i < size; i++) ram[addr - RAM_BASE + i] = (uint8_t)(v >> (8 * i));
    if (nwrites < MAX_WRITES) {   // write it down for the trace
        uint32_t mask = size == 4 ? 0xFFFFFFFFu : (1u << (8 * size)) - 1;
        writes[nwrites++] = (MemWrite){ addr, v & mask, size };
    }
}

//loader 
// Turn one hex character into its value (0 to 15), or -1 if it is not a hex digit.
static int hexval(int c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// Loads a program from a `readelf -x` dump file.
// A section starts with a line like
//      Hex dump of section '.text':
// and each data line looks like
//      0x00000100 094811df 0a2000f0 03f812df 002000df .H... ....... ..
// That is an address, then up to four groups of bytes written as hex pairs with
// no spaces between them, then a column of ASCII characters that we ignore.
// The 35 characters after the address are the hex groups. We never read past
// them, because the ASCII column could accidentally look like hex.
int load_dump(const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) { perror(path); return 1; }
    char line[1024];
    int in_text = 0;   // are we inside the .text section right now?
    while (fgets(line, sizeof line, f)) {
        char *s = line;
        while (*s == ' ' || *s == '\t') s++;   // skip leading spaces

        // A new section starts here: remember whether it is .text.
        if (strncmp(s, "Hex dump of section", 19) == 0) {
            char *q = strchr(s, '\'');
            in_text = (q && strncmp(q, "'.text'", 7) == 0);
            continue;
        }
        if (strncmp(s, "0x", 2) != 0) continue;   // blank lines, notes and so on

        char *end;
        uint32_t addr = (uint32_t)strtoul(s, &end, 16);   // the address at the start of the line
        s = end;
        if (*s == ' ') s++;
        char field[40];   // copy just the 35-character hex part
        size_t n = 0;
        while (n < 35 && s[n] && s[n] != '\n' && s[n] != '\r') { field[n] = s[n]; n++; }
        field[n] = 0;

        // Go through the groups of hex pairs one at a time.
        for (char *tok = strtok(field, " "); tok; tok = strtok(NULL, " ")) {
            size_t len = strlen(tok);
            if (len == 0 || len > 8 || (len & 1)) break;   // not a valid group
            int ok = 1;
            for (size_t i = 0; i < len; i++) if (hexval(tok[i]) < 0) ok = 0;
            if (!ok) break;   // this is the ASCII column, so we are done with the line
            for (size_t i = 0; i < len; i += 2) {
                uint8_t *p = mem_ptr(addr);
                if (!p) { fprintf(stderr, "load error: byte at 0x%08x is outside ROM and RAM\n", addr); fclose(f); return 1; }
                *p = (uint8_t)(hexval(tok[i]) * 16 + hexval(tok[i + 1]));   // two hex digits make one byte
                if (in_text) {   // keep track of where .text begins and ends
                    if (!have_text || addr < text_lo) text_lo = addr;
                    if (!have_text || addr + 1 > text_hi) text_hi = addr + 1;
                    have_text = 1;
                }
                addr++;
            }
        }
    }
    fclose(f);
    return 0;
}

