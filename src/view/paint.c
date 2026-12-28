/* The colour of a face: what the object is made of, how dense the original's
 * pattern is, and the way that the face looks. The light comes from above and
 * from the low z side. */
#include "view.h"
#include "material.h"

extern const uint8_t room_things[];
extern const uint16_t room_things_at[34];

/* The shade for the 15 patterns: 0, 25, 50, 75 and 100% of the pixels lit. */
static const uint8_t density[16] = { 1, 1, 6, 5, 4, 2, 5, 3, 3, 4, 5, 6, 5, 4, 3, 2 };
static const int8_t light[5] = { 0, -1, 1, 0, 0 };

uint8_t material(uint8_t room, uint8_t id)
{
    const uint8_t *p;
    uint8_t n, head;

    if (id >= 128)
        room = 0;
    p = room_things + room_things_at[room];
    while ((head = *p++) != 0)
        for (n = head >> 4; n; --n)
            if (*p++ == id)
                return head & 15;
    return room ? MAT_WOOD : MAT_WALL;
}

#ifdef HOST
extern uint8_t paint_pattern;           /* the test compares patterns */
#endif

uint8_t paint(uint8_t mat, uint8_t pattern, uint8_t face)
{
    int8_t s = density[pattern] + light[face];

#ifdef HOST
    paint_pattern = pattern;
#endif

    if (mat == MAT_FLOOR || mat == MAT_CEILING)
        s = density[pattern];           /* seen from one side only */
    return (uint8_t)(mat << 3) + (s < 0 ? 0 : s > 7 ? 7 : s);
}
