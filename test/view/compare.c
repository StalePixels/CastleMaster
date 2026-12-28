/* The same places to the original and to the new view: each object must give the
 * same polygons, to a pixel or two. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../rules/original.h"
#include "../../src/view/view.h"

uint8_t orig_mem[65536];
uint8_t screen[112][192];
void do_sound(uint8_t n) { (void)n; }
void do_text(uint8_t n) { (void)n; }
void do_riddle(uint8_t n) { (void)n; }
void do_picture(void) {}
void do_wait(uint8_t n) { (void)n; }
void do_throw(void) {}
void do_fall(void) {}
uint8_t do_pick(void) { return 0; }

static struct { uint8_t id, colour, n, x[12], y[12]; } mine[500];
static int mine_n;

/* The view's colours have the pattern in them no more, so this keeps it. */
extern const obj_t *thing;
uint8_t paint_pattern;                  /* paint.c leaves it here for a test */

/* As the assembly fills: an edge that goes down in one table, up in the other. */
void poly_fill(void)
{
    static uint8_t a[112], b[112];
    int i, j = poly_n - 1, y, lo = 255, hi = 0;
    memcpy(mine[mine_n].x, poly_x, 12); memcpy(mine[mine_n].y, poly_y, 12);
    mine[mine_n].colour = paint_pattern; mine[mine_n].n = poly_n; mine[mine_n++].id = thing->id;
    for (i = 0; i < poly_n; ++i) { if (poly_y[i] < lo) lo = poly_y[i]; if (poly_y[i] > hi) hi = poly_y[i]; }
    if (lo == hi || poly_n == 2) {
        int l = 255, r = 0;
        if (lo == hi) { for (i = 0; i < poly_n; ++i) { if (poly_x[i] < l) l = poly_x[i]; if (poly_x[i] > r) r = poly_x[i]; }
            for (; l <= r; ++l) screen[lo][l] = poly_colour; return; }
    }
    for (i = 0; i < poly_n; j = i++) {
        int y0 = poly_y[j], y1 = poly_y[i], x0 = poly_x[j], x1 = poly_x[i];
        uint8_t *t = a;
        if (y0 == y1) continue;
        if (y0 > y1) { t = b; y = y0; y0 = y1; y1 = y; y = x0; x0 = x1; x1 = y; }
        for (y = y0; y <= y1; ++y) t[y] = x0 + ((x1 - x0) * (y - y0) + (y1 - y0) / 2) / (y1 - y0);
    }
    for (y = lo; y <= hi; ++y) { int l = a[y], r = b[y]; if (l > r) { i = l; l = r; r = i; } for (; l <= r; ++l) screen[y][l] = poly_colour; }
}
#ifndef SKY
void sky_draw(void) {}
#endif

static void boot(const char *disk)
{
    original_load(disk);
    original_run(0x68C9, 0x68F4, 1000000);
    memcpy(orig_mem, om, 65536);
    memcpy(obj_bytes, om + 0x6B1D, 16); memcpy(op_bytes, om + 0x6B2D, 64); memcpy(sines, om + 0x7299, 146);
    om[0xB6CA] = om[0xA3E9] = om[0xC6E3] = om[0xD022] = om[0xD235] = om[0xB699] = om[0x9EFF] = 0xC9;
    original_call(0xA61A, 100000000);
    om[0x734B] = 0; om[0x7349] = 0;
    original_run(0x6A8C, 0x6A96, 900000000ULL);
    rules_new();
}

int main(int argc, char **argv)
{
    int seed, first = argc > 2 ? atoi(argv[2]) : 1, seeds = argc > 3 ? atoi(argv[3]) : 200, i, j, k, bad = 0, polys = 0, off = 0, shapes[16] = { 0 }, miss[16] = { 0 };
    static int where[400][2]; int np = 0;

    boot(argv[1]);
    for (i = 0xD36D; i < 0xF52B; ++i)
        if ((om[i] & 0x3F) == 0x12 && om[i + 1] && om[i + 1] < 34 && room_find(om[i + 1]) && np < 400) { where[np][0] = om[i + 1]; where[np++][1] = om[i + 2]; }
    for (seed = first; seed < first + seeds; ++seed) {
        int r, n, p;
        srand(seed);
        r = rand() % np;
        if (seed % 40 == 1) boot(argv[1]);
        om[0x6ACF] = where[r][0]; om[0x733A] = where[r][1]; original_call(0xA6B4, 10000000);
        rules_enter(where[r][0], where[r][1]);
        game.x = 3 * 64 + rand() % (121 * 64); game.z = 3 * 64 + rand() % (121 * 64);
        game.yaw = rand() % 72; game.pitch = rand() % 3 ? 0 : (rand() % 37 + 54) % 72;
        om[0x6AAD] = game.x; om[0x6AAE] = game.x >> 8; om[0x6AB1] = game.z; om[0x6AB2] = game.z >> 8;
        game.y = OW(0x6AAF);
        om[0x6AB6] = game.pitch; om[0x6AB7] = game.yaw; om[0x733F] = 4; om[0x7346] = 0; om[0x6AFF] = 9;
        if (!original_call(0x859E, 90000000)) { printf("seed %d: the original does not return\n", seed); boot(argv[1]); continue; }
        cam.x = game.x; cam.y = game.y; cam.z = game.z; cam.yaw = game.yaw * FINE; cam.pitch = game.pitch * FINE;
        mine_n = 0;
        view_changed();
        view_draw();
        n = om[0x733E];
        for (i = 0; i < n; ++i) {
            const uint8_t *q = om + (uint16_t)OW(0x6754 + 4 * i); int id = q[0], c = q[1] & 127;
            obj_t *o = obj_find(0, id);
            q += 2;
            for (; c; --c) {
                int col = *q >> 4, m = *q & 15, x0 = 999, x1 = -1, y0 = 999, y1 = -1, best = 999;
                ++q;
                for (k = 0; k < m; ++k, q += 2) { int y = 112 - q[1], x = q[0]; if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
                ++polys; ++shapes[o->flags & 15];
                for (j = 0; j < mine_n; ++j) {
                    int a0 = 999, a1 = -1, b0 = 999, b1 = -1, d;
                    if (mine[j].id != id || mine[j].colour != col) continue;
                    for (k = 0; k < mine[j].n; ++k) { int x = mine[j].x[k], y = mine[j].y[k]; if (x < a0) a0 = x; if (x > a1) a1 = x; if (y < b0) b0 = y; if (y > b1) b1 = y; }
                    d = abs(a0 - x0); if (abs(a1 - x1) > d) d = abs(a1 - x1); if (abs(b0 - y0) > d) d = abs(b0 - y0); if (abs(b1 - y1) > d) d = abs(b1 - y1);
                    if (d < best) best = d;
                }
                if (best > 3) {
                    ++off; ++miss[o->flags & 15];
                    if (best > 8 && bad++ < 60) printf("seed %d room %d object %d type %d colour %d: x %d-%d y %d-%d, off by %d\n", seed, game.room, id, o->flags & 15, col, x0, x1, y0, y1, best);
                }
            }
        }
        (void)p;
    }
    for (i = 1; i < 14; ++i) if (shapes[i]) printf("type %d: %d polygons, %d off\n", i, shapes[i], miss[i]);
    printf("%d polygons, %d off\n", polys, off);
    return 0;
}
