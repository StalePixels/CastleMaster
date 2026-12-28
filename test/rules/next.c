/* The rules as they are in the NEX: compiled for the Z80N, in their bank. It has
 * the functions of src/rules for compare.c, and runs those of the NEX. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "z80.h"
#include "original.h"
#include "rules/rules.h"
#include "next.h"

#ifndef NEXT_VIEW
game_t game;
uint8_t over, spirits_here, show, touched, check_fall, trigger, blocked, later_sound, quarter;
const obj_t *room_obj, *common_obj;
uint8_t room_objs, common_objs, obj_bytes[16], op_bytes[64];
int8_t sines[2 * (TURN + 1)];
#endif

static z80 cpu;
uint8_t nm[65536];                      /* the Next's memory during the rules */

static struct { const char *name; uint16_t at; } syms[20000];
static int nsyms;

uint16_t next_sym(const char *name)
{
    int i;
    for (i = 0; i < nsyms; ++i)
        if (!strcmp(syms[i].name, name)) return syms[i].at;
    fprintf(stderr, "the map has no %s\n", name);
    exit(1);
}

/* With `paged`, slots 0 to 3 are the pages that the program puts there. */
uint8_t next_pages[256][8192];
static int paged, slots[4];

static uint8_t rd(void *u, uint16_t a) { (void)u; return paged && a < 0x8000 ? next_pages[slots[a >> 13]][a & 0x1FFF] : nm[a]; }
static void wr(void *u, uint16_t a, uint8_t v) { (void)u; if (paged && a < 0x8000) next_pages[slots[a >> 13]][a & 0x1FFF] = v; else nm[a] = v; }
void next_map(int slot, int page) { if (slot < 4) slots[slot] = page; }
static uint8_t in(z80 *z, uint8_t p) { (void)z; (void)p; return 0xFF; }
static void out(z80 *z, uint8_t p, uint8_t v) { (void)z; (void)p; (void)v; }

/* Banks of the NEX: main memory is 2 and 0 here, and `bank` at 0xC000. */
void next_load(const char *nex, const char *map, int bank)
{
    static const uint8_t first[8] = { 5, 2, 0, 1, 3, 4, 6, 7 };
    static uint8_t head[512], b[16384];
    char l[400], n[200]; unsigned a; int i, k;
    FILE *f = fopen(nex, "rb");
    if (!f || fread(head, 1, 512, f) != 512) { fprintf(stderr, "cannot read %s\n", nex); exit(1); }
    for (i = 0; i < 112; ++i) {
        k = i < 8 ? first[i] : i;
        if (!head[18 + k]) continue;
        if (fread(b, 1, 16384, f) != 16384) exit(1);
        if (k == 2) memcpy(nm + 0x8000, b, 16384);
        if (k == bank) memcpy(nm + 0xC000, b, 16384);
    }
    fclose(f);
    f = fopen(map, "r");
    if (!f) { fprintf(stderr, "cannot read %s\n", map); exit(1); }
    while (fgets(l, sizeof l, f))
        if (sscanf(l, "%199s = $%x ; addr", n, &a) == 2 && nsyms < 20000) { syms[nsyms].name = strdup(n); syms[nsyms++].at = a; }
    fclose(f);
    z80_init(&cpu);
    cpu.read_byte = rd; cpu.write_byte = wr; cpu.port_in = in; cpu.port_out = out;
}

#define NN (nm[(uint16_t)(cpu.pc + 2)] | nm[(uint16_t)(cpu.pc + 3)] << 8)

/* The Z80N's own instructions that the program uses. 0: another one. */
static int z80n(void)
{
    uint8_t op = nm[(uint16_t)(cpu.pc + 1)];
    uint16_t v, de = cpu.d << 8 | cpu.e;
    int n = 2;
    if (nm[cpu.pc] != 0xED) return 0;
    switch (op) {
    case 0x23: cpu.a = cpu.a << 4 | cpu.a >> 4; break;
    case 0x30: v = cpu.d * cpu.e; cpu.d = v >> 8; cpu.e = v; break;
    case 0x31: v = (cpu.h << 8 | cpu.l) + cpu.a; cpu.h = v >> 8; cpu.l = v; break;
    case 0x32: v = de + cpu.a; cpu.d = v >> 8; cpu.e = v; break;
    case 0x33: v = (cpu.b << 8 | cpu.c) + cpu.a; cpu.b = v >> 8; cpu.c = v; break;
    case 0x34: v = (cpu.h << 8 | cpu.l) + NN; cpu.h = v >> 8; cpu.l = v; n = 4; break;
    case 0x35: v = de + NN; cpu.d = v >> 8; cpu.e = v; n = 4; break;
    case 0x36: v = (cpu.b << 8 | cpu.c) + NN; cpu.b = v >> 8; cpu.c = v; n = 4; break;
    case 0x28: v = cpu.b & 31 ? (cpu.b & 31) > 15 ? 0 : de << (cpu.b & 31) : de; cpu.d = v >> 8; cpu.e = v; break;
    case 0x29: v = (uint16_t)((int16_t)de >> ((cpu.b & 31) > 15 ? 15 : cpu.b & 31)); cpu.d = v >> 8; cpu.e = v; break;
    case 0x2A: v = (cpu.b & 31) > 15 ? 0 : de >> (cpu.b & 31); cpu.d = v >> 8; cpu.e = v; break;
    case 0x8A:                          /* PUSH nn: the high byte comes first */
        cpu.sp -= 2; wr(0, cpu.sp + 1, nm[(uint16_t)(cpu.pc + 2)]); wr(0, cpu.sp, nm[(uint16_t)(cpu.pc + 3)]); n = 4; break;
    case 0x91: next_map(nm[(uint16_t)(cpu.pc + 2)] - 0x50 & 255, nm[(uint16_t)(cpu.pc + 3)]); n = 4; break;
    case 0x92: next_map(nm[(uint16_t)(cpu.pc + 2)] - 0x50 & 255, cpu.a); n = 3; break;
    default: return 0;
    }
    cpu.pc += n;
    cpu.cyc += n == 2 ? 8 : 17;
    return 1;
}

