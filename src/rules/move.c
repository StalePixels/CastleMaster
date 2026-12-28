/* How the player moves: a box of 10/64 to each side of a point and as high as the
 * player, against the boxes of the objects. */
#include <string.h>
#include "rules.h"

#define RADIUS 10
#define EDGE   8128                     /* 127 units */

typedef struct {
    int16_t at[3];                      /* the contact, on the plane of the face */
    int16_t stop[3];                    /* in front of it */
    int16_t over[3];                    /* on top of the object, past the face */
} hit_t;

static int16_t from[3], to[3], delta[3], low[3], high[3];
static int16_t body;                    /* height, 0 when only a point moves */
static hit_t best;
static uint8_t best_kind, best_id;
static int16_t floor_drop;              /* from a point down to what is under it */
static const obj_t *floor_obj;

int32_t mul_small(int16_t a, int8_t b)
{
    return (int32_t)a * b;
}

/* a / b, to the nearest: half goes away from 0, but not for the exact half of
 * an even b, as the original's division rounds. */
int16_t round_div(int32_t a, int16_t b)
{
    uint32_t n, q;
    uint16_t d, r;
    uint8_t neg = 0;

    if (!a)
        return 0;
    if (a < 0) {
        a = -a;
        neg = 1;
    }
    if (b < 0) {
        b = -b;
        neg ^= 1;
    }
    n = (uint32_t)a;
    d = (uint16_t)b;
    q = n / d;
    r = (uint16_t)(n - q * d);
    if (r >= (d >> 1))
        ++q;
    return neg ? -(int16_t)q : (int16_t)q;
}

/* Where the path is on axis b when it is at v on axis a. */
static int16_t along(uint8_t a, uint8_t b, int16_t v)
{
    return round_div((int32_t)(int16_t)(v - from[a]) * delta[b], delta[a]) + from[b];
}

static uint16_t distance(const int16_t *p)
{
    uint8_t i;
    int16_t d;
    uint16_t sum = 0;
    const int16_t *g = &game.x;

    for (i = 0; i != 3; ++i) {
        d = p[i] - g[i];
        sum += d < 0 ? -d : d;
    }
    return sum;
}

static uint8_t is_flat(const obj_t *o)
{
    uint8_t t = o->flags & OBJ_TYPE;

    return t == TYPE_RECT || t >= TYPE_LINE;
}

static uint8_t over_floor(const obj_t *o, const int16_t *p)
{
    return UNITS(o->pos[0]) <= p[0] && UNITS(o->pos[0] + o->dim[0]) >= p[0] &&
           UNITS(o->pos[2]) <= p[2] && UNITS(o->pos[2] + o->dim[2]) >= p[2];
}

static void floor_in(const obj_t *o, uint8_t n, const int16_t *p)
{
    int16_t d;

    for (; n; --n, o = NEXT_OBJ(o)) {
        if (o->flags & OBJ_HIDDEN)
            continue;
        d = p[1] - UNITS(o->pos[1] + o->dim[1]);
        if (d < 0 || d > floor_drop || !over_floor(o, p))
            continue;
        if (d == floor_drop && !is_flat(o))
            continue;
        floor_drop = d;
        floor_obj = o;
    }
}

static void floor_find(const int16_t *p)
{
    floor_drop = p[1];
    floor_obj = 0;
    floor_in(room_obj, room_objs, p);
    floor_in(common_obj, common_objs, p);
}

/* The original takes a hit that is nearer than the last one. At the same
 * distance, a thing with a volume beats a flat one, and of two of a kind the
 * higher one wins. */
static void hit_take(const obj_t *o, hit_t *h)
{
    uint16_t d = distance(h->at), b = distance(best.at);
    uint8_t kind = is_flat(o) ? 2 : 1;

    if ((int16_t)(b - d) < 0)
        return;
    if (b == d && best_kind) {
        if (best_kind > kind)
            return;
        if (best_kind == kind && best.over[1] >= h->over[1])
            return;
    }
    memcpy(&best, h, sizeof best);
    best_kind = kind;
    best_id = o->id;
    blocked = 1;
}

/* The faces that the path can meet: on x, then y, then z. When the path is past
 * the object already on another axis that it moves along, no face is met. */
