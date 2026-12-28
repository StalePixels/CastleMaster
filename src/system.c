/* The clock, the pages, the keys and the sprites. In main memory. */
#include <string.h>
#include <intrinsic.h>
#include <z80.h>
#include "game.h"
#include "irq/irq.h"

#define VECTORS 0xBB00

volatile uint8_t steps, pause_left;
uint8_t shown, playing;
static uint8_t is_60, sixth, tenths;
static volatile uint8_t frames;
static uint8_t flag_at, flag_wait;

/* Once a frame. It changes no MMU slot. */
static void frame(void)
{
    ++frames;
    if (is_60 && ++sixth == 6) {
        sixth = 0;
        return;
    }
    ++steps;
    if (pause_left)
        --pause_left;
    if (!--flag_wait) {
        flag_wait = 8;
        flag_at = (flag_at + 2) & 6;
        if (playing) {
            sprite_put(SPR_FLAG, 264, 37, PAT_FLAG + flag_at);
            sprite_put(SPR_FLAG + 1, 280, 37, PAT_FLAG + 1 + flag_at);
        }
    }
}

void system_start(void)
{
    is_60 = sp_video_is_60hz();
    flag_wait = 1;
    map_game();
    sp_irq_im2_on(SP_PTR(VECTORS), frame);
}

void map_files(void)
{
    ZXN_NEXTREG(REG_MMU0, 0xFF);
    ZXN_NEXTREG(REG_MMU1, 0xFF);
    ZXN_NEXTREG(REG_MMU2, 10);
    ZXN_NEXTREG(REG_MMU3, 11);
}

void map_game(void)
{
    ZXN_NEXTREG(REG_MMU2, DB_PAGE);
    ZXN_NEXTREG(REG_MMU3, DB_PAGE_2);
}

void wait_frame(void)
{
    uint8_t f = frames;

    while (f == frames)
        ;
}

void pause_for(uint8_t n)
{
    pause_left = n;
    while (pause_left)
        ;
}

void flip(void)
{
    wait_frame();
    shown ^= 1;
    ZXN_NEXTREGA(REG_LAYER_2_RAM_BANK, shown ? PAGE_BUF_1 / 2 : PAGE_BUF_0 / 2);
}

void orig_copy(void *to, uint16_t a, uint16_t n)
{
    uint8_t *t = to, old = ZXN_READ_REG(REG_MMU1);
    uint16_t part;

    while (n) {
        ZXN_WRITE_REG(REG_MMU1, CODE_PAGE(a));
        part = 0x2000 - ((a - CODE_AT) & 0x1FFF);
        if (part > n)
            part = n;
        memcpy(t, IN_SLOT_1(a), part);
        t += part;
        a += part;
        n -= part;
    }
    ZXN_WRITE_REG(REG_MMU1, old);
}

/* --- keys ------------------------------------------------------------------
 *
 * As the original: all keys that are down, up to 5, in the order of the half
 * rows, as the characters of its table. The joystick gives 0x91 to 0x95. */
uint8_t key_codes[5];
uint8_t key_n, joystick;
static uint8_t key_table[40];
static uint8_t key_last;

static void key_add(uint8_t c)
{
    if (key_n != 5)
        key_codes[key_n++] = c;
}

uint8_t keys_read(void)
{
    static const uint16_t rows[8] = { 0xFEFE, 0xFDFE, 0xFBFE, 0xF7FE, 0xEFFE, 0xDFFE, 0xBFFE, 0x7FFE };
    uint8_t r, b, v, c;
    const uint8_t *t = key_table;

    if (!key_table[0])
        orig_copy(key_table, 0xC1C1, sizeof key_table);
    key_n = 0;
    quarter = 0;
    for (r = 0; r != 8; ++r) {
        v = ~z80_inp(rows[r]) & 0x1F;
        for (b = 5; b; --b, v >>= 1, ++t)
            if (v & 1) {
                c = *t;
                if (c == 0x7F)
                    quarter = 1;        /* CAPS SHIFT */
                key_add(c);
            }
    }
    if (joystick == 2) {
        v = z80_inp(0x001F);
        if (v & 0x10)
            key_add(0x95);
        if (v & 8)
            key_add(0x91);
        if (v & 4)
            key_add(0x92);
        if (v & 2)
            key_add(0x93);
        if (v & 1)
            key_add(0x94);
    }
    return key_n ? key_codes[0] : 0;
}

static uint8_t watched[5], watched_n, watch_was;

void keys_watch(void)
{
    uint8_t c = keys_read();

    if (c && c != watch_was) {
        memcpy(watched, key_codes, sizeof watched);
        watched_n = key_n;
    }
    watch_was = c;
}

uint8_t keys_taken(void)
{
    uint8_t c = keys_read(), n = watched_n;

    watched_n = 0;
    watch_was = c;
    if (c || !n)
        return c;
    memcpy(key_codes, watched, sizeof watched);
    key_n = n;
    for (c = 0; c != n; ++c)
        if (key_codes[c] == 0x7F)
            quarter = 1;
    return key_codes[0];
}

uint8_t key_new(void)
{
    uint8_t c = keys_read();

    if (c == 0x7F)
        c = key_n > 1 ? key_codes[1] : 0;
    if (c == key_last)
        return 0;
    key_last = c;
    return c;
}

/* --- sprites --------------------------------------------------------------*/

void sprite_put(uint8_t n, uint16_t x, uint8_t y, uint8_t pattern)
{
    uint8_t i = sp_irq_save();

    IO_SPRITE_SLOT = n;
    IO_SPRITE_ATTRIBUTE = (uint8_t)x;
    IO_SPRITE_ATTRIBUTE = y;
    IO_SPRITE_ATTRIBUTE = (uint8_t)(x >> 8);
    IO_SPRITE_ATTRIBUTE = 0x80 | pattern;
    sp_irq_restore(i);
}

void sprite_off(uint8_t n)
{
    uint8_t i = sp_irq_save();

    IO_SPRITE_SLOT = n;
    IO_SPRITE_ATTRIBUTE = 0;
    IO_SPRITE_ATTRIBUTE = 0;
    IO_SPRITE_ATTRIBUTE = 0;
    IO_SPRITE_ATTRIBUTE = 0;
    sp_irq_restore(i);
}

/* The gate is 12 x 8 sprites, from 3 x 3 patterns that repeat. The clip window
 * cuts it at the edges of the view. */
void gate_at(uint8_t up)
{
    uint8_t c, r, n = SPR_GATE, pc, pr = 2;
    int16_t y = VIEW_Y + 32 - 16 - up;

    playing = 0;
    ZXN_NEXTREG(REG_CLIP_WINDOW_CONTROL, 0x02);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, VIEW_X);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, VIEW_X_LAST);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, VIEW_Y);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, VIEW_Y_LAST);
    for (r = 0; r != 8; ++r, y += 16) {
        for (c = 0, pc = 0; c != 12; ++c, ++n) {
            if (y < 32)
                sprite_off(n);
            else
                sprite_put(n, VIEW_X + 32 + ((uint16_t)c << 4), (uint8_t)y, PAT_GATE + pr * 3 + pc);
            if (++pc == 3)
                pc = 0;
        }
        if (++pr == 3)
            pr = 0;
    }
}

void gate_off(void)
{
    uint8_t n;

    for (n = SPR_GATE; n != SPR_GATE + 96; ++n)
        sprite_off(n);
    ZXN_NEXTREG(REG_CLIP_WINDOW_CONTROL, 0x02);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, 0);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, 255);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, 0);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, 191);
}
