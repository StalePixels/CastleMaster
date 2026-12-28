/* From the objects to polygons on the screen.
 *
 * All coordinates of the data are whole numbers from 0 to 127. So each frame
 * makes a table of 128 entries for each product of a coordinate and the camera,
 * and a point is a few additions.
 *
 * A point in the camera's space has x and y in units of its depth z: it is in
 * view when -z <= x <= z and -z <= y <= z. x is 0.625 of the true value, z is
 * half of it.
 */
#include <string.h>
#include "view.h"

#ifdef HOST
camera_t cam;
#endif

/* The tables: x of the view from x and z, the depth before the pitch from x and z,
 * y of the view and more depth from y. */
#ifdef HOST
static int16_t tables[6][128];
#define TAB(t) (tables[((t) - TAB_XX) >> 8])
#else
#define TAB(t) ((int16_t *)(t))
#endif

uint8_t pitch_sin, pitch_cos;           /* 256 is 1, as 255 */
uint8_t pitch_down, pitched;
point_t points[8];
uint8_t all_out;
uint8_t on_screen[16], some_out;

uint8_t poly_x[2 * MAX_POINTS];
uint8_t poly_n, poly_colour;

static uint8_t picking, pick_id, pick_x, pick_y;

/* A quarter of a turn, 255 is 1. */
extern const uint8_t quarter_sine[ANGLE / 4 + 1];

static uint8_t sine_neg;

static uint8_t sine(uint16_t a)         /* the size; sine_neg has the sign */
{
    if (a >= ANGLE)
        a -= ANGLE;
    sine_neg = 0;
    if (a >= ANGLE / 2) {
        a -= ANGLE / 2;
        sine_neg = 1;
    }
    if (a > ANGLE / 4)
        a = ANGLE / 2 - a;
    return quarter_sine[a];
}

extern int16_t tab_top, tab_down;
extern uint8_t tab_low[2];

#ifdef HOST
int16_t tab_top, tab_down;
uint8_t tab_low[2];
void tab_fill(int16_t *end)
{
    uint8_t n;
    int32_t v = (int32_t)tab_top * 256 + tab_low[1], step = (int32_t)tab_down * 256 + tab_low[0];

    for (n = 128; n; --n) {
        *--end = (int16_t)(v >> 8);
        v += step;
    }
}
#else
void tab_fill(int16_t *end) __z88dk_fastcall;
#endif

/* t[v] = (64 v - from) * factor / 256 * eighths / 8, or its negative */
static void tab_make(int16_t *t, int16_t from, uint8_t factor, uint8_t eighths, uint8_t neg)
{
    int16_t step = (uint16_t)factor * (uint8_t)(eighths << 3);
    int32_t top = (int32_t)(int16_t)(8128 - from) * step >> 6;

    if (neg)
        top = -top;
    else
        step = -step;
    tab_top = (int16_t)(top >> 8);
    tab_low[1] = (uint8_t)top;
    tab_down = step < 0 ? -(int16_t)((uint16_t)(-step + 255) >> 8) : (int16_t)((uint16_t)step >> 8);
    tab_low[0] = (uint8_t)step;
    tab_fill(t + 128);
}

static void camera_set(void)
{
    uint8_t s, c, sn, cn;

    s = sine(cam.yaw);
    sn = sine_neg;
    c = sine(cam.yaw + ANGLE / 4);
    cn = sine_neg;
    tab_make(TAB(TAB_XX), cam.x, c, 5, cn);
    tab_make(TAB(TAB_XZ), cam.z, s, 5, !sn);
    tab_make(TAB(TAB_ZX), cam.x, s, 4, sn);
    tab_make(TAB(TAB_ZZ), cam.z, c, 4, cn);
    pitch_sin = sine(cam.pitch);
    pitch_down = !sine_neg;
    pitch_cos = sine(cam.pitch + ANGLE / 4);        /* never upside down */
    pitched = pitch_sin != 0;
    tab_make(TAB(TAB_YY), cam.y, pitch_cos, 8, 0);
    if (pitched)
        tab_make(TAB(TAB_ZY), cam.y, pitch_sin, 4, pitch_down);
}

/* Point i of the object, from its place in the room. */
#ifdef HOST
static int16_t scale(int16_t v, uint8_t f)      /* v * f / 256 */
{
    return v < 0 ? -(int16_t)((uint16_t)-v * (uint32_t)f >> 8) : (int16_t)((uint16_t)v * (uint32_t)f >> 8);
}

