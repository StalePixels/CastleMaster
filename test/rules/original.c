/* The original's own code, run by a Z80 core on the computer. It gives the
 * states that the rules of the new game must have. See test/README.md. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "original.h"
#include "z80.h"

uint8_t om[65536];
uint8_t okeys[8];               /* the key rows: a set bit is a key that is down */
unsigned long long otime;       /* T-states */
static z80 cpu;
static unsigned long long next_int;
int oborder;

#define FRAME 70908             /* of a +3 */

static uint8_t rd(void *u, uint16_t a) { (void)u; return om[a]; }
static void wr(void *u, uint16_t a, uint8_t v) { (void)u; if (a >= 0x4000) om[a] = v; }
static uint8_t in(z80 *z, uint8_t p)
{
    int i; uint8_t v = 0;
    if (p == 0x1F) return 0;
    if (p != 0xFE) return 0xFF;
    for (i = 0; i < 8; ++i)
        if (!(z->b & (1 << i))) v |= okeys[i];
    return (uint8_t)~v;
}
static void out(z80 *z, uint8_t p, uint8_t v) { (void)z; if (p == 0xFE) oborder = v; }

void original_load(const char *disk)
{
    static uint8_t d[194816];
    FILE *f = fopen(disk, "rb");
    unsigned t, s, n, a, off[40][9];
    if (!f || fread(d, 1, sizeof d, f) != sizeof d) { fprintf(stderr, "cannot read %s\n", disk); exit(1); }
    fclose(f);
    for (t = 0; t < 40; ++t)
        for (s = 0; s < 9; ++s)
            off[t][d[0x100 + t * 0x1300 + 0x1A + 8 * s] - 0xC1] = 0x100 + t * 0x1300 + 0x100 + 512 * s;
    memset(om, 0, sizeof om);
    /* CMCODE is in blocks 0x11 to 0x34 of 1K, after a header of 128 bytes. */
    for (n = 0; n < 36309; ++n) {
        a = 0x11 * 1024 + 128 + n;
        om[0x6800 + n] = d[off[a / 512 / 9][a / 512 % 9] + a % 512];
    }
    z80_init(&cpu);
    cpu.read_byte = rd; cpu.write_byte = wr; cpu.port_in = in; cpu.port_out = out;
    cpu.sp = 0xFFF8;
    next_int = FRAME;
}

/* Runs to the given address, or stops at a limit of T-states. */
int original_run(uint16_t from, uint16_t to, unsigned long long limit)
{
    unsigned long long end;
    if (from) cpu.pc = from;
    end = cpu.cyc + limit;
    do {
        z80_step(&cpu);
        if (cpu.cyc >= next_int) { next_int += FRAME; z80_gen_int(&cpu, 0xFF); }
        if (cpu.cyc > end) return 0;
    } while (cpu.pc != to);
    otime = cpu.cyc;
    return 1;
}
uint16_t original_pc(void) { return cpu.pc; }
void original_set(uint16_t hl, uint16_t de, uint16_t ix, uint8_t a) { cpu.h=hl>>8;cpu.l=hl;cpu.d=de>>8;cpu.e=de;cpu.ix=ix;cpu.a=a; }
/* Calls a routine: it returns to address 0. */
int original_call(uint16_t at, unsigned long long limit)
{
    cpu.sp = 0xFFF0; om[0xFFF0] = 0; om[0xFFF1] = 0;
    return original_run(at, 0, limit);
}

/* Plays sound n. Returns the changes of the speaker, and the time in ms. */
long original_sound(int n, double *ms)
{
    unsigned long long start = cpu.cyc, at = start;
    int last = 0;
    long changes = 0;

    oborder = 0;
    cpu.sp = 0xFFF0; om[0xFFF0] = om[0xFFF1] = 0;
    cpu.pc = 0xC6E3; cpu.a = (uint8_t)n;
    while (cpu.pc) {
        z80_step(&cpu);
        if ((oborder & 16) != last) { last = oborder & 16; ++changes; at = cpu.cyc; }
    }
    *ms = (at - start) / 3546.9;
    return changes;
}
