/* The order of the objects, from the farthest to the nearest.
 *
 * When a plane keeps two boxes apart, the one on the camera's side can hide the
 * other, and not the other way. A box goes to the list when all that it can hide
 * is there. The original compares in the same way, two neighbours at a time.
 *
 * APART(a)[b] has a bit for each plane that keeps a and b apart, in the places of
 * the SIDE_* bits: SIDE_X_LOW when a is above b on x, SIDE_X_HIGH when it is
 * below. The camera on the far side of a from b is a bit that sides[a] does not
 * have. So a can hide b when it is not 0 and has no bit in common with
 * sides[a]. It changes with the objects, and sides with the camera.
 */
#include "view.h"

const obj_t *things[MAX_THINGS];
uint8_t sides[MAX_THINGS];
uint8_t mats[MAX_THINGS];
uint8_t things_n;

static const obj_t *all[MAX_THINGS];
static uint8_t all_side[MAX_THINGS], all_mat[MAX_THINGS];
#ifdef HOST
static uint8_t apart_mem[MAX_THINGS * MAX_THINGS];
#define APART(a) (apart_mem + (uint16_t)(a) * MAX_THINGS)
#define APART_IN()
#define APART_OUT()
#else
/* In a page of its own, in slot 1 while this file uses it. The view puts its
 * buffer back there. */
#include "game.h"
#define APART(a) (SP_PTR(0x2000) + (uint16_t)(a) * MAX_THINGS)
#define APART_IN()  ZXN_NEXTREG(REG_MMU1, PAGE_APART)
#define APART_OUT() ZXN_NEXTREGA(REG_MMU1, view_page - 1)
#endif

static uint8_t low[3][MAX_THINGS], high[3][MAX_THINGS];

/* Where the camera is, for each object, in all_side. 1 when something changed.
 * low * 64 > c is low >= c / 64 + 1, and high * 64 < c is high < c / 64 rounded
 * up, so bytes are enough. */
static uint8_t sides_make(void)
{
    static uint8_t now[MAX_THINGS];
    const int16_t *c = &cam.x;
    const uint8_t *l, *h;
    uint8_t i, axis, bit = 1, above, below, change = 0, *s;
    int16_t v;

    for (i = 0; i != things_n; ++i)
        now[i] = 0;
    for (axis = 0; axis != 3; ++axis, bit <<= 2) {
        v = (c[axis] >> 6) + 1;
        above = v < 0 ? 0 : (uint8_t)v;
        v = (c[axis] + 63) >> 6;
        below = v < 0 ? 0 : (uint8_t)v;
        l = low[axis];
        h = high[axis];
        for (i = things_n, s = now; i; --i, ++s, ++l, ++h) {
            if (*l >= above)
                *s |= bit;
            if (*h < below)
                *s |= bit << 1;
        }
    }
    for (i = 0; i != things_n; ++i)
        if (all_side[i] != now[i]) {
            all_side[i] = now[i];
            change = 1;
        }
    return change;
}

static uint8_t collect(const obj_t *o, uint8_t n, uint8_t k)
{
    uint8_t t;

    for (; n; --n, o = NEXT_OBJ(o)) {
        t = o->flags & OBJ_TYPE;
        if ((o->flags & OBJ_HIDDEN) || t == TYPE_PLACE || t == TYPE_SPIRIT || t > 13)
            continue;
        if (k == MAX_THINGS)
            break;
        all[k++] = o;
    }
    return k;
}

void view_changed(void)
{
    uint8_t a, b, i, bits, n;

    /* The common objects, the walls and floors, come first. */
    n = collect(common_obj, common_objs, 0);
    n = collect(room_obj, room_objs, n);
    things_n = n;
    for (a = 0; a != n; ++a) {
        all_side[a] = 0xFF;             /* order_make has to work */
        all_mat[a] = material(game.room, all[a]->id);
        for (i = 0; i != 3; ++i) {
            low[i][a] = all[a]->pos[i];
            high[i][a] = all[a]->pos[i] + all[a]->dim[i];
        }
    }
    APART_IN();
    for (a = 0; a != n; ++a) {
        APART(a)[a] = 0;
        for (b = 0; b != a; ++b) {
            bits = 0;
            if (low[0][a] >= high[0][b])
                bits |= SIDE_X_LOW;
            if (low[0][b] >= high[0][a])
                bits |= SIDE_X_HIGH;
            if (low[1][a] >= high[1][b])
                bits |= SIDE_Y_LOW;
            if (low[1][b] >= high[1][a])
                bits |= SIDE_Y_HIGH;
            if (low[2][a] >= high[2][b])
                bits |= SIDE_Z_LOW;
            if (low[2][b] >= high[2][a])
                bits |= SIDE_Z_HIGH;
            APART(a)[b] = bits;
            APART(b)[a] = (uint8_t)((bits & 0x15) << 1) | (uint8_t)((bits & 0x2A) >> 1);
        }
    }
}

/* For each object: how many it can hide that are not in the list, or 255 when it is
 * there itself. Then, MAX_THINGS on, its side with the bits of each axis changed
 * over: APART(j)[i] is APART(i)[j] with the same change. */
uint8_t order_waits[2 * MAX_THINGS];
uint8_t order_side;

#ifdef HOST
static uint8_t order_count(const uint8_t *row)
{
    uint8_t j, n = 0;

    for (j = 0; j != things_n; ++j)
        n += row[j] && !(row[j] & order_side);
    return n;
}

static void order_drop(const uint8_t *row)
{
    uint8_t j;

    for (j = 0; j != things_n; ++j)
        if (row[j] && !(row[j] & order_waits[MAX_THINGS + j]) && order_waits[j] != 255)
            --order_waits[j];
}

static uint8_t order_free(void)
{
    uint8_t i;

    for (i = 0; i != things_n; ++i)
        if (!order_waits[i])
            return i;
    return 255;
}
#else
uint8_t order_count(const uint8_t *row) __z88dk_fastcall;
void order_drop(const uint8_t *row) __z88dk_fastcall;
uint8_t order_free(void);
#endif

void order_make(void)
{
    uint8_t i, k, s, n = things_n;

    if (!sides_make())
        return;
    APART_IN();
    for (i = 0; i != n; ++i) {
        s = all_side[i];
        order_side = s;
        order_waits[i] = order_count(APART(i));
        order_waits[MAX_THINGS + i] = (uint8_t)((s & 0x15) << 1) | (uint8_t)((s & 0x2A) >> 1);
    }
    for (k = 0; k != n; ++k) {
        i = order_free();
        if (i == 255)                   /* a ring: the first that is left */
            for (i = 0; order_waits[i] == 255; ++i)
                ;
        order_waits[i] = 255;
        things[k] = all[i];
        sides[k] = all_side[i];
        mats[k] = all_mat[i];
        order_drop(APART(i));
    }
    APART_OUT();
}