void point(uint8_t i, uint8_t x, uint8_t y, uint8_t z)
{
    point_t *p = &points[i];
    int16_t vx = TAB(TAB_XX)[x] + TAB(TAB_XZ)[z];
    int16_t vz = TAB(TAB_ZX)[x] + TAB(TAB_ZZ)[z];
    int16_t vy = TAB(TAB_YY)[y], t;
    uint8_t c = 0;

    if (pitched) {
        t = scale(vz, pitch_sin) << 1;
        vz = scale(vz, pitch_cos) + TAB(TAB_ZY)[y];
        vy = pitch_down ? vy + t : vy - t;
    }
    if (vx > vz)
        c = OUT_RIGHT;
    if ((int16_t)(vx + vz) < 0)
        c |= OUT_LEFT;
    if (vy > vz)
        c |= OUT_TOP;
    if ((int16_t)(vy + vz) < 0)
        c |= OUT_LOW;
    p->x = vx;
    p->y = vy;
    p->z = vz;
    p->out = c;
    p->done = 0;
    all_out &= c;
}
#else
void point(uint8_t i, uint8_t x, uint8_t y, uint8_t z) __z88dk_callee;
#endif

/* Points i and i + 2: at x and z, on the two heights of column_y. column_at has
 * their y of the view when the camera is level. */
uint8_t column_y[2];
int16_t column_at[2];
#ifdef HOST
void column(uint8_t i, uint8_t x, uint8_t z)
{
    point(i, x, column_y[0], z);
    point(i + 2, x, column_y[1], z);
}
#else
void column(uint8_t i, uint8_t x, uint8_t z) __z88dk_callee;
#endif

/* The place on the screen of a point in view: proj_x, y, z to proj_sx, sy. */
extern int16_t proj[3];
#define proj_x proj[0]
#define proj_y proj[1]
#define proj_z proj[2]
extern uint8_t proj_sx, proj_sy;
void project(void);

#ifdef HOST
int16_t proj[3];
uint8_t proj_sx, proj_sy;
void project(void)
{
    int16_t a = 96, b = 56;

    if (proj_z > 0) {
        a += (int16_t)((96L * proj_x + (proj_x < 0 ? -proj_z : proj_z) / 2) / proj_z);
        b -= (int16_t)((56L * proj_y + (proj_y < 0 ? -proj_z : proj_z) / 2) / proj_z);
    }
    proj_sx = a < 0 ? 0 : a > 191 ? 191 : a;
    proj_sy = b < 0 ? 0 : b > 111 ? 111 : b;
}
#endif

/* The part of a polygon in view, one edge of the view at a time: clip_edge takes
 * clip_n points from clip_from, and leaves those of the part inside at clip_to. */
corner_t cut_room[2][MAX_POINTS];
corner_t *clip_from, *clip_to;
uint8_t clip_n;

#ifdef HOST
static int16_t inside_by(const corner_t *p, uint8_t edge)
{
    if (edge == OUT_RIGHT)
        return p->z - p->x;
    if (edge == OUT_LEFT)
        return p->z + p->x;
    if (edge == OUT_TOP)
        return p->z - p->y;
    return p->z + p->y;
}

/* Between a, inside by da, and b, outside by -db. The point is on the edge, so its
 * x or y is its depth: near the camera a unit is many pixels. */
static void cut(corner_t *to, const corner_t *a, const corner_t *b, int16_t da, int16_t db, uint8_t edge)
{
    int32_t at = (uint16_t)(((uint32_t)(uint16_t)da << 16) / ((uint32_t)(uint16_t)da + (uint16_t)-db));

    to->x = a->x + (int16_t)(((b->x - a->x) * at) >> 16);
    to->y = a->y + (int16_t)(((b->y - a->y) * at) >> 16);
    to->z = a->z + (int16_t)(((b->z - a->z) * at) >> 16);
    if (edge < OUT_TOP)
        to->x = edge == OUT_RIGHT ? to->z : -to->z;
    else {
        to->y = edge == OUT_TOP ? to->z : -to->z;
        /* between two points on the right or the left edge, it is there too */
        if (a->x == a->z && b->x == b->z)
            to->x = to->z;
        else if (a->x == -a->z && b->x == -b->z)
            to->x = -to->z;
    }
}

void clip_edge(uint8_t edge)
{
    const corner_t *p = clip_from, *last = p + clip_n - 1;
    corner_t *to = clip_to;
    int16_t was = inside_by(last, edge), now;
    uint8_t n;

    for (n = clip_n; n; --n, last = p++, was = now) {
        now = inside_by(p, edge);
        if ((was ^ now) < 0) {
            if (was < 0)
                cut(to++, p, last, now, was, edge);
            else
                cut(to++, last, p, was, now, edge);
        }
        if (now >= 0)
            *to++ = *p;
    }
    clip_n = to - clip_to;
}
#else
void clip_edge(uint8_t edge) __z88dk_fastcall;
#endif