unsigned long next_call(uint16_t at, const uint8_t *args, int n)
{
    unsigned long start = cpu.cyc;
    cpu.sp = 0xBFE0;
    while (n) nm[--cpu.sp] = args[--n];
    nm[--cpu.sp] = 0; nm[--cpu.sp] = 0;     /* it returns to 0 */
    cpu.pc = at;
    while (cpu.pc) {
        if (!z80n()) z80_step(&cpu);
        if (cpu.cyc - start > 200000000) { fprintf(stderr, "the Next's code does not return from 0x%04X\n", at); exit(1); }
    }
    return cpu.cyc - start;
}

unsigned long next_paged(uint16_t at)
{
    unsigned long t;
    paged = 1;
    slots[2] = 51; slots[3] = 52;
    t = next_call(at, 0, 0);
    paged = 0;
    return t;
}

#ifndef NEXT_VIEW
/* --- the same functions as src/rules --------------------------------------*/

static void ret_at(const char *name) { nm[next_sym(name)] = 0xC9; }
static uint8_t *var(const char *name) { return nm + next_sym(name); }

static void sync_in(void)
{
    memcpy(nm + 0x4000 + 0xD29B - 0xC800, orig_mem + 0xD29B, 0xF52B - 0xD29B);
    memcpy(var("_game"), &game, sizeof game);
    memcpy(var("_obj_bytes"), obj_bytes, 16); memcpy(var("_op_bytes"), op_bytes, 64); memcpy(var("_sines"), sines, sizeof sines);
    *var("_over") = over; *var("_spirits_here") = spirits_here; *var("_check_fall") = check_fall;
}
static const obj_t *ptr(const char *n) { uint8_t *p = var(n); return (const obj_t *)(orig_mem + (uint16_t)((p[0] | p[1] << 8) + 0x8800)); }
static void sync_out(void)
{
    memcpy(orig_mem + 0xD29B, nm + 0x4000 + 0xD29B - 0xC800, 0xF52B - 0xD29B);
    memcpy(&game, var("_game"), sizeof game);
    over = *var("_over"); spirits_here = *var("_spirits_here"); check_fall = *var("_check_fall"); show = *var("_show"); touched = *var("_touched");
    room_obj = ptr("_room_obj"); common_obj = ptr("_common_obj"); room_objs = *var("_room_objs"); common_objs = *var("_common_objs");
}
static void run(const char *name, const uint8_t *args, int n)
{
    static int ready;
    if (!ready) {
        const char *nex = getenv("CM_NEX"), *map = getenv("CM_MAP");
        if (!nex || !map) { fprintf(stderr, "set CM_NEX and CM_MAP\n"); exit(1); }
        next_load(nex, map, 16);
        ret_at("_do_sound"); ret_at("_do_text"); ret_at("_do_riddle"); ret_at("_do_wait"); ret_at("_do_throw"); ret_at("_do_fall");
        /* do_picture does what the comparison does there */
        { uint16_t at = next_sym("_do_picture"), f = next_sym("_rules_settle"), s = next_sym("_show");
          uint8_t code[] = { 0xCD, (uint8_t)f, f >> 8, 0xAF, 0x32, (uint8_t)s, s >> 8, 0xC9 }; memcpy(nm + at, code, sizeof code); }
        ready = 1;
    }
    { uint16_t at = next_sym("_do_pick"); nm[at] = 0x2E; nm[at + 1] = do_pick(); nm[at + 2] = 0xC9; }
    sync_in();
    next_call(next_sym(name), args, n);
    sync_out();
}

void rules_new(void) { run("_rules_new", 0, 0); }
void rules_enter(uint8_t room, uint8_t place) { uint8_t a[2] = { room, place }; run("_rules_enter", a, 2); }
void rules_begin(void) { run("_rules_begin", 0, 0); }
void rules_command(uint8_t c) { run("_rules_command", &c, 1); }
void rules_end(uint8_t t) { run("_rules_end", &t, 1); }
void rules_settle(void) { run("_rules_settle", 0, 0); }
uint8_t rules_falling(void) { run("_rules_falling", 0, 0); return 0; }
const room_t *room_find(uint8_t id)
{
    int i;
    for (i = 0; i < DB[0]; ++i) { const room_t *r = (const room_t *)(DB + WORD(DB + DB_TABLE + 2 * i)); if (r->id == id) return r; }
    return 0;
}
#endif
