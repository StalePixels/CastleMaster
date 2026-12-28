/* What the banks give each other. In main memory. */
#include "game.h"

camera_t cam;
text_t say;
char line[24];
uint16_t panel_text;
uint8_t eye, riddle_n;
uint8_t who_asked;                      /* prince or princess: once */
uint8_t loaded;                         /* a saved game came in */
uint8_t rules_level;                    /* of the spirits, for the panel */
uint8_t touched_at;
uint8_t command_now, tick_now;
uint8_t from_card[64];                  /* for the card: below 0xC000 */
pic_t hills, bolt, any_pic;
uint8_t row_colours[VIEW_H_];           /* of the sky and the ground */