#define NEAR   256
#define SLIVER 5

static uint8_t clip(uint8_t n, uint8_t codes)
{
    uint8_t edge, i;
    corner_t *p;

    clip_from = cut_room[0];
    clip_to = cut_room[1];
    clip_n = n;
    for (edge = OUT_RIGHT; edge != 16; edge <<= 1) {
        if (!(codes & edge))
            continue;
        clip_edge(edge);
        if (!clip_n)
            return 0;
        p = clip_from;
        clip_from = clip_to;
        clip_to = p;
    }
    p = clip_from;
    for (i = 0; i != clip_n; ++i, ++p) {
        memcpy(proj, p, sizeof proj);
        project();
        /* So near, one unit of a cut is a pixel or more, and a sliver at the side of
         * the view would stay open. */
        if (p->z < NEAR) {
            if ((codes & OUT_RIGHT) && proj_sx > 191 - SLIVER)
                proj_sx = 191;
            else if ((codes & OUT_LEFT) && proj_sx < SLIVER)
                proj_sx = 0;
        }
        poly_x[i] = proj_sx;
        poly_y[i] = proj_sy;
    }
    return clip_n;
}

#ifdef HOST
uint8_t poly_put(const uint8_t *ring, uint8_t n)
{
    uint8_t i, p, all = OUT_ALL;
    point_t *q;

    some_out = 0;
    for (i = 0; i != n; ++i) {
        all &= points[ring[i]].out;
        some_out |= points[ring[i]].out;
    }
    if (all)
        return PUT_NONE;
    if (some_out)
        return PUT_CUT;
    for (i = 0; i != n; ++i) {
        p = ring[i];
        q = &points[p];
        if (!q->done) {
            proj_x = q->x;
            proj_y = q->y;
            proj_z = q->z;
            project();
            on_screen[p] = proj_sx;
            on_screen[p + 8] = proj_sy;
            q->done = 1;
        }
        poly_x[i] = on_screen[p];
        poly_y[i] = on_screen[p + 8];
    }
    poly_n = n;
    return PUT_DONE;
}
#endif

/* Puts a polygon of the object's points in poly_x and poly_y. 0: not in view. */
static uint8_t poly_make(const uint8_t *ring, uint8_t n)
{
    uint8_t i, put = poly_put(ring, n);
    corner_t *to = cut_room[0];

    if (put != PUT_CUT)
        return put;
    for (i = n; i; --i, ++to)
        memcpy(to, &points[*ring++], sizeof *to);
    poly_n = clip(n, some_out);
    return poly_n != 0;
}

/* The way round of the points, from the sums that give the area: 0 when the side
 * with the first colour looks at the camera, or the polygon is edge on. */
static uint8_t poly_back(void)
{
    uint8_t i, x0, y0, x1, y1;
    uint32_t left = 0, right = 0;

    x0 = poly_x[poly_n - 1];
    y0 = poly_y[poly_n - 1];
    for (i = 0; i != poly_n; ++i) {
        x1 = poly_x[i];
        y1 = poly_y[i];
        left += (uint16_t)x0 * y1;
        right += (uint16_t)x1 * y0;
        x0 = x1;
        y0 = y1;
    }
    return left > right;
}

/* Is the pointer in the polygon, or on its edge? */
static uint8_t poly_has(void)
{
    uint8_t i, j = poly_n - 1, ya, yb, in_x = 0, on_y = 0;
    int16_t x;

    for (i = 0; i != poly_n; j = i++) {
        ya = poly_y[j];
        yb = poly_y[i];
        if ((ya <= pick_y && yb >= pick_y) || (yb <= pick_y && ya >= pick_y)) {
            on_y = 1;
            if (ya == yb) {
                in_x |= poly_x[i] <= pick_x ? 1 : 2;
                in_x |= poly_x[j] <= pick_x ? 1 : 2;
                if (poly_x[i] == pick_x || poly_x[j] == pick_x)
                    return 1;
                continue;
            }
            x = poly_x[j] + (int16_t)(((int32_t)((int16_t)poly_x[i] - poly_x[j]) * (int16_t)(pick_y - ya)) / (int16_t)(yb - ya));
            if (x == pick_x)
                return 1;
            in_x |= x < pick_x ? 1 : 2;
        }
    }
    return on_y && in_x == 3;
}

const obj_t *thing;
static uint8_t thing_mat;

