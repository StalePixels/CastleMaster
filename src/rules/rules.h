/* The rules of the game: where the player is, what moves, what the scripts of
 * the original do. They change the state and never the screen. docs/map.md has
 * the formats and the formulas.
 *
 * The same files build on a computer with HOST defined, where test/rules
 * compares them with the original.
 */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* --- the original's data ---------------------------------------------------
 *
 * ORIG(a) is the byte at address a of the original. On the Next it works for
 * 0xC800 to 0xFFFF, while pages DB_PAGE and DB_PAGE + 1 are in slots 2 and 3. */
#ifdef HOST
extern uint8_t orig_mem[65536];
#define ORIG(a) (orig_mem + (uint16_t)(a))
#else
#define ORIG(a) ((uint8_t *)((uint16_t)(a) - 0x8800))
#endif

#define DB           ORIG(0xD29B)       /* the database of the rooms */
#define DB_ROOMS     0                  /* how many */
#define DB_START     3                  /* room, then place in it */
#define DB_STRENGTH  5
#define DB_SHADES    6                  /* 15 patterns of 4 rows */
#define DB_SCRIPTS   0x44               /* offset of the scripts for all rooms */
#define DB_SPEEDS    0x46               /* crawl, walk, run */
#define DB_SPIRITS   0x49
#define DB_FALL      0x4A               /* safe fall, for each unit of scale */
#define DB_STEP      0x4B               /* step up, the same */
#define DB_TURN      0x4C               /* of 5 degrees */
#define DB_TABLE     0x4F               /* an offset for each room */

typedef struct {
    uint8_t flags;                      /* type and OBJ_* */
    uint8_t pos[3];                     /* x, y (up), z */
    uint8_t dim[3];
    uint8_t id;
    uint8_t size;                       /* bytes, with colours and script */
} obj_t;

#define OBJ_TYPE     0x0F
#define OBJ_NEW      0x10               /* appeared in this pass */
#define OBJ_GONE     0x20               /* destroyed for good */
#define OBJ_HIDDEN   0x40
#define OBJ_AT_START 0x80               /* hidden when the game starts */

#define TYPE_PLACE   0
#define TYPE_BOX     1
#define TYPE_SPIRIT  2                  /* counts, but has no shape */
#define TYPE_RECT    3
#define TYPE_LINE    10                 /* and polygons of 3 to 5 points */

/* A room. */
typedef struct {
    uint8_t sky;                        /* low 4 bits: sky, high: ground. 0: inside */
    uint8_t objects;
    uint8_t id;
    uint8_t scripts[2];                 /* offset from here, low byte first */
    uint8_t scale;
    uint8_t attr;                       /* the original's colours */
    uint8_t name;
} room_t;

#define ROOM_COMMON  255                /* the objects that rooms share */

/* --- the state ------------------------------------------------------------*/

#define VARS 32
#define TURN 72                         /* 5 degrees each */

typedef struct {
    int16_t x, y, z;                    /* 1/64 of a unit. y is of the eyes */
    uint8_t pitch, yaw;                 /* 0 to 71. pitch grows downwards */
    uint8_t tall;                       /* 1 crawling, 2 upright */
    uint8_t room;
    uint8_t key_list[10];
    uint8_t spirit_power;               /* grows with time */
    uint8_t vars[VARS];                 /* 1 to 32 in the scripts: V_* here */
    uint8_t outside;                    /* off the 127 units of the room */
} game_t;

extern game_t game;

#define V_FLAGS      0                  /* 4 bytes: the flags 1 to 32 */
#define V_SEEN       4                  /* 5 bytes: a bit for each room seen */
#define V_SCORE      9                  /* 3 bytes, low byte first */
#define V_SPIRITS    27                 /* destroyed */
#define V_STRENGTH   28                 /* 0 to 24 */
#define V_SPEED      29                 /* 0 crawl, 1 walk, 2 run */
#define V_KEYS       30                 /* how many of the ten */
#define V_KEY        31                 /* the key that a script just gave */
#define FLAG_PRINCESS   0x80            /* in vars[3] */
#define FLAG_WON        0x40
#define FLAG_ROCK       0x20            /* the player goes where the rock goes */

/* Why the game is over: the original's number of the text. */
extern uint8_t over;
#define OVER_NONE       0
#define OVER_POWER      1
#define OVER_WEAK       2
#define OVER_CRUSHED    3
#define OVER_FALL       4
#define OVER_WON        5
#define OVER_QUIT       6

/* The room now. */
extern const obj_t *room_obj;           /* its objects, one after the other */
extern uint8_t room_objs;
extern const obj_t *common_obj;
extern uint8_t common_objs;
extern uint8_t room_scale, room_sky, room_attr, room_name;
extern uint8_t spirits_here;

