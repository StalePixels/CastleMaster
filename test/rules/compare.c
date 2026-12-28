/* The same keys to the original and to the new rules. After each pass, what the
 * player and the scripts can see must be the same. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "original.h"
#include "rules/rules.h"

uint8_t orig_mem[65536];
static uint8_t picked;
static unsigned long bad, passes;

void do_sound(uint8_t n) { (void)n; }
void do_text(uint8_t n) { (void)n; }
void do_riddle(uint8_t n) { (void)n; }
void do_picture(void) { rules_settle(); show = 0; }
void do_wait(uint8_t n) { (void)n; }
void do_throw(void) {}
void do_fall(void) {}
uint8_t do_pick(void) { return picked; }

/* The original's key for a command: row and bit. */
static const struct { uint8_t cmd, row, bit; } keys[] = {
    { CMD_FORWARD, 5, 1 }, { CMD_BACK, 6, 2 }, { CMD_LEFT, 3, 4 }, { CMD_RIGHT, 0, 2 },
    { CMD_CRAWL, 0, 3 }, { CMD_WALK, 2, 1 }, { CMD_RUN, 2, 3 }, { CMD_ABOUT, 5, 3 },
    { CMD_LEVEL, 1, 3 }, { CMD_UP, 5, 0 }, { CMD_DOWN, 6, 1 }, { CMD_USE, 1, 0 }, { CMD_THROW, 4, 0 },
};

static void boot(const char *disk)
{
    original_load(disk);
    original_run(0x68C9, 0x68F4, 1000000);
    memcpy(orig_mem, om, 65536);
    memcpy(obj_bytes, om + 0x6B1D, 16);
    memcpy(op_bytes, om + 0x6B2D, 64);
    memcpy(sines, om + 0x7299, 146 < sizeof sines ? 146 : sizeof sines);
    /* No drawing and no sound: they take the time and change nothing here. */
    om[0x8644] = 0xC3; om[0x8645] = 0xEF; om[0x8646] = 0x86;
    om[0x9EFF] = om[0xB6CA] = om[0xA3E9] = om[0xC6E3] = om[0xD022] = om[0xD235] = om[0xB699] = 0xC9;
    original_call(0xA61A, 100000000);
    om[0x734B] = 0; om[0x7349] = 0;
    original_run(0x6A8C, 0x6A96, 900000000ULL);
    om[0x734B] = 0;
    rules_new();
    rules_settle();
}

static int differs(const char *what, int a, int b)
{
    if (a == b) return 0;
    printf("  %s: original %d, new %d\n", what, a, b);
    return 1;
}

static int compare(void)
{
    int n = 0, i;
    n += differs("room", om[0x6ACF], game.room);
    n += differs("x", OW(0x6AAD), game.x);
    n += differs("y", OW(0x6AAF), game.y);
    n += differs("z", OW(0x6AB1), game.z);
    n += differs("pitch", om[0x6AB6], game.pitch);
    n += differs("yaw", om[0x6AB7], game.yaw);
    n += differs("tall", om[0x6AB8], game.tall);
    n += differs("outside", om[0x6ABD] != 0, game.outside);
    n += differs("over", om[0x734B], over);
    n += differs("spirits", om[0x733C], spirits_here);
    for (i = 0; i < 32; ++i)
        if (om[0x6ADF + i] != game.vars[i]) { printf("  var %d:", i + 1); n += differs("", om[0x6ADF + i], game.vars[i]); }
    for (i = 0xD36D; i < 0xF52B; ++i)
        if (om[i] != orig_mem[i]) { if ((om[i] ^ orig_mem[i]) == 0x10) continue; printf("  data %04x:", i); n += differs("", om[i], orig_mem[i]); if (n > 12) break; }
    return n;
}

/* Copies the original's state over ours, to go on after a difference. */
static void adopt(void)
{
    game.x = OW(0x6AAD); game.y = OW(0x6AAF); game.z = OW(0x6AB1);
    game.pitch = om[0x6AB6]; game.yaw = om[0x6AB7]; game.tall = om[0x6AB8];
    memcpy(game.vars, om + 0x6ADF, 32);
    memcpy(orig_mem + 0xD36D, om + 0xD36D, 0xF52B - 0xD36D);
    if (game.room != om[0x6ACF]) { rules_enter(om[0x6ACF], 0); memcpy(orig_mem + 0xD36D, om + 0xD36D, 0xF52B - 0xD36D); }
    game.outside = om[0x6ABD]; over = om[0x734B]; spirits_here = om[0x733C]; check_fall = om[0x7347];
}

static void original_enter(uint8_t room, uint8_t place)
{
    om[0x6ACF] = room; om[0x733A] = place;
    original_call(0xA6B4, 10000000);
    om[0x733F] = 4;
    om[0x7349] = 0;
}