static void sweep_one(const obj_t *o)
{
    static hit_t h;
    int16_t lo[3], hi[3], v;
    uint8_t a, b, i, down;

    for (i = 0; i != 3; ++i) {
        lo[i] = UNITS(o->pos[i]);
        hi[i] = UNITS((uint8_t)(o->pos[i] + o->dim[i]));
        if (lo[i] >= high[i] || hi[i] <= low[i])
            return;
    }
    for (a = 0; a != 3; ++a) {
        if (!delta[a])
            continue;
        down = delta[a] < 0;
        v = down ? hi[a] + RADIUS : lo[a] - RADIUS;
        if (v <= low[a] || v > high[a])
            continue;
        h.at[a] = v;
        h.over[1] = hi[1];
        if (a == 1) {
            h.at[2] = along(1, 2, v);
            b = 2;
        } else {
            b = 2 - a;
            h.at[b] = along(a, b, v);
        }
        if (h.at[b] < lo[b] - RADIUS) {
            if (delta[b] < 0)
                return;
            continue;
        }
        if (h.at[b] >= hi[b] + RADIUS) {
            if (delta[b] > 0)
                return;
            continue;
        }
        if (a == 1) {
            h.at[0] = along(2, 0, h.at[2]);
            if (h.at[0] < lo[0] - RADIUS) {
                if (delta[0] < 0)
                    return;
                continue;
            }
            if (h.at[0] >= hi[0] + RADIUS) {
                if (delta[0] > 0)
                    return;
                continue;
            }
            h.stop[0] = h.at[0];
            h.stop[2] = h.at[2];
            h.stop[1] = down ? v + RADIUS : v - RADIUS;
        } else {
            h.at[1] = along(0, 1, h.at[0]);
            if ((int16_t)(h.at[1] + body) < lo[1]) {
                if (delta[1] < 0)
                    return;
                continue;
            }
            if (h.at[1] >= hi[1]) {
                if (delta[1] > 0)
                    return;
                continue;
            }
            memcpy(h.stop, h.at, sizeof h.stop);
            h.over[b] = h.at[b];
            if (down) {
                h.stop[a] = v + RADIUS + 1;
                h.over[a] = v - RADIUS - 1;
            } else {
                h.stop[a] = v - RADIUS - 1;
                h.over[a] = v + RADIUS + 1;
            }
        }
        hit_take(o, &h);
        return;
    }
}

static void sweep(const obj_t *o, uint8_t n)
{
    for (; n; --n, o = NEXT_OBJ(o))
        if (!(o->flags & OBJ_HIDDEN))
            sweep_one(o);
}

/* 1 when something is in the way of a player who stands at p. */
static uint8_t no_room(const obj_t *o, uint8_t n, const int16_t *p)
{
    for (; n; --n, o = NEXT_OBJ(o))
        if (!(o->flags & OBJ_HIDDEN) &&
            (int16_t)(UNITS(o->pos[1]) - body - p[1]) < 0 &&
            (int16_t)(p[1] - UNITS(o->pos[1] + o->dim[1])) < 0 && over_floor(o, p))
            return 1;
    return 0;
}

static uint8_t inside(int16_t x, int16_t z)
{
    return x >= 0 && x < EDGE && z >= 0 && z < EDGE;
}

/* Does a fall hurt? A fall of more than 128 units over the limit does not: the
 * original compares signed bytes. */
static uint8_t too_far(int16_t drop)
{
    return (int8_t)((uint8_t)(DB[DB_FALL] * room_scale) - (uint8_t)(drop >> 6)) < 0;
}

/* Walks along the tops of things to the first edge. 0 when there is no edge
 * before the end of the path, else p has the place just past it. */
static uint8_t edge_find(int16_t *p)
{
    const obj_t *o;
    uint8_t a, b, n;
    int16_t v;

    /* The original has no limit here, and stops for ever at a few corners. */
    for (n = 16; n; --n) {
        floor_find(p);
        if (floor_drop)
            return 1;
        if (!floor_obj)
            return 0;
        o = floor_obj;
        if (over_floor(o, to) && UNITS(o->pos[0]) != to[0] && UNITS(o->pos[2]) != to[2]) {
            memcpy(p, to, sizeof to);
            floor_find(p);
            return 0;
        }
        for (a = 0; ; a = 2) {
            b = 2 - a;
            if (delta[a]) {
                v = UNITS(o->pos[a] + (delta[a] < 0 ? 0 : o->dim[a]));
                p[a] = v;
                p[b] = along(a, b, v);
                if (a || (p[b] >= UNITS(o->pos[b]) && p[b] < UNITS(o->pos[b] + o->dim[b]))) {
                    p[a] += delta[a] < 0 ? -RADIUS : RADIUS;
                    break;
                }
            }
            if (a)
                return 1;
        }
    }
    return 0;
}

