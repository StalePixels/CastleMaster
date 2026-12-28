/* The view as it is in the NEX, in the Z80 core: its Layer 2 against the picture
 * that the C code makes, pixel for pixel, and the T-states of a view.
 *   CM_NEX, CM_MAP; next DISK [views] [first] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define main view_compare_main
#include "compare.c"
#undef main
#include "../rules/next.h"

/* What the MMU holds matters here: 8K pages. */
extern uint8_t next_pages[256][8192];
void next_map(int slot, int page);
unsigned long next_paged(uint16_t at);

int main(int argc, char **argv)
{
    int seed, seeds = argc > 2 ? atoi(argv[2]) : 60, first = argc > 3 ? atoi(argv[3]) : 1, i, x, y, bad = 0, np = 0;
    static int where[400][2];
    unsigned long total = 0, most = 0; int most_seed = 0;
    uint16_t a_game, a_cam;
    static uint8_t view[112][192];

    boot(argv[1]);
    next_load(getenv("CM_NEX"), getenv("CM_MAP"), 17);
    a_game = next_sym("_game"); a_cam = next_sym("_cam");
    for (i = 0xD36D; i < 0xF52B; ++i)
        if ((om[i] & 0x3F) == 0x12 && om[i + 1] && om[i + 1] < 34 && room_find(om[i + 1]) && np < 400) { where[np][0] = om[i + 1]; where[np++][1] = om[i + 2]; }
    for (seed = first; seed < first + seeds; ++seed) {
        unsigned long t; int r, off = 0, far = 0;
        srand(seed);
        r = rand() % np;
        rules_enter(where[r][0], where[r][1]);
        if (room_sky) { --seed; ++first; ++seeds; if (seed > 5000) break; ++seed; continue; }
        game.x = 3 * 64 + rand() % (121 * 64); game.z = 3 * 64 + rand() % (121 * 64);
        cam.x = game.x; cam.y = game.y; cam.z = game.z;
        cam.yaw = rand() % ANGLE; cam.pitch = rand() % 3 ? 0 : (rand() % 577 + 864) % ANGLE;
        memset(screen, 0, sizeof screen);
        mine_n = 0;
        view_changed(); view_draw();
        /* the same state for the Next's code */
        memcpy(next_pages[51], orig_mem + 0xC800, 8192); memcpy(next_pages[52], orig_mem + 0xE800, 0xF5D5 - 0xE800);
        memcpy(nm + a_game, &game, sizeof game);
        memcpy(nm + a_cam, &cam, sizeof cam);
        nm[next_sym("_shown")] = 0;
        for (i = 0; i < 2; ++i) { const obj_t *o = i ? common_obj : room_obj; uint16_t p = (uint16_t)((const uint8_t *)o - orig_mem - 0x8800), at = next_sym(i ? "_common_obj" : "_room_obj"); nm[at] = p; nm[at + 1] = p >> 8; }
        nm[next_sym("_room_objs")] = room_objs; nm[next_sym("_common_objs")] = common_objs; nm[next_sym("_room_sky")] = 0; nm[next_sym("_bolt_in")] = 9;
        memset(next_pages[56], 0, 6 * 8192);
        next_paged(next_sym("_view_room"));
        t = next_paged(next_sym("_view_frame"));
        total += t;
        if (t > most) { most = t; most_seed = seed; }
        for (y = 0; y < 112; ++y) for (x = 0; x < 192; ++x) {
            view[y][x] = next_pages[56 + ((y + 32) >> 5)][((y + 32) & 31) << 8 | (x + 32)];
            if (view[y][x] != screen[y][x]) {
                int k, dx, dy; ++off;
                for (k = 0, dy = -2; dy <= 2; ++dy) for (dx = -2; dx <= 2; ++dx) if (y + dy >= 0 && y + dy < 112 && x + dx >= 0 && x + dx < 192 && view[y][x] == screen[y + dy][x + dx]) k = 1;
                far += !k;
            }
        }
        if (getenv("CM_SAVE")) { FILE *f = fopen("build/va.raw", "wb"); fwrite(screen, 1, 21504, f); fclose(f); f = fopen("build/vb.raw", "wb"); fwrite(view, 1, 21504, f); fclose(f); }
        if (far > 40) { ++bad; if (bad < 12) printf("view %d: room %d at %d %d %d yaw %d pitch %d: %d pixels differ, %d by more than 2\n", seed, game.room, cam.x, cam.y, cam.z, cam.yaw, cam.pitch, off, far); }
    }
    printf("%d views, %d wrong; %.1f ms on average at 28 MHz with no waits, at most %.1f (view %d)\n", seeds, bad, total / 28e3 / seeds, most / 28e3, most_seed);
    return bad != 0;
}
