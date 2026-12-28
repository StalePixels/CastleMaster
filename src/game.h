/* What the parts of the program share: the pages, the frame clock, the keys, the
 * drawing on Layer 2, and the functions of each bank. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <arch/zxn.h>
#include "mem/mem.h"
#include "spooge.h"
#include "rules/rules.h"
#include "view/view.h"

/* --- pages -----------------------------------------------------------------
 *
 *  18 to 23   Layer 2, buffer 0
 *  44         which planes keep the objects of a room apart (view/order.c)
 *  32 to 37   code banks 16 rules, 17 view, 18 panel
 *  48 to 52   the original's program and data, from 0x6800
 *  53         its border screen
 *  56 to 61   Layer 2, buffer 1
 *  62 to 67   the border picture, finished
 *  68 to 70   the pictures of the panel, finished
 */
#define PAGE_CODE    DATA_CODE
#define PAGE_BUF_0   18
#define PAGE_BUF_1   56
#define PAGE_APART   44
#define BANK_RULES   16
#define BANK_VIEW    17
#define BANK_PANEL   18

#define CODE_AT      0x6800
/* An address of the original, while its page is in slot 1. */
#define CODE_PAGE(a) ((uint8_t)(PAGE_CODE + (((a) - CODE_AT) >> 13)))
#define IN_SLOT_1(a) ((uint8_t *)(0x2000 + (((a) - CODE_AT) & 0x1FFF)))

/* --- system.c, main memory -------------------------------------------------*/

extern volatile uint8_t steps;          /* fiftieths of a second, at 50 and 60 Hz */
extern volatile uint8_t pause_left;     /* counts down to 0 at the same rate */
extern uint8_t shown;                   /* the buffer on the screen, 0 or 1 */
extern uint8_t playing;                 /* the clock of the game runs */

void system_start(void);
void map_files(void);                   /* before any call that reads the card */
void map_game(void);                    /* and after it */
void wait_frame(void);
void pause_for(uint8_t frames);
void flip(void);                        /* shows the hidden buffer */

/* Copies from the original's program, a <= 0x87FF or all in one page. */
void orig_copy(void *to, uint16_t a, uint16_t n);

extern uint8_t key_codes[5];            /* the original's characters */
extern uint8_t key_n;
extern uint8_t joystick;                /* 0 keys, 1 Sinclair, 2 Kempston, 3 cursor */
uint8_t keys_read(void);                /* the first key that is down, or 0 */
void keys_watch(void);                  /* during a step: remembers a new press */
uint8_t keys_taken(void);               /* the keys, or the press during the step */
uint8_t key_new(void);                  /* the same, once for each press */

/* --- sprites, main memory -------------------------------------------------*/

#define SPR_FLAG     0                  /* 2 of them */
#define SPR_POINTER  2
#define SPR_ROCK     3
#define SPR_GATE     8                  /* 96 of them */
#define PAT_FLAG     0                  /* 4 frames of 2 */
#define PAT_POINTER  8
#define PAT_SIGHT    9
#define PAT_ROCK     10
#define PAT_GATE     14                 /* 3 rows of 3 */
void sprite_put(uint8_t n, uint16_t x, uint8_t y, uint8_t pattern);
void sprite_off(uint8_t n);
void gate_at(uint8_t up);               /* rows that the gate is up, 0 to 112 */
void gate_off(void);

/* --- bank panel ------------------------------------------------------------
 *
 * The arguments are in main memory, because a far call takes one pointer. */
typedef struct {
    uint16_t text;                      /* an address of the original, or 0: line */
    uint8_t n;                          /* characters with the first byte */
    uint8_t x, y;                       /* on Layer 2 */
    uint8_t ink;                        /* 0: the font's own colours */
    uint8_t back;                       /* 0: leaves what is behind it */
} text_t;

extern text_t say;
extern char line[24];                   /* a text that the program makes */

void *art_load(void);                   /* sprites and tables, once */
void *panel_all(void);                  /* the border and the panel, both buffers */
void *panel_eye(void);
void *panel_update(void);               /* keys, strength, spirits, the eye */
void *panel_name(void);                 /* panel_text to the name line */
void *front(void);                      /* prince or princess, then the controls */
void *info(void);                       /* the status page, save and load */
void *over_page(void);                  /* the texts after a game */
void *riddle(void);                     /* riddle_n */
void *melt(void);                       /* the hidden view into the one on the screen */
void *view_black(void);                 /* the hidden view */

void *panel_first(void);                /* from the loading screen to the border */

extern uint16_t panel_text;
extern uint8_t eye, riddle_n, who_asked, loaded, rules_level, touched_at, command_now, tick_now;
extern uint8_t from_card[64];
extern pic_t hills, bolt, any_pic;

/* --- bank rules: calls.c ---------------------------------------------------*/

void *go_begin(void);
void *go_falling(void);
void *go_settle(void);
void *go_second(void);
void *go_new(void);
void *go_do(void);
void *go_finish(void);
void *go_loaded(void);
void *go_power(void);                   /* rules_power, as a number */
/* go_do takes command_now, go_finish tick_now. */

/* --- bank view ------------------------------------------------------------*/

void *view_frame(void);                 /* view_draw on the hidden buffer */
void *view_room(void);                  /* view_changed, and the palette of the room */
void *view_aim(void);                   /* view_pick at aim_x, aim_y to touched_at */

/* --- sound, main memory ---------------------------------------------------*/

void sound_start(void);
void sound_play(uint8_t n);             /* 1 to 15 */
void sound_stop(void);

/* --- play.c ---------------------------------------------------------------*/

void play(void);

#define RULES(f)  sp_far16(f, SP_BANK16(BANK_RULES))
#define VIEW(f)   sp_far16(f, SP_BANK16(BANK_VIEW))
#define PANEL(f)  sp_far16(f, SP_BANK16(BANK_PANEL))

#endif