static void poly_done(uint8_t pattern, uint8_t face)
{
    if (picking) {
        if (poly_has())
            pick_id = thing->id;
        return;
    }
    poly_colour = paint(thing_mat, pattern, face);
    poly_fill();
}

/* --- the shapes -----------------------------------------------------------*/

/* The points of a box: bit 0 high x, bit 1 high y, bit 2 high z. A face has them
 * in the order of the original. */
static const uint8_t box_faces[6][4] = {
    { 4, 6, 2, 0 }, { 1, 3, 7, 5 }, { 4, 0, 1, 5 }, { 2, 6, 7, 3 }, { 0, 2, 3, 1 }, { 5, 7, 6, 4 }
};
static const uint8_t box_shade[6] = { FACE_X, FACE_X, FACE_Y_LOW, FACE_Y_HIGH, FACE_Z, FACE_Z };

static void box_draw(uint8_t side)
{
    const obj_t *o = thing;
    const uint8_t *colours = (const uint8_t *)(o + 1);
    uint8_t x = o->pos[0], y = o->pos[1], z = o->pos[2];
    uint8_t x1 = x + o->dim[0], y1 = y + o->dim[1], z1 = z + o->dim[2];
    uint8_t f, c, bit;

    column_y[0] = y;
    column_y[1] = y1;
    column_at[0] = TAB(TAB_YY)[y];
    column_at[1] = TAB(TAB_YY)[y1];
    column(0, x, z);
    column(1, x1, z);
    column(4, x, z1);
    column(5, x1, z1);
    if (all_out)
        return;
    for (f = 0, bit = 1; f != 6; ++f, bit <<= 1) {
        if (!(side & bit))
            continue;
        c = colours[f >> 1];
        c = f & 1 ? c >> 4 : c & 15;
        if (c && poly_make(box_faces[f], 4))
            poly_done(c, box_shade[f]);
    }
}

static void rect_draw(uint8_t side)
{
    static const uint8_t ring[4] = { 0, 1, 2, 3 };
    const obj_t *o = thing;
    uint8_t c = ((const uint8_t *)(o + 1))[0], face;
    uint8_t x = o->pos[0], y = o->pos[1], z = o->pos[2];
    uint8_t x1 = x + o->dim[0], y1 = y + o->dim[1], z1 = z + o->dim[2];

    if (!o->dim[0]) {
        face = FACE_X;
    } else if (!o->dim[1]) {
        side >>= 2;
        face = side & 1 ? FACE_Y_LOW : FACE_Y_HIGH;
    } else {
        side >>= 4;
        face = FACE_Z;
    }
    c = side & 1 ? c & 15 : c >> 4;
    if (!c)
        return;
    point(0, x, y, z);
    if (face == FACE_X) {
        point(1, x, y1, z);
        point(2, x, y1, z1);
        point(3, x, y, z1);
    } else if (face == FACE_Z) {
        point(1, x, y1, z);
        point(2, x1, y1, z);
        point(3, x1, y, z);
    } else {
        point(1, x, y, z1);
        point(2, x1, y, z1);
        point(3, x1, y, z);
    }
    if (!all_out && poly_make(ring, 4))
        poly_done(c, face);
}

/* A shape with a base and a smaller top: types 4 to 9. The base is points 0 to 3
 * and the top 4 to 7, in the same order round. */
