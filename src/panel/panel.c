/* The border picture and the panel under the view. */
#include <string.h>
#include "panel.h"

static pic_t art[PIC_COUNT];

static uint8_t *row_at(uint8_t buffer, uint8_t x, uint8_t y)
{
    ZXN_NEXTREGA(REG_MMU0, (buffer ? PAGE_BUF_1 : PAGE_BUF_0) + (y >> 5));
    return SP_PTR(((uint16_t)(y & 31) << 8) | x);
}

void art_draw(uint8_t buffer, uint8_t n, uint8_t x, uint8_t y, uint8_t from, uint8_t rows)
{
    const pic_t *p = &art[n];
    const uint8_t *s;
    uint8_t *t, w = (uint8_t)p->w, k;

    ZXN_NEXTREGA(REG_MMU1, p->page);
    s = SP_PTR(0x2000) + p->off + (uint16_t)w * from;
    for (; rows; --rows, ++y) {
        t = row_at(buffer, x, y);
        for (k = w; k; --k, ++s, ++t)
            if (*s != PIC_TRANSPARENT)
                *t = *s;
    }
}

void box_fill(uint8_t buffer, uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour)
{
    for (; h; --h, ++y)
        memset(row_at(buffer, x, y), colour, w);
}

static void glyph(uint8_t buffer, uint8_t c, uint8_t x, uint8_t y, uint8_t ink)
{
    const uint8_t *s;
    uint8_t *t, r, k;

    ZXN_NEXTREGA(REG_MMU1, art[PIC_FONT_MAIN].page);
    s = SP_PTR(0x2000) + art[PIC_FONT_MAIN].off + ((uint16_t)(uint8_t)(c - 32) << 6);
    for (r = 8; r; --r, ++y) {
        t = row_at(buffer, x, y);
        for (k = 8; k; --k, ++s, ++t)
            if (*s != PIC_TRANSPARENT)
                *t = ink ? ink + ((*s - 188) >> 1) : *s;
    }
}

/* A text has a first byte: 1 moves it by half a character, and it then has one
 * character less. A character takes 9 pixels. */
void text_in(uint8_t buffer)
{
    static char room[24];
    const char *p = line;
    uint8_t n = say.n, x = say.x, c;

    if (say.text) {
        orig_copy(room, say.text, n + 1);
        p = room;
    }
    if (say.back)
        box_fill(buffer, x, say.y, n * 9, 8, say.back);
    if (*p++) {
        --n;
        x += 5;
    }
    for (; n; --n, x += 9) {
        c = *p++;
        if (c > 32 && c < 91)
            glyph(buffer, c, x, say.y, say.ink);
    }
}

void view_text(uint16_t text, uint8_t n, uint8_t x, uint8_t y, uint8_t ink)
{
    say.text = text;
    say.n = n;
    say.x = VIEW_X + x;
    say.y = VIEW_Y + y;
    say.ink = ink;
    say.back = 0;
    text_in(HIDDEN);
}

void *panel_name(void)
{
    say.text = panel_text;
    say.n = 15;
    say.x = 88;
    say.y = 176;
    say.ink = 0;
    say.back = BACK_DARK;
    text_in(0);
    text_in(1);
    return 0;
}

static void copy_frame(uint8_t buffer)
{
    uint8_t n;

    for (n = 0; n != 6; ++n) {
        ZXN_NEXTREGA(REG_MMU1, art[PIC_FRAME_SCREEN].page + n);
        ZXN_NEXTREGA(REG_MMU0, (buffer ? PAGE_BUF_1 : PAGE_BUF_0) + n);
        memcpy(SP_PTR(0x0000), SP_PTR(0x2000), 0x2000);
    }
}

void *panel_all(void)
{
    copy_frame(0);
    copy_frame(1);
    panel_update();
    return 0;
}

static void strength_draw(uint8_t b)
{
    uint8_t s = game.vars[V_STRENGTH], x = 5, d = 58, n, down;

    art_draw(b, PIC_PANEL_STRENGTH_BACK, 32, 151, 0, 15);
    down = s < 4 ? 4 - s : 0;
    art_draw(b, PIC_PANEL_BAR, 32, 157 + down, 0, 3);
    /* A weight for each 4. The outer one can be smaller. */
    n = s & 3;
    if (n) {
        art_draw(b, PIC_PANEL_WEIGHTS, 32 + x, 151 + down, (4 - n) * 15, 15);
        art_draw(b, PIC_PANEL_WEIGHTS, 32 + x + d, 151 + down, (4 - n) * 15, 15);
        x += 3;
        d -= 6;
    }
    for (n = s >> 2; n; --n, x += 3, d -= 6) {
        art_draw(b, PIC_PANEL_WEIGHTS, 32 + x, 151 + down, 0, 15);
        art_draw(b, PIC_PANEL_WEIGHTS, 32 + x + d, 151 + down, 0, 15);
    }
}

