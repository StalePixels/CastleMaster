/* The view: the room from the player's eyes, 192 x 112 pixels, on Layer 2.
 * It reads the state of the rules and never changes it. docs/map.md has the
 * formats of the shapes. */
#ifndef VIEW_H
#define VIEW_H

#include <stdint.h>
#include "rules/rules.h"

#define VIEW_W   192
#define VIEW_H_  112
#define VIEW_X   32                     /* its corner on Layer 2 */
#define VIEW_Y   32
#define VIEW_X_LAST 223
#define VIEW_Y_LAST 143

#define FINE     16                     /* steps of the camera in 5 degrees */
#define ANGLE    (TURN * FINE)

#define DB_PAGE_2 52
#define DB_PAGE  51                     /* the rooms' data, in slots 2 and 3 */
/* Tables on a 256-byte boundary. Six have the products of a coordinate, 0 to 127,
 * and the camera (view.c). They are in slot 3, behind the rooms' data. */
#define TAB_XX   0x7000
#define TAB_ZX   0x7100
#define TAB_XZ   0x7200
#define TAB_ZZ   0x7300
#define TAB_YY   0x7400
#define TAB_ZY   0x7500
/* In main memory, above the program. */
#define EDGE_A   0xB900                 /* x of the left or right edge, for each row */
#define EDGE_B   0xBA00

/* The camera. It goes from one position of the rules to the next. */
typedef struct {
    int16_t x, y, z;
    int16_t yaw, pitch;                 /* 0 to ANGLE - 1 */
} camera_t;

extern camera_t cam;

/* Draws the view to the hidden buffer. */
void view_draw(void);
extern uint8_t view_page;               /* of the hidden buffer: the page of row 64 */

/* The object that the pointer is on: the last polygon over it, from the farthest
 * to the nearest. 0: none. It draws nothing. */
uint8_t view_pick(uint8_t x, uint8_t y);

/* After objects came or went, or another room. */
void view_changed(void);

/* --- inside ---------------------------------------------------------------*/

#define MAX_THINGS 72                   /* objects in one room, with the common ones */
#define MAX_POINTS 12

extern const obj_t *things[MAX_THINGS]; /* from the farthest */
extern uint8_t sides[MAX_THINGS];       /* where the camera is, for each */
extern uint8_t mats[MAX_THINGS];        /* what each is made of */
extern uint8_t things_n;

#define SIDE_X_LOW  0x01                /* the camera is below the low x face */
#define SIDE_X_HIGH 0x02
#define SIDE_Y_LOW  0x04
#define SIDE_Y_HIGH 0x08
#define SIDE_Z_LOW  0x10
#define SIDE_Z_HIGH 0x20

void order_make(void);

/* A point of an object, in the camera's space. */
typedef struct {
    int16_t x, y, z;
    uint8_t out;                        /* OUT_*: the edges of the view it is past */
    uint8_t done;                       /* it is in on_x and on_y */
} point_t;

#define OUT_RIGHT 1
#define OUT_LEFT  2
#define OUT_TOP   4
#define OUT_LOW   8
#define OUT_ALL   15

typedef struct {
    int16_t x, y, z;
} corner_t;

/* What view.c and order.c share with the assembly of fast.c. */
extern uint8_t column_y[2];
extern int16_t column_at[2];
extern corner_t *clip_from, *clip_to;
extern uint8_t clip_n;
extern uint8_t order_waits[2 * MAX_THINGS], order_side;

extern point_t points[8];
extern uint8_t on_screen[16];           /* x of the 8 points, then y */
extern uint8_t some_out;                /* the edges that any point of a polygon is past */
/* Puts the points of `ring` in poly_x and poly_y. 0: none is in view, 1: done, 2: the
 * polygon must be cut first. */
#define PUT_NONE 0
#define PUT_DONE 1
#define PUT_CUT  2
#ifdef HOST
uint8_t poly_put(const uint8_t *ring, uint8_t n);
#else
uint8_t poly_put(const uint8_t *ring, uint8_t n) __z88dk_callee;
#endif
/* Fills all rows of the view, each with its colour in row_colours. */
void sky_fill(void);
extern uint8_t row_colours[VIEW_H_];
extern uint8_t all_out;                 /* the edges that all points are past */
extern uint8_t pitched, pitch_sin, pitch_cos, pitch_down;

extern uint8_t poly_x[2 * MAX_POINTS];  /* x, then y from the top */
#define poly_y (poly_x + MAX_POINTS)
extern uint8_t poly_n, poly_colour;
void poly_fill(void);

/* The colour of a face: the object's material, and the shade from the original's
 * pattern (1 to 15) and the way that the face looks. */
#define FACE_X   0
#define FACE_Y_LOW  1
#define FACE_Y_HIGH 2
#define FACE_Z   3
#define FACE_ANY 4
uint8_t paint(uint8_t mat, uint8_t pattern, uint8_t face);
uint8_t material(uint8_t room, uint8_t id);

void sky_draw(void);

#endif
