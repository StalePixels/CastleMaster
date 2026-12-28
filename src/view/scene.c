/* What is behind the rooms' objects outside: the night sky, the mountains, the
 * ground and the lightning. And the ways into this bank. */
#include <string.h>
#include "game.h"
#include "material.h"

extern const uint8_t room_theme[34];
extern const uint8_t colours_theme[THEMES][48];
extern const uint8_t colours_common[];

#define SKY      228                    /* 16, from the horizon up */
#define GROUND   244                    /* 8, from the horizon down */

/* RRRGGGBB and the low bit of blue: the glow over the hills, then the night */
static const uint8_t outside[] = {
    0x89, 1, 0x69, 1, 0x65, 1, 0x45, 1, 0x45, 1, 0x25, 1, 0x25, 1, 0x21, 1,
    0x21, 1, 0x01, 1, 0x01, 1, 0x01, 0, 0x01, 0, 0x01, 0, 0x00, 1, 0x00, 1,
    0x28, 0, 0x28, 0, 0x2C, 0, 0x4C, 0, 0x4C, 1, 0x50, 0, 0x50, 1, 0x70, 1,
};

static void colours_load(uint8_t first, const uint8_t *p, uint8_t n)
{
    ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_SELECT_LAYER_2_PALETTE_0);
    ZXN_NEXTREGA(REG_PALETTE_INDEX, first);
    for (; n; --n) {
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, *p++);
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, *p++);
    }
}

/* The window on row y of the hidden buffer, and the slot that is free for the
 * source. Slots 2 and 3 have the lower rows. */
static uint8_t low_rows;

static void low_map(uint8_t on)
{
    if (on == low_rows)
        return;
    low_rows = on;
    if (on) {
        ZXN_NEXTREGA(REG_MMU2, view_page);
        ZXN_NEXTREGA(REG_MMU3, view_page + 1);
    } else {
        ZXN_NEXTREG(REG_MMU2, DB_PAGE);
        ZXN_NEXTREG(REG_MMU3, DB_PAGE_2);
    }
}

static uint8_t bolt_x, bolt_was;

static void hills_draw(int16_t top)
{
    uint8_t r, first, *t;
    const uint8_t *s;
    int16_t y = top;

    /* 16 pixels for 5 degrees, and the picture is 128 wide */
    first = (uint8_t)cam.yaw & 127;
    for (r = 0; r != 18; ++r, ++y) {
        if (y < 0 || y >= VIEW_H_)
            continue;
        if (y < 64) {
            low_map(0);
            ZXN_NEXTREGA(REG_MMU3, hills.page);
            s = SP_PTR(0x6000);
        } else {
            low_map(1);
            ZXN_NEXTREGA(REG_MMU1, hills.page);
            s = SP_PTR(0x2000);
        }
        s += hills.off + ((uint16_t)r << 7);
        t = SP_PTR(((uint16_t)y << 8) | VIEW_X);
        memcpy(t, s + first, 128 - first);
        t += 128 - first;
        if (first <= 64)
            memcpy(t, s, 64 + first);
        else {
            memcpy(t, s, 128);
            memcpy(t + 128, s, first - 64);
        }
        if (y >= 64) {
            ZXN_NEXTREGA(REG_MMU1, view_page - 1);
        } else {
            ZXN_NEXTREG(REG_MMU3, DB_PAGE_2);
        }
    }
    low_map(0);
}

/* It strikes from the sky down to the hills. */
static void bolt_draw(int16_t foot)
{
    static uint8_t row[16];
    uint8_t r, k;
    int16_t y;

    if (!bolt_was) {
        bolt_was = 1;
        bolt_x = 8 + (ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L) >> 1);
    }
    for (r = 0; r != 86; ++r) {
        y = foot - 86 + r;
        if (y < 0 || y >= VIEW_H_)
            continue;
        ZXN_NEXTREGA(REG_MMU3, bolt.page);
        memcpy(row, SP_PTR(0x6000) + bolt.off + ((uint16_t)r << 4), 16);
        ZXN_NEXTREG(REG_MMU3, DB_PAGE_2);
        low_map(y >= 64);
        for (k = 0; k != 16; ++k)
            if (row[k] != PIC_TRANSPARENT)
                SP_PTR(((uint16_t)y << 8) | (uint8_t)(VIEW_X + bolt_x))[k] = row[k];
        low_map(0);
    }
}

/* A colour for each row: 8 rows for each step from the horizon, at row h. */
static void rows_make(int16_t h)
{
    uint8_t y, *c = row_colours;
    int16_t d = h - 1;

    for (y = VIEW_H_; y; --y, --d)
        if (d >= 0)
            *c++ = SKY + (d > 127 ? 15 : (uint8_t)d >> 3);
        else
            *c++ = GROUND + (d < -56 ? 7 : (uint8_t)~d >> 3);
}

void sky_draw(void)
{
    static int16_t made;                /* the horizon of row_colours, and 1000 */
    int16_t p = cam.pitch, h;

    if (p >= ANGLE / 2)
        p -= ANGLE;
    h = 56 - ((p * 11) >> 4);           /* the row of the horizon: down is up */
    if (made != h + 1000) {
        made = h + 1000;
        rows_make(h);
    }
    sky_fill();
    if (game.room == 1)
        hills_draw(h - 18);
    if (!bolt_in)
        bolt_draw(h - 12);
    else
        bolt_was = 0;
}

void *view_frame(void)
{
    view_page = (shown ? PAGE_BUF_0 : PAGE_BUF_1) + 3;
    ZXN_NEXTREGA(REG_MMU0, view_page - 2);
    ZXN_NEXTREGA(REG_MMU1, view_page - 1);
    view_draw();
    return 0;
}

void *view_room(void)
{
    static uint8_t theme_now;           /* and 1; 0 before the first room.
        WORKAROUND(z88dk bank-static-local-init): the plain form starts it at 255,
        with no 1 added */
    uint8_t t = room_theme[game.room] + 1;

    view_changed();
    if (!theme_now) {
        colours_load(24, colours_common, 104);
        colours_load(SKY, outside, 24);
    }
    if (t != theme_now) {
        theme_now = t;
        colours_load(0, colours_theme[t - 1], 24);
    }
    return 0;
}

void *view_aim(void)
{
    touched_at = view_pick(aim_x > 191 ? 191 : aim_x, 111 - aim_y);
    return 0;
}
