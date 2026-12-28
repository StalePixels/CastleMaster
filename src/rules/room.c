/* Rooms: a new game, and going to a place. */
#include <string.h>
#include "rules.h"

const room_t *room_find(uint8_t id)
{
    const uint8_t *t = DB + DB_TABLE;
    uint8_t n = DB[DB_ROOMS];

    for (; n; --n, t += 2) {
        const room_t *r = (const room_t *)(DB + WORD(t));
        if (r->id == id)
            return r;
    }
    return 0;
}

/* The scripts look for objects all the time, so this is in assembly. */
#ifdef HOST
static obj_t *find_in(const obj_t *o, uint8_t n, uint8_t id)
{
    for (; n; --n, o = NEXT_OBJ(o))
        if (o->id == id)
            return (obj_t *)o;
    return 0;
}
#else
static obj_t *find_in(const obj_t *o, uint8_t n, uint8_t id) __naked __z88dk_callee
{
    (void)o; (void)n; (void)id;
__asm
    pop hl
    pop de
    pop bc                      ; C = n, B = id
    push hl
    ex de, hl
    ld a, c
    or a
    jr z, fi_none
    ld a, b
    ld b, c
fi_next:
    ld d, h
    ld e, l
    ld c, a
    ld a, 7
    add hl, a
    ld a, c
    cp (hl)
    jr z, fi_found
    inc hl
    ld c, (hl)
    ex de, hl
    ld d, a
    ld a, c
    add hl, a
    ld a, d
    djnz fi_next
fi_none:
    ld hl, 0
    ret
fi_found:
    ex de, hl
    ret
__endasm;
}
#endif

obj_t *obj_find(uint8_t room, uint8_t id)
{
    const room_t *r;
    obj_t *o;

    if (!room) {
        o = find_in(common_obj, common_objs, id);
        return o ? o : find_in(room_obj, room_objs, id);
    }
    r = room_find(room);
    return r ? find_in((const obj_t *)(r + 1), r->objects, id) : 0;
}

/* Each room has object 255: the common objects that are in it, 6 numbers in
 * place of a position and a size, and more after its 9 bytes. */
static void common_show(void)
{
    obj_t *o = (obj_t *)common_obj, *list, *c;
    const uint8_t *p;
    uint8_t n;

    for (n = common_objs; n; --n, o = NEXT_OBJ(o))
        o->flags = (o->flags & (OBJ_TYPE | OBJ_AT_START)) | OBJ_HIDDEN;
    list = obj_find(0, 255);
    if (!list)
        return;
    p = list->pos;
    for (n = 0; n != (uint8_t)(list->size - 3); ++n) {
        if (n == 6)
            p += 2;
        if (*p) {
            c = obj_find(0, *p);
            if (c)
                c->flags &= ~OBJ_HIDDEN;
        }
        ++p;
    }
}

static uint8_t spirits_count(void)
{
    const obj_t *o = room_obj;
    uint8_t n, found = 0;

    for (n = room_objs; n; --n, o = NEXT_OBJ(o))
        if ((o->flags & (OBJ_TYPE | OBJ_HIDDEN)) == TYPE_SPIRIT)
            ++found;
    return found;
}

/* Makes a room the one that the player is in. */
static uint8_t room_set(uint8_t id)
{
    const room_t *r = room_find(id);

    game.room = id;
    check_fall = 1;
    show |= SHOW_ROOM | SHOW_VIEW | SHOW_MELT | SHOW_JUMP | SHOW_PANEL;
    if (!r)
        return 0;
    room_sky = r->sky;
    room_objs = r->objects;
    room_scale = r->scale;
    room_attr = r->attr;
    room_name = r->name;
    room_obj = (const obj_t *)(r + 1);
    spirits_here = spirits_count();
    return 1;
}

/* After a saved game: the objects are as they were. */
void rules_resume(void)
{
    room_set(game.room);
}

void rules_enter(uint8_t id, uint8_t place)
{
    const obj_t *o;
    uint8_t set = 0;

    if (room_set(id))
        common_show();
    o = obj_find(0, place);
    if (!o)
        return;
    /* 255 in a place leaves that part as it is. */
    if (o->pos[0] != 255) {
        game.x = UNITS(o->pos[0]) + 32;
        ++set;
    }
    if (o->pos[2] != 255) {
        game.z = UNITS(o->pos[2]) + 32;
        ++set;
    }
    if (o->pos[1] != 255) {
        game.y = UNITS((uint8_t)(o->pos[1] + (uint8_t)(game.tall * room_scale) - 1)) + 32;
        ++set;
    }
    if (set == 3) {
        game.pitch = o->dim[0];
        game.yaw = o->dim[1];
    }
}

void rules_new(void)
{
    const uint8_t *t = DB + DB_TABLE;
    uint8_t n, k, princess = game.vars[3] & FLAG_PRINCESS;
    const room_t *r;
    obj_t *o;

    memset(&game, 0, sizeof game);
    game.vars[3] = princess;
    game.vars[V_STRENGTH] = DB[DB_STRENGTH];
    game.tall = 2;
    game.vars[V_SPEED] = 2;
    game.spirit_power = 0x20;
    sight = 1;
    aiming = 0;
    check_crush = 0;
    show = 0;
    later_sound = 0;
    for (n = DB[DB_ROOMS]; n; --n, t += 2) {
        r = (const room_t *)(DB + WORD(t));
        o = (obj_t *)(r + 1);
        for (k = r->objects; k; --k, o = NEXT_OBJ(o)) {
            o->flags &= OBJ_TYPE | OBJ_AT_START;
            if (o->flags & OBJ_AT_START)
                o->flags |= OBJ_HIDDEN;
        }
    }
    r = room_find(ROOM_COMMON);
    common_objs = r->objects;
    common_obj = (const obj_t *)(r + 1);
    rules_enter(DB[DB_START], DB[DB_START + 1]);
    over = OVER_NONE;
}