/* The eye moves with each command, so it has its own way. */
void *panel_eye(void)
{
    art_draw(0, PIC_PANEL_EYE, 200, 158, eye * 5, 5);
    art_draw(1, PIC_PANEL_EYE, 200, 158, eye * 5, 5);
    return 0;
}

void *panel_update(void)
{
    uint8_t b, k;

    for (b = 0; b != 2; ++b) {
        art_draw(b, PIC_PANEL_KEYS_BACK, 32, 173, 0, 14);
        for (k = 0; k != game.vars[V_KEYS]; ++k)
            art_draw(b, PIC_PANEL_KEY, 66 - k * 3, 173, 0, 14);
        strength_draw(b);
        art_draw(b, PIC_PANEL_SPIRITS_BACK, 112, 152, 0, 8);
        k = rules_level;
        if (k < 48)
            art_draw(b, PIC_PANEL_SPIRITS_MARKER, 113 + k, 152, 0, 8);
        art_draw(b, PIC_PANEL_EYE, 200, 158, eye * 5, 5);
    }
    return 0;
}

/* --- the start --------------------------------------------------------------*/

static uint8_t pattern[256];

static void pattern_send(uint8_t n)
{
    uint16_t i;

    IO_SPRITE_SLOT = n;
    for (i = 0; i != 256; ++i)
        IO_SPRITE_PATTERN = pattern[i];
}

/* 16 pixels wide, `rows` rows, from bits: what is lit, and around it when there is
 * a mask. A clear bit of the mask is not see-through. */
static void pattern_bits(uint8_t n, uint16_t lit, uint16_t mask, uint8_t rows, uint8_t light)
{
    static uint8_t a[18], m[18];
    uint8_t r, k, *t = pattern;
    uint16_t v, w;

    memset(pattern, PIC_TRANSPARENT, sizeof pattern);
    orig_copy(a, lit, rows * 2);
    if (mask)
        orig_copy(m, mask, rows * 2);
    for (r = 0; r != rows * 2; r += 2) {
        v = (uint16_t)a[r] << 8 | a[r + 1];
        w = mask ? (uint16_t)m[r] << 8 | m[r + 1] : 0xFFFF;
        for (k = 16; k; --k, v <<= 1, w <<= 1, ++t)
            if (v & 0x8000)
                *t = light ? light - (r >> 1) : 139;
            else if (!(w & 0x8000))
                *t = BACK_DARK;
    }
    pattern_send(n);
}

/* The gate: a bar of 4 rows and then 20 rows of uprights, 48 pixels wide. */
static void gate_make(void)
{
    static uint8_t bar[12], side[40], shape[48][6];
    uint8_t r, c, x, y, v, s, *t;

    orig_copy(bar, 0xCFEC, 12);
    orig_copy(side, 0xCFF8, 40);
    for (r = 0; r != 48; ++r) {
        s = r % 24;
        if (s < 4)
            for (c = 0; c != 6; ++c)
                shape[r][c] = bar[s * 3 + c % 3];
        else {
            memset(shape[r], 0, 6);
            shape[r][0] = side[(s - 4) * 2];
            shape[r][5] = side[(s - 4) * 2 + 1];
        }
    }
    for (r = 0; r != 3; ++r)
        for (c = 0; c != 3; ++c) {
            t = pattern;
            for (y = 0; y != 16; ++y)
                for (x = 0; x != 16; ++x, ++t) {
                    s = (r << 4) + y;
                    v = shape[s][(c << 1) + (x >> 3)] >> (7 - (x & 7)) & 1;
                    s %= 24;
                    /* wrought iron: a bar has its light on top */
                    *t = v ? s < 4 ? 136 - s : 134 - (x & 1) : s < 4 ? BACK_DARK + 1 : PIC_TRANSPARENT;
                }
            pattern_send(PAT_GATE + r * 3 + c);
        }
}

