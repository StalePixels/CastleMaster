/* The pages that are not the view: the player, the controls, the riddles. */
#include <string.h>
#include "panel.h"

#define STARS     0x70ED
#define HAND      '@'                   /* the original's hand that points */

static void hand(uint8_t x, uint8_t y, uint8_t on)
{
    uint8_t b;

    line[0] = 0;
    line[1] = HAND;
    say.text = 0;
    say.n = 1;
    say.x = VIEW_X + x;
    say.y = VIEW_Y + y;
    say.ink = 0;
    say.back = 0;
    for (b = 0; b != 2; ++b) {
        box_fill(b, VIEW_X + x, VIEW_Y + y, 9, 8, BACK_DARK + (y > 60));
        if (on)
            text_in(b);
    }
}

static void who_page(void)
{
    static const uint8_t rows[5] = { 25, 36, 47, 69, 80 };
    uint8_t i, princess = 0, c;

    page_begin();
    view_text(STARS, 19, 11, 10, 0);
    for (i = 0; i != 5; ++i)
        view_text(0x6858 + 21 * i, 20, 6, rows[i], 0);
    view_text(STARS, 19, 11, 99, 0);
    page_end();
    hand(33, 69, 1);
    for (;;) {
        c = key_new();
        if (c == 13)
            break;
        if ((c == '1' && princess) || (c == '2' && !princess)) {
            hand(33, princess ? 80 : 69, 0);
            princess ^= 1;
            hand(33, princess ? 80 : 69, 1);
            sound_play(3);
        }
    }
    sound_play(3);
    game.vars[3] = princess ? FLAG_PRINCESS : 0;
}

/* The controls page is a table of the original: a text, its row, its characters
 * and x. Entries 2 to 5 are what the player can choose. */
static void controls_page(void)
{
    static uint8_t table[42];
    uint8_t i, c, y[4], *p = table;

    orig_copy(table, 0xC897, sizeof table);
    page_begin();
    for (i = 0; i != 7; ++i, p += 6) {
        c = (uint8_t)((uint16_t)(p[2] | (uint16_t)p[3] << 8) - 0x6664) >> 1;
        view_text(p[0] | (uint16_t)p[1] << 8, p[5], p[4], c, 0);
    }
    page_end();
    for (i = 0; i != 4; ++i)
        y[i] = ((table[6 * (i + 1) + 2] | (uint16_t)table[6 * (i + 1) + 3] << 8) - 0x6664) >> 1;
    hand(4, y[joystick], 1);
    for (;;) {
        c = key_new();
        if (c == 13)
            break;
        if (c >= '1' && c < '5' && c - '1' != joystick) {
            hand(4, y[joystick], 0);
            joystick = c - '1';
            hand(4, y[joystick], 1);
            sound_play(3);
        }
    }
    sound_play(3);
}

void *front(void)
{
    if (who_asked)
        controls_page();
    else {
        who_asked = 1;
        who_page();
        controls_page();
    }
    return 0;
}

/* A riddle is on a sheet of parchment. Its texts have a place each, from the last
 * one. A length of 255 is a row of stars. */
void *riddle(void)
{
    static uint8_t data[160];
    uint16_t at;
    uint8_t n, x = 0, y = 0, k, *p = data;

    orig_copy(data, 0x6CAA + 2 * riddle_n, 2);
    at = data[0] | (uint16_t)data[1] << 8;
    orig_copy(data, at, sizeof data);
    for (y = 0; y != VIEW_H_; ++y) {
        /* clay colours: the rolls at the top and the bottom are round */
        k = y < 8 ? 2 + (y < 5 ? y : 8 - y) : y >= 104 ? 2 + (y < 108 ? y - 104 : 111 - y) : 7 - (y < 12 || y > 99);
        box_fill(HIDDEN, VIEW_X, VIEW_Y + y, VIEW_W, 1, 14 * 8 + k);
        if (y >= 8 && y < 104) {
            box_fill(HIDDEN, VIEW_X, VIEW_Y + y, 4 + (y * 7 & 3), 1, 14 * 8 + 3);
            box_fill(HIDDEN, VIEW_X + VIEW_W - 5 - (y * 5 & 3), VIEW_Y + y, 5 + (y * 5 & 3), 1, 14 * 8 + 3);
        }
    }
    y = 0;
    for (n = *p++; n; --n) {
        x += *p++;
        y += *p++;
        k = *p;
        if (k == 255) {
            ++p;
            view_text(STARS, 19, x, y, 3 * 8);
        } else {
            view_text(at + (uint16_t)(p - data) + 1, k, x, y, 3 * 8);
            p += k + 2;
        }
    }
    melt();
    while (keys_read())
        ;
    key_new();
    while (!key_new())
        ;
    return 0;
}

void digits_put(char *to, uint32_t v, uint8_t n)
{
    to += n;
    for (; n; --n) {
        *--to = '0' + (uint8_t)(v % 10);
        v /= 10;
    }
}