static void taper_draw(uint8_t side)
{
    static const uint8_t walls[4][4] = { { 0, 3, 7, 4 }, { 3, 2, 6, 7 }, { 2, 1, 5, 6 }, { 1, 0, 4, 5 } };
    static const uint8_t base[4] = { 0, 1, 2, 3 }, top[4] = { 7, 6, 5, 4 };
    static const uint8_t shades[3][4] = {
        { FACE_Z, FACE_Y_HIGH, FACE_Z, FACE_Y_LOW },
        { FACE_Z, FACE_X, FACE_Z, FACE_X },
        { FACE_Y_HIGH, FACE_X, FACE_Y_LOW, FACE_X },
    };
    const obj_t *o = thing;
    const uint8_t *colours = (const uint8_t *)(o + 1);
    uint8_t axis = ((o->flags & OBJ_TYPE) - 4) >> 1, up = !(o->flags & 1);
    uint8_t u = axis == 0 ? 1 : 0, v = axis == 2 ? 1 : 2, i, c, near_base, face;
    uint8_t p[3], hu[2], hv[2], tu[2], tv[2], from, to;
    uint8_t iu, iv;

    /* the low and the high end on the two axes of the base, and of the top */
    hu[0] = o->pos[u];
    hu[1] = o->pos[u] + o->dim[u];
    hv[0] = o->pos[v];
    hv[1] = o->pos[v] + o->dim[v];
    tu[0] = o->pos[u] + colours[3];
    tu[1] = o->pos[u] + colours[5];
    tv[0] = o->pos[v] + colours[4];
    tv[1] = o->pos[v] + colours[6];
    from = o->pos[axis];
    to = from + o->dim[axis];
    if (!up) {
        i = from;
        from = to;
        to = i;
    }
    /* Point 0 is where the first wall and the last one meet. */
    for (i = 0; i != 4; ++i) {
        switch (o->flags & OBJ_TYPE) {
        case 4:                         /* (low, high) (low, low) (high, low) (high, high) */
            iu = i >> 1;
            iv = i == 0 || i == 3;
            break;
        case 6:                         /* (low, low) (low, high) (high, high) (high, low) */
            iu = i >> 1;
            iv = i == 1 || i == 2;
            break;
        case 7:
            iu = i < 2;
            iv = i == 1 || i == 2;
            break;
        case 8:
            iu = i >> 1;
            iv = i == 0 || i == 3;
            break;
        default:                        /* 9 */
            iu = i >> 1;
            iv = i == 1 || i == 2;
            break;
        }
        p[axis] = from;
        p[u] = hu[iu];
        p[v] = hv[iv];
        point(i, p[0], p[1], p[2]);
        p[axis] = to;
        p[u] = tu[iu];
        p[v] = tv[iv];
        point(i + 4, p[0], p[1], p[2]);
    }
    if (all_out)
        return;
    near_base = side >> (axis << 1);
    near_base = up ? near_base & 1 : near_base & 2;
    for (i = 0; i != 4; ++i) {
        c = colours[i >> 1];
        c = i & 1 ? c >> 4 : c & 15;
        if (!c || !poly_make(walls[i], 4))
            continue;
        if (!poly_back()) {
            face = shades[axis][i];
            if (o->flags & OBJ_TYPE & 1) {
                if ((o->flags & OBJ_TYPE) == 9 && !(i & 1))
                    face ^= FACE_Y_LOW ^ FACE_Y_HIGH;
            }
            poly_done(c, face);
        }
    }
    c = colours[2];
    if (near_base) {
        c &= 15;
        if (c && poly_make(base, 4))
            poly_done(c, axis == 1 ? up ? FACE_Y_LOW : FACE_Y_HIGH : axis ? FACE_Z : FACE_X);
    } else {
        c >>= 4;
        if (c && tu[0] != tu[1] && tv[0] != tv[1] &&
            (side & (up ? 2 : 1) << (axis << 1)) && poly_make(top, 4))
            poly_done(c, axis == 1 ? up ? FACE_Y_HIGH : FACE_Y_LOW : axis ? FACE_Z : FACE_X);
    }
}

/* A line, or a flat polygon of 3 to 5 points anywhere, with a colour for each
 * side. */
static void flat_draw(void)
{
    static const uint8_t ring[5] = { 0, 1, 2, 3, 4 };
    const uint8_t *p = (const uint8_t *)(thing + 1);
    uint8_t n = (thing->flags & OBJ_TYPE) - 8, c = *p++, i, face = FACE_ANY;

    for (i = 0; i != n; ++i, p += 3)
        point(i, p[0], p[1], p[2]);
    if (all_out)
        return;
    if (!poly_make(ring, n))
        return;
    if (!thing->dim[0])
        face = FACE_X;
    else if (!thing->dim[2])
        face = FACE_Z;
    else if (!thing->dim[1])
        face = FACE_Y_HIGH;
    c = n == 2 || !poly_back() ? c & 15 : c >> 4;
    if (c)
        poly_done(c, face);
}

static void things_draw(void)
{
    uint8_t i, t;

    order_make();
    for (i = 0; i != things_n; ++i) {
        thing = things[i];
        thing_mat = mats[i];
        t = thing->flags & OBJ_TYPE;
        all_out = OUT_ALL;
        if (t == TYPE_BOX)
            box_draw(sides[i]);
        else if (t == TYPE_RECT)
            rect_draw(sides[i]);
        else if (t >= TYPE_LINE)
            flat_draw();
        else
            taper_draw(sides[i]);
    }
}

void view_draw(void)
{
    camera_set();
    if (room_sky)
        sky_draw();
    things_draw();
}

uint8_t view_pick(uint8_t x, uint8_t y)
{
    picking = 1;
    pick_id = 0;
    pick_x = x;
    pick_y = y;
    camera_set();
    things_draw();
    picking = 0;
    return pick_id;
}