void *art_load(void)
{
    static const uint16_t rocks[4] = { 0x80B5, 0x813B, 0x81FB, 0x8299 };
    static const uint8_t rock_rows[4] = { 4, 5, 4, 3 };
    uint8_t n, k, r, *t;
    const uint8_t *s;

    for (n = 0; n != PIC_COUNT; ++n) {
        pic_get(n, &any_pic);           /* it maps MMU7, so to main memory first */
        memcpy(&art[n], &any_pic, sizeof(pic_t));
    }
    memcpy(&hills, &art[PIC_SCENE_MOUNTAINS], sizeof hills);
    memcpy(&bolt, &art[PIC_SCENE_BOLT], sizeof bolt);
    ZXN_NEXTREG(REG_SPRITE_LAYER_SYSTEM, 0x43); /* on, also over the border; the first is on top */
    ZXN_NEXTREG(REG_SPRITE_TRANSPARENCY_INDEX, PIC_TRANSPARENT);
    for (n = 0; n != 128; ++n)
        sprite_off(n);
    gate_off();
    for (n = 0; n != 4; ++n)            /* the flag: 24 x 9 in 2 sprites */
        for (k = 0; k != 2; ++k) {
            memset(pattern, PIC_TRANSPARENT, sizeof pattern);
            ZXN_NEXTREGA(REG_MMU1, art[PIC_PANEL_FLAG].page);
            s = SP_PTR(0x2000) + art[PIC_PANEL_FLAG].off + (uint16_t)n * 216 + (k << 4);
            for (r = 9, t = pattern; r; --r, s += 24, t += 16)
                memcpy(t, s, k ? 8 : 16);
            pattern_send(PAT_FLAG + n * 2 + k);
        }
    pattern_bits(PAT_POINTER, 0x7FF7, 0x7F55, 9, 0);
    memset(pattern, PIC_TRANSPARENT, sizeof pattern);
    for (n = 1; n != 4; ++n)            /* the sight: a cross of 7 with no middle */
        pattern[51 - n] = pattern[51 + n] = pattern[51 - (n << 4)] = pattern[51 + (n << 4)] = 139;
    pattern_send(PAT_SIGHT);
    for (n = 0; n != 4; ++n)
        pattern_bits(PAT_ROCK + n, rocks[n], 0, rock_rows[n], 136);
    gate_make();
    return 0;
}

void *panel_first(void)
{
    copy_frame(1);
    copy_frame(0);
    return 0;
}

/* --- from one picture to the next -------------------------------------------*/

/* Every fourth pixel of a row of the view, from slot 1 to slot 0: `at` is the place in
 * slot 0. In C: for (k = 48; k; --k, at += 4) *at = at[0x2000]; */
static void melt_row(uint8_t *at) __naked __z88dk_fastcall
{
    (void)at;
__asm
    ld b, 48
    ld d, h
    ld e, l
    set 5, h
mr_next:
    ld a, (hl)
    ld (de), a
    ld a, l
    add a, 4
    ld l, a
    ld e, a
    djnz mr_next
    ret
__endasm;
}

/* A quarter of the pixels at a time. Each row starts at another of its 4 columns. */
void *melt(void)
{
    uint8_t pass, y, x, from = HIDDEN ? PAGE_BUF_1 : PAGE_BUF_0, to = shown ? PAGE_BUF_1 : PAGE_BUF_0;

    for (pass = 4; pass; --pass) {
        wait_frame();
        for (y = VIEW_Y; y != VIEW_Y + VIEW_H_; ++y) {
            x = VIEW_X + ((uint8_t)(pass + (y << 1) + ((y & 2) >> 1)) & 3);
            ZXN_NEXTREGA(REG_MMU0, to + (y >> 5));
            ZXN_NEXTREGA(REG_MMU1, from + (y >> 5));
            melt_row(SP_PTR(((uint16_t)(y & 31) << 8) | x));
        }
    }
    return 0;
}

void *view_black(void)
{
    box_fill(HIDDEN, VIEW_X, VIEW_Y, VIEW_W, VIEW_H_, 0);
    return 0;
}

void page_begin(void)
{
    uint8_t y;

    for (y = 0; y != VIEW_H_; ++y)      /* night, a little lighter at the bottom */
        box_fill(HIDDEN, VIEW_X, VIEW_Y + y, VIEW_W, 1, BACK_DARK + (y > 60) + (y > 95));
}

void page_end(void)
{
    melt();
}
