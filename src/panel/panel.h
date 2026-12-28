/* Inside bank panel. */
#ifndef PANEL_H
#define PANEL_H

#include "game.h"
#include "disk/pics.h"

#define BACK_DARK 200                   /* the night ramp's darkest colour */
#define INK_LIT   184                   /* gold, for what is chosen */
#define INK_DARK  1                     /* on parchment */

/* Draws a finished picture, or `rows` rows of it from row `from`, in one buffer. */
void art_draw(uint8_t buffer, uint8_t pic, uint8_t x, uint8_t y, uint8_t from, uint8_t rows);
void box_fill(uint8_t buffer, uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour);
void text_in(uint8_t buffer);           /* `say` */
/* `say`: a text of the original, n characters, in the view's hidden buffer. */
void view_text(uint16_t text, uint8_t n, uint8_t x, uint8_t y, uint8_t ink);
void digits_put(char *to, uint32_t v, uint8_t n);
void page_begin(void);                  /* an empty view on the hidden buffer */
void page_end(void);                    /* shows it, and makes both the same */
uint8_t save_game(void);                /* 0, or the text of the error, from 1 */
uint8_t load_game(void);
void name_ask(void);                    /* to file_name */
extern char file_name[14];
#define HIDDEN (shown ^ 1)

#endif
