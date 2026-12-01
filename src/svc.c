#include "iss.h"

int exit_requested;   // set to 1 when the program calls EXIT
int exit_status;      // the status the program asked for

//  input
// We keep everything we have read from stdin in a buffer. That lets GETINT look
// ahead at the next characters and still leave them unread if there is no number.
static unsigned char *inbuf;
static size_t         inlen, incap, inpos;

// Look at the input byte that is k places after the current position, without
// using it up. Returns -1 when the input has ended.
static int in_peek(size_t k)
{
    while (inpos + k >= inlen) {   // we have not read that far yet, so read one more byte
        int c = fgetc(stdin);
        if (c == EOF) return -1;
        if (inlen == incap) {   // the buffer is full, so make it bigger
            incap = incap ? incap * 2 : 4096;
            inbuf = realloc(inbuf, incap);
            if (!inbuf) { perror("realloc"); exit(253); }
        }
        inbuf[inlen++] = (unsigned char)c;
    }
    return inbuf[inpos + k];
}

// Take one byte of input and move on. Returns -1 at the end of the input.
static int in_get(void)
{
    int c = in_peek(0);
    if (c >= 0) inpos++;
    return c;
}

// Is this character white space (space, tab, newline and so on)?
static int is_space(int c) { return c == ' ' || (c >= 9 && c <= 13); }

// GETINT: skip the white space, take an optional + or - sign and then the digits.
// Returns the number. If there are no digits, returns 0 and leaves the rest of
// the input (including a sign) unread.
static uint32_t get_int(void)
{
    while (is_space(in_peek(0))) inpos++;   // skip leading white space
    size_t k = 0;
    int neg = 0;
    int c = in_peek(0);
    if (c == '+' || c == '-') { neg = (c == '-'); k = 1; }
    if (in_peek(k) < '0' || in_peek(k) > '9') return 0;   // no digits, so use up nothing more
    uint64_t val = 0;
    while (in_peek(k) >= '0' && in_peek(k) <= '9') {   // build the number one digit at a time
        val = val * 10 + (uint64_t)(in_peek(k) - '0');
        k++;
    }
    inpos += k;   // now use up the characters we read
    if (neg) val = (uint64_t)0 - val;
    return (uint32_t)val;   // the low 32 bits are the answer
}

// the services

void do_svc(uint32_t n)
{
    switch (n) {

    case 0x00:   // EXIT: tell the main loop to stop, and remember the status
        exit_requested = 1;
        exit_status = (int)(r[0] & 0xFF);
        break;

    case 0x10:   // PUTCHAR: only the low byte of r0 is printed
        fputc((int)(r[0] & 0xFF), stdout);
        break;

    case 0x11: {   // PUTS: print bytes from address r0 until a 0 byte (no newline is added)
        uint32_t a = r[0];
        for (;;) {
            uint8_t *p = mem_ptr(a);
            if (!p) fault(F_BUS, cur_pc);   // the text ran into memory that does not exist
            if (*p == 0) break;
            fputc(*p, stdout);
            a++;
        }
        break;
    }

    case 0x12:   // PUTINT: signed decimal, so 0xFFFFFFFB prints as -5
        fprintf(stdout, "%d", (int32_t)r[0]);
        break;

    case 0x13:   // PUTHEX: 0x and exactly 8 uppercase hex digits
        fprintf(stdout, "0x%08X", r[0]);
        break;

    case 0x30: {   // INSTRET: how many instructions have run so far, including this one
        uint64_t v = instret + 1;
        r[0] = (uint32_t)v;
        r[1] = (uint32_t)(v >> 32);
        break;
    }

    case 0x40:   // DUMP_REGS: print every register and the flags on stderr
        for (int i = 0; i <= 12; i++)
            fprintf(stderr, "r%d=%08x%c", i, r[i], (i % 4 == 3) ? '\n' : ' ');
        fprintf(stderr, "\nsp=%08x lr=%08x pc=%08x NZCV=%d%d%d%d\n", r[13], r[14], cur_pc, N, Z, C, V);
        break;

    case 0x14: {   // GETCHAR: the next input byte, or -1 if there is none
        int c = in_get();
        r[0] = (uint32_t)(c < 0 ? -1 : c);
        break;
    }

    case 0x15:   // GETINT: a decimal number from the input
        r[0] = get_int();
        break;
    case 0x22: {   // READ: grab bytes from the input and drop them into memory
        uint32_t fd = r[0], buf = r[1], count = r[2];   // r0 = which input, r1 = where to put it, r2 = how many
        if (fd != 0) { r[0] = (uint32_t)-9; break; }   // only input number 0 exists, anything else gets -9
        uint32_t got = 0;
        while (got < count && in_peek(got) >= 0) got++;   // count how many bytes are really waiting for us
        for (uint32_t i = 0; i < got; i++)   // where we write has to be RAM, otherwise it's a bus fault
            if (!mem_is_ram(buf + i)) fault(F_BUS, cur_pc);
        for (uint32_t i = 0; i < got; i++) ram[buf + i - RAM_BASE] = (uint8_t)in_get();   // now actually copy them
        r[0] = got;   // tell the program how many we got (0 means the input is finished)
        break;
    }

    case 0x23: {   // WRITE: print bytes from memory on the screen
        uint32_t fd = r[0], buf = r[1], count = r[2];   // r0 = where to print, r1 = what to print, r2 = how many
        if (fd != 1 && fd != 2) { r[0] = (uint32_t)-9; break; }   // only 1 (normal) and 2 (errors) exist, else -9
        for (uint32_t i = 0; i < count; i++)   // check every byte first, so we never print half and then crash
            if (!mem_mapped(buf + i)) fault(F_BUS, cur_pc);
        FILE *out = (fd == 1) ? stdout : stderr;   // pick the right place to print
        for (uint32_t i = 0; i < count; i++) fputc(*mem_ptr(buf + i), out);
        r[0] = count;   // everything was printed
        break;
    }

    case 0x31: {   // CYCLES: cycles so far, counting this SVC (its own 1 cycle is not added to 'cycles' yet)
        uint64_t v = cycles + (uint64_t)step_cycles;
        r[0] = (uint32_t)v;
        r[1] = (uint32_t)(v >> 32);
        break;
    }

    case 0x32:   // RAND: Marsaglia xorshift32, so every simulator gives the same numbers
        rand_state ^= rand_state << 13;
        rand_state ^= rand_state >> 17;
        rand_state ^= rand_state << 5;
        r[0] = rand_state;
        break;

    case 0x41: {   // DUMP_MEM(addr = r0, count = r1): rows of 16 bytes on stderr, like "20000000: 01 80 ff"
        uint32_t addr = r[0], count = r[1];
        for (uint32_t i = 0; i < count; i++) if (!mem_mapped(addr + i)) fault(F_BUS, cur_pc);   // check everything first
        for (uint32_t i = 0; i < count; i++) {
            if (i % 16 == 0) fprintf(stderr, "%s%08x:", i ? "\n" : "", addr + i);   // new row starts with its address
            fprintf(stderr, " %02x", *mem_ptr(addr + i));
        }
        if (count) fputc('\n', stderr);
        break;
    }

    case 0x42: trace_enabled = 1; break;   // TRACE_ON: resume writing trace lines
    case 0x43: trace_enabled = 0; break;   // TRACE_OFF: pause the trace

    default:   // a service number that does not exist
        fault(F_UNDEFINED, cur_pc);
    }
}

int trace_enabled = 1;   // 1 = write trace lines (always on in CP1 and CP2)
uint32_t rand_state = DEFAULT_SEED;   // state of the RAND service (xorshift32)