/* Moves the player from game.x, y, z towards a point, as far as things allow.
 * flying: only a point moves, up or down, and nothing holds it. Then game.y is
 * where it stops. Returns 1 when the player is at another place. */
uint8_t player_move(int16_t x, int16_t y, int16_t z, uint8_t flying)
{
    static int16_t edge[3];
    uint8_t i, was, falls = 0, moved = 0;
    int16_t *g = &game.x;
    int16_t h;

    to[0] = x;
    to[1] = y;
    to[2] = z;
    was = inside(game.x, game.z);
    if (!was)
        goto arrive;                    /* the way in from outside is free */

    memcpy(from, g, sizeof from);
    memcpy(edge, g, sizeof edge);
    body = flying ? 0 : UNITS((uint8_t)(game.tall * room_scale));
    best_kind = 0;
    best_id = 0;
    memcpy(best.at, to, sizeof to);
    memcpy(best.stop, to, sizeof to);
    best.over[1] = -1;
    for (i = 0; i != 3; ++i) {
        delta[i] = to[i] - from[i];
        if (delta[i] < 0) {
            low[i] = to[i];
            high[i] = from[i];
        } else {
            low[i] = from[i];
            high[i] = to[i];
        }
        if (delta[i])
            moved = 1;
        if (i == 1 && !flying) {
            low[1] += 1;
            high[1] += body - 1;
        } else {
            low[i] -= RADIUS - 1;
            high[i] += RADIUS - 1;
        }
    }
    if (!moved)
        return 0;
    floor_obj = 0;
    if (!flying)
        falls = edge_find(edge);
    sweep(room_obj, room_objs);
    sweep(common_obj, common_objs);
    if (best_id)
        touched = best_id;

    if (falls && (int16_t)(distance(edge) - distance(best.at)) < 0) {
        /* Over an edge, before anything is in the way. */
        blocked = 0;
        edge[1] -= floor_drop;
        memcpy(to, edge, sizeof to);
        h = floor_drop;
        if (too_far(h))
            rules_hurt();
        else {
            touched = floor_obj ? floor_obj->id : 0;
            later_sound = 12;
        }
        goto arrive;
    }
    memcpy(to, best.stop, sizeof to);
    if (!touched && floor_obj)
        touched = floor_obj->id;
    if (!flying && best.over[1] >= 0) {
        h = best.over[1] - to[1];
        if ((uint8_t)(h >> 6) <= (uint8_t)(DB[DB_STEP] * room_scale) &&
            !no_room(room_obj, room_objs, best.over) &&
            !no_room(common_obj, common_objs, best.over)) {
            blocked = 0;
            memcpy(to, best.over, sizeof to);
            later_sound = 12;
        }
    }
arrive:
    game.outside = !inside(to[0], to[2]);
    moved = 0;
    for (i = 0; i != 3; ++i)
        if (g[i] != to[i]) {
            g[i] = to[i];
            moved = 1;
        }
    return moved;
}

/* A fall from too high. */
void rules_hurt(void)
{
    game.pitch = 0;
    if (game.vars[V_STRENGTH] < 5) {
        over = OVER_FALL;
        game.vars[V_STRENGTH] = 0;
    } else
        game.vars[V_STRENGTH] -= 5;
    later_sound = 5;
    do_fall();
    show |= SHOW_MELT | SHOW_PANEL | SHOW_JUMP;
}

/* When something under the player went away. */
uint8_t rules_falling(void)
{
    int16_t eyes = EYES() - 32, feet = game.y - eyes, was = game.y;
    int16_t drop;

    check_fall = 0;
    game.y = feet;
    player_move(game.x, 0, game.z, 1);
    drop = feet - game.y;
    if (!(uint8_t)(drop >> 6)) {
        game.y = was;
        return 0;
    }
    show |= SHOW_VIEW;
    if (too_far(drop))
        rules_hurt();
    game.y = (game.y & ~63) + 32 + eyes;
    return 1;
}
