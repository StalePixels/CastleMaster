/* The status page, and the texts after a game. */
#include <string.h>
#include "panel.h"

#define TEXTS       0x6CBC              /* 16 bytes each */
#define COLLECTED   0x7C2B
#define DESTROYED   0x7C3B
#define SCORE       0x7C4B
#define SAY_AGAIN   50

/* `line` gets one of the original's lines, with its number in it. */
static void number_line(uint16_t text)
{
    uint32_t v;
    uint8_t n;

    orig_copy(line, text, 16);
    if (text == SCORE) {
        v = game.vars[V_SCORE] | (uint16_t)game.vars[V_SCORE + 1] << 8 | (uint32_t)game.vars[V_SCORE + 2] << 16;
        digits_put(line + 8, v, 7);
        return;
    }
    n = text == COLLECTED ? game.vars[V_KEYS] : game.vars[V_SPIRITS];
    digits_put(line + 2, n, 2);
    if (line[2] == '0')
        line[2] = ' ';
}

static void number_text(uint16_t text, uint8_t x, uint8_t y)
{
    number_line(text);
    view_text(0, 15, x, y, 0);
}

static void info_draw(uint8_t key)
{
    static uint8_t names[10];
    uint8_t s = game.vars[V_STRENGTH];

    page_begin();
    view_text(0x70ED, 19, 11, 9, 0);
    view_text(0x7C00, 20, 6, 24, 0);
    view_text(0x7C15, 4, 13, 45, 0);
    if (key) {
        orig_copy(names, 0xC429, 10);
        view_text(TEXTS + 16 * names[game.key_list[key - 1]], 15, 57, 45, INK_LIT);
    } else
        number_text(COLLECTED, 57, 45);
    view_text(0x7C1A, 7, 4, 56, 0);
    number_text(DESTROYED, 67, 56);
    view_text(0x7C22, 8, 13, 67, 0);
    view_text(0x709C + 11 * (s ? (uint8_t)(s - 1) >> 2 : 0), 9, 103, 67, 0);
    number_text(SCORE, 35, 78);
    view_text(0x70ED, 19, 11, 96, 0);
    page_end();
}

/* Shows a text over the page and waits for R or C. 1: try again. */
static uint8_t trouble(uint8_t error)
{
    uint8_t c;

    page_begin();
    view_text(0x740A + 15 * (error - 1), 14, 39, 34, 0);
    view_text(0x7491, 14, 39, 56, 0);
    page_end();
    do
        c = key_new();
    while (c != 'R' && c != 'C');
    return c == 'R';
}

void *info(void)
{
    uint8_t c, key = 0, error;

    playing = 0;
    info_draw(0);
    for (;;) {
        c = key_new();
        if (!c)
            continue;
        if (c == 'K' && game.vars[V_KEYS]) {
            if (++key > game.vars[V_KEYS])
                key = 0;
            info_draw(key);
            continue;
        }
        if (c == 'Q') {
            over = OVER_QUIT;
            break;
        }
        if (c == 'S' || c == 'L') {
            name_ask();
            do
                error = c == 'S' ? save_game() : load_game();
            while (error && trouble(error));
        }
        break;
    }
    playing = 1;
    show |= SHOW_VIEW | SHOW_ROOM | SHOW_PANEL | SHOW_MELT | SHOW_JUMP | SHOW_NAME;
    return 0;
}

/* After a game: the score, the keys, the spirits and why it is over, in turn, until
 * a key. */
void *over_page(void)
{
    uint8_t n = 0;
    static const uint16_t texts[3] = { SCORE, COLLECTED, DESTROYED };

    for (;;) {
        if (n < 3) {
            number_line(texts[n]);
            panel_text = 0;
        } else
            panel_text = TEXTS + 16 * over;
        panel_name();
        if (++n == 4)
            n = 0;
        pause_left = SAY_AGAIN;
        while (pause_left)
            if (key_new()) {
                sound_play(3);
                return 0;
            }
    }
}