int main(int argc, char **argv)
{
    unsigned long hits[256] = { 0 }; unsigned seed, seeds = argc > 2 ? atoi(argv[2]) : 40, len = argc > 3 ? atoi(argv[3]) : 60, i, k, r, c, tick;
    unsigned first = argc > 4 ? atoi(argv[4]) : 1, verbose = argc > 5;
    static int places[400][2]; int np = 0;

    setvbuf(stdout, 0, _IOLBF, 0);
    boot(argv[1]);
    for (i = 0xD36D; i < 0xF52B; ++i)       /* the targets of the scripts' GOTO */
        if ((om[i] & 0x3F) == 0x12 && om[i + 1] && om[i + 1] < 34 && room_find(om[i + 1]) && np < 400) {
            int q, seen = 0;
            for (q = 0; q < np; ++q) seen |= places[q][0] == om[i + 1] && places[q][1] == om[i + 2];
            if (!seen) { places[np][0] = om[i + 1]; places[np++][1] = om[i + 2]; }
        }
    if (compare()) { puts("at the start"); ++bad; }
    for (seed = first; seed < first + seeds; ++seed) {
        srand(seed);
        boot(argv[1]);
        r = rand() % np;
        original_enter(places[r][0], places[r][1]);
        game.room = 0; rules_enter(places[r][0], places[r][1]); show = 0;
        om[0x6AFB] = game.vars[V_STRENGTH] = 24;
        if (rand() % 3 == 0) { om[0x6ADF] = game.vars[0] = 0xFF; om[0x6AE0] = game.vars[1] = 3; om[0x6AFD] = game.vars[V_KEYS] = 10; }
        if (rand() % 6 == 0) { om[0x6AE2] |= 0x20; game.vars[3] |= 0x20; }
        original_run(0x6A96, 0x6A99, 40000000ULL);
        rules_settle(); over = 0;
        k = 0;
        for (i = 0; i < len && !over && !om[0x734B]; ++i) {
            if (!(i % 3) || rand() % 4 == 0) k = rand() % 3 ? rand() % 4 : rand() % (sizeof keys / sizeof *keys);
            c = keys[k].cmd;
            om[0x6AFF] = 200;                   /* no lightning */
            om[0x6B0E] = 200; om[0x6B0F] = 200; om[0x7377] = 0; om[0xC1BF] = 1; om[0xC1C0] = 0; om[0x6B10] = game.spirit_power;
            if (om[0x6AFE]) {}
            /* what a throw or a use hits: any object that is there */
            if (c == CMD_USE || c == CMD_THROW) {
                int n = om[0x6AD0]; const obj_t *o = room_obj; n = rand() % n; while (n--) o = NEXT_OBJ(o);
                if (rand() % 4 == 0) { o = common_obj; n = rand() % common_objs; while (n--) o = NEXT_OBJ(o); }
                for (r = 0; r < 200 && ((o->flags & 15) == 0 || (o->flags & 15) == 2 || (o->flags & OBJ_HIDDEN)); ++r) { n = rand() % room_objs; o = room_obj; while (n--) o = NEXT_OBJ(o); }
                picked = r < 200 ? o->id : 0;
                om[0xB758] = 0x3E; om[0xB759] = picked; om[0xB75A] = 0x32; om[0xB75B] = 0x52; om[0xB75C] = 0x73; om[0xB75D] = 0xC9;
            }
            tick = rand() % 25 == 0;
            if (tick) om[0x6B13] = om[0x6B12] + 1;
            memset(okeys, 0, 8);
            okeys[keys[k].row] = 1 << keys[k].bit;
            rules_begin();
            {
                uint8_t fell = om[0x7347] != 0;
                if (fell != check_fall) printf("  fall check: original %d, new %d\n", fell, check_fall);
                /* a riddle or a text waits for a key: the original gets it */
                if (!original_run(0x6A99, 0x6A96, 40000000ULL)) { printf("the original does not return: seed %u pass %u command %u pc %04x\n", seed, i, c, original_pc()); break; }
                if (check_fall) rules_falling();
                else rules_command(c);
                if (fell) tick = 0;
                rules_end(tick);
            }
            /* the picture: the original's panel changes the state too */
            if (!original_run(0x6A96, 0x6A99, 40000000ULL)) { printf("the original does not return: seed %u pass %u command %u pc %04x\n", seed, i, c, original_pc()); break; }
            rules_settle();
            ++passes; ++hits[game.room];
            if (verbose) printf("seed %u pass %u cmd %u: room %d %d %d %d p%d y%d\n", seed, i, c, game.room, game.x, game.y, game.z, game.pitch, game.yaw);
            if (compare()) {
                printf("seed %u, pass %u, command %u, tick %u, picked %u\n", seed, i, c, tick, picked);
                ++bad;
                adopt();
                if (bad > 25) goto end;
            }
        }
    }
end:
    for (i = 1; i < 34; ++i) printf("%lu ", hits[i]);
    printf("passes in each room\n%lu passes, %lu with a difference\n", passes, bad);
    return bad != 0;
}
