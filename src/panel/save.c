/* Saving a game in a file, in the folder of the program. The file has the state,
 * then a byte for the flags of each object in the game. */
#include <string.h>
#include <arch/zxn/esxdos.h>
#include <errno.h>
#include "panel.h"

char file_name[14];

#define MARK 0x4D43                     /* CM */
/* The original's texts for a disc: 15 bytes each, from 1 here. */
#define ERR_NOT_READY 1
#define ERR_NAME      3
#define ERR_NOT_FOUND 4
#define ERR_FULL      5
#define ERR_DISC      7
#define ERR_FILE      8

void name_ask(void)
{
    uint8_t n = 0, c, b, k;

    page_begin();
    view_text(0x7C5B, 13, 39, 34, 0);
    page_end();
    memset(file_name, 0, sizeof file_name);
    for (;;) {
        line[0] = 0;
        for (k = 0; k != 13; ++k)
            line[k + 1] = k < n ? file_name[k] : k == n ? '#' : ' ';
        say.text = 0;
        say.n = 13;
        say.x = VIEW_X + 39;
        say.y = VIEW_Y + 54;
        say.ink = 0;
        say.back = BACK_DARK;
        for (b = 0; b != 2; ++b)
            text_in(b);
        do
            c = key_new();
        while (!c);
        if (c == 13 && n)
            return;
        if (key_n == 2 && key_codes[0] == 0x7F && key_codes[1] == '0') {
            if (n)
                file_name[--n] = 0;
            continue;
        }
        if (key_n == 2 && ((key_codes[0] == 0x1B && key_codes[1] == 'M') || (key_codes[1] == 0x1B && key_codes[0] == 'M')))
            c = '.';
        if (n < 12 && c > 32 && c < 91)
            file_name[n++] = c;
    }
}

#define BLOCK sizeof from_card

/* The flags of all objects, a block at a time. */
static uint8_t objects(uint8_t f, uint8_t load)
{
    const uint8_t *t = DB + DB_TABLE;
    uint8_t rooms, k, n = 0;
    obj_t *o;
    const room_t *r;
    uint16_t left = 0;

    for (rooms = 0; rooms != DB[DB_ROOMS]; ++rooms)
        left += ((const room_t *)(DB + WORD(t + 2 * rooms)))->objects;
    if (load) {
        n = left > BLOCK ? BLOCK : (uint8_t)left;
        map_files();
        k = esx_f_read(f, from_card, n) != n;
        map_game();
        if (k)
            return ERR_DISC;
        n = 0;
    }
    for (rooms = DB[DB_ROOMS]; rooms; --rooms, t += 2) {
        r = (const room_t *)(DB + WORD(t));
        o = (obj_t *)(r + 1);
        for (k = r->objects; k; --k, o = NEXT_OBJ(o)) {
            if (load)
                o->flags = from_card[n];
            else
                from_card[n] = o->flags;
            --left;
            if (++n == BLOCK || !left) {
                uint8_t part = n, bad;
                if (load)
                    part = left > BLOCK ? BLOCK : (uint8_t)left;
                if (part) {
                    map_files();
                    bad = load ? esx_f_read(f, from_card, part) != part : esx_f_write(f, from_card, part) != part;
                    map_game();
                    if (bad)
                        return load ? ERR_DISC : ERR_FULL;
                }
                n = 0;
            }
        }
    }
    return 0;
}

static uint8_t open_file(uint8_t mode, uint8_t *error)
{
    uint8_t f;

    strcpy(line, file_name);            /* a name for the card is in main memory */
    map_files();
    f = esx_f_open(line, mode);
    map_game();
    if (f == 255)
        *error = mode & ESX_MODE_WRITE ? ERR_NAME : ERR_NOT_FOUND;
    return f;
}

uint8_t save_game(void)
{
    uint8_t error = 0, f = open_file(ESX_MODE_OPEN_CREAT_TRUNC | ESX_MODE_WRITE, &error);

    if (f == 255)
        return error;
    line[0] = (char)(MARK & 255);
    line[1] = MARK >> 8;
    map_files();
    if (esx_f_write(f, line, 2) != 2 || esx_f_write(f, &game, sizeof game) != sizeof game)
        error = ERR_FULL;
    map_game();
    if (!error)
        error = objects(f, 0);
    map_files();
    esx_f_close(f);
    map_game();
    return error;
}

uint8_t load_game(void)
{
    uint8_t error = 0, f = open_file(ESX_MODE_READ | ESX_MODE_OPEN_EXIST, &error);

    if (f == 255)
        return error;
    map_files();
    if (esx_f_read(f, line, 2) != 2 || (uint8_t)line[0] != (MARK & 255) || (uint8_t)line[1] != MARK >> 8)
        error = ERR_FILE;
    else if (esx_f_read(f, &game, sizeof game) != sizeof game)
        error = ERR_DISC;
    map_game();
    if (!error) {
        error = objects(f, 1);
        loaded = 1;
    }
    map_files();
    esx_f_close(f);
    map_game();
    return error;
}