/* What the picture must do after a pass. */
extern uint8_t show;
#define SHOW_VIEW    0x01               /* the player or an object moved */
#define SHOW_ROOM    0x02               /* another room */
#define SHOW_PANEL   0x04
#define SHOW_NAME    0x08               /* the name of the room again, after the text */
#define SHOW_MELT    0x10               /* melt into the new picture */
#define SHOW_JUMP    0x20               /* do not move the camera smoothly */
#define SHOW_LEVEL   0x40               /* the head goes level in steps */
#define SHOW_THINGS  0x80               /* an object came or went */

/* The pointer, in pixels of the view from its lower left corner. */
extern uint8_t aiming, sight;
extern uint8_t aim_x, aim_y;

/* The object that the player touches or points at. 0: none. */
extern uint8_t touched;

/* Tables that the game copies from the original at the start. */
extern uint8_t obj_bytes[16];           /* what a type has before its script */
extern uint8_t op_bytes[64];            /* the length of each script command */
extern int8_t sines[2 * (TURN + 1)];    /* sine and cosine, 64 is 1 */

/* --- the rules, in bank RULES ---------------------------------------------*/

void rules_new(void);                   /* a new game */
void rules_enter(uint8_t room, uint8_t place);
void rules_resume(void);                /* after a saved game */
void rules_begin(void);                 /* the start of a pass */
void rules_command(uint8_t code);       /* one CMD_* */
void rules_end(uint8_t tick);           /* the scripts. tick: ten seconds passed */
void rules_settle(void);                /* before a picture: crushed, weaker, a key */
uint8_t rules_falling(void);            /* does the fall when there is one to check */
void rules_second(void);                /* once a second */
uint8_t rules_power(void);              /* of the spirits, 0 to 63 on the panel */
extern uint8_t bolt_in;                 /* seconds to the next lightning */

/* The original's numbers of the commands. */
#define CMD_FORWARD   3
#define CMD_BACK      4
#define CMD_LEFT      5
#define CMD_RIGHT     6
#define CMD_UP        7
#define CMD_DOWN      8
#define CMD_CRAWL     9
#define CMD_WALK      10
#define CMD_RUN       11
#define CMD_LEVEL     12
#define CMD_ABOUT     13
#define CMD_SIGHT     21
#define CMD_THROW     22
#define CMD_AIM_RIGHT 23
#define CMD_AIM_LEFT  24
#define CMD_AIM_DOWN  25
#define CMD_AIM_UP    26
#define CMD_USE       27
#define CMD_AIM       30
#define CMD_INFO      41

extern uint8_t quarter;                 /* the shift key: turn by 90 degrees */

/* --- inside the bank ------------------------------------------------------*/

extern uint8_t trigger;                 /* what the scripts react to */
#define TRIG_MOVE   1
#define TRIG_USE    2
#define TRIG_THROW  4
#define TRIG_TIME   8
extern uint8_t blocked;                 /* the player walked into something */
extern uint8_t check_fall, check_crush;
extern uint8_t later_sound;             /* plays with the next picture */

#define WORD(p) ((uint16_t)((p)[0] | (uint16_t)(p)[1] << 8))
const room_t *room_find(uint8_t id);
obj_t *obj_find(uint8_t room, uint8_t id);  /* 0: this room and the common objects */
void rules_hurt(void);
uint8_t player_move(int16_t x, int16_t y, int16_t z, uint8_t flying);
void scripts_run(void);
void score_add(uint8_t low, uint8_t mid, uint8_t high);
int32_t mul_small(int16_t a, int8_t b);
int16_t round_div(int32_t a, int16_t b);
#define NEXT_OBJ(o) ((obj_t *)((uint8_t *)(o) + (o)->size))
#define UNITS(v) ((int16_t)((uint16_t)(v) << 6))
#define EYES() ((int16_t)(UNITS((uint8_t)(game.tall * room_scale) - 1) + 32))

/* --- what the rules ask for. The game has these in main memory ------------*/

void do_sound(uint8_t n);               /* 1 to 15 */
void do_text(uint8_t n);                /* on the panel; the original's number */
void do_riddle(uint8_t n);
void do_picture(void);
void do_wait(uint8_t frames);
uint8_t do_pick(void);                  /* the object under the pointer */
void do_throw(void);                    /* the rock flies */
void do_fall(void);                     /* the picture goes dark */

/* Numbers for do_text: from the table of 16 characters at 0x6CCC. */
#define TEXT_OUT_OF_REACH  7
#define TEXT_NO_EFFECT     8
#define TEXT_NO_ROOM       11
#define TEXT_TOO_WEAK      12
#define TEXT_CRAWL         13
#define TEXT_WALK          14
#define TEXT_RUN           15

#endif
