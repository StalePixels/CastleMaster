/* The scripts of the objects and the rooms. */
#include "rules.h"

/* The high 2 bits of a command say what it reacts to. */
static const uint8_t reacts[4] = { TRIG_MOVE, TRIG_TIME, TRIG_THROW, TRIG_USE };

enum {
    OP_NONE, OP_SCORE, OP_2, OP_SWAP, OP_SHOW, OP_HIDE, OP_SWAP_IN, OP_SHOW_IN,
    OP_HIDE_IN, OP_INC, OP_DEC, OP_IF_EQUAL, OP_SET_FLAG, OP_CLEAR_FLAG, OP_IF_FLAG, OP_SOUND,
    OP_DESTROY, OP_DESTROY_IN, OP_GOTO, OP_STRENGTH, OP_SET,
    OP_PICTURE = 0x1A, OP_WAIT, OP_SOUND_LATER, OP_SWAP_FLAG, OP_IF_SEEN, OP_IF_HIDDEN,
    OP_IF_SEEN_IN, OP_IF_HIDDEN_IN, OP_TEXT, OP_EFFECT,
    OP_ELSE = 0x2C, OP_END_IF, OP_IF_MORE, OP_IF_LESS, OP_SCRIPT_OF
};

void score_add(uint8_t low, uint8_t mid, uint8_t high)
{
    uint16_t s = (uint16_t)game.vars[V_SCORE + 0] + low;

    game.vars[V_SCORE + 0] = (uint8_t)s;
    s = (s >> 8) + game.vars[V_SCORE + 1] + mid;
    game.vars[V_SCORE + 1] = (uint8_t)s;
    game.vars[V_SCORE + 2] += high + (uint8_t)(s >> 8);
}

/* What changes when an object of this room comes or goes. */
static void obj_change(obj_t *o, uint8_t hide)
{
    uint8_t spirit = (o->flags & OBJ_TYPE) == TYPE_SPIRIT;

    if (hide) {
        o->flags |= OBJ_HIDDEN;
        if (spirit) {
            if (spirits_here)
                --spirits_here;
            show |= SHOW_PANEL;
        } else
            check_fall = 1;
    } else {
        o->flags &= ~OBJ_HIDDEN;
        if (spirit) {
            ++spirits_here;
            show |= SHOW_PANEL;
        } else {
            o->flags |= OBJ_NEW;
            check_crush = 1;
        }
    }
    show |= SHOW_VIEW | SHOW_THINGS;
}

/* 1 when the condition fails. */
static uint8_t obj_command(uint8_t op, uint8_t room, uint8_t id)
{
    obj_t *o = obj_find(room, id);
    uint8_t hidden;

    if (!o)
        return !room;
    hidden = o->flags & OBJ_HIDDEN;
    if (op == OP_IF_SEEN)
        return hidden != 0;
    if (op == OP_IF_HIDDEN)
        return !hidden;
    if (o->flags & OBJ_GONE)
        return 0;
    if (!room)
        show |= SHOW_MELT;
    if (op == OP_DESTROY)
        o->flags |= OBJ_GONE;
    if (op == OP_SHOW || (op == OP_SWAP && hidden)) {
        if (!hidden)
            return 0;
        hidden = 0;
    } else {
        if (hidden)
            return 0;
        hidden = 1;
    }
    if (room)
        o->flags ^= OBJ_HIDDEN;
    else
        obj_change(o, hidden);
    return 0;
}

static void room_seen(uint8_t room)
{
    uint8_t *v = game.vars + V_SEEN + (room >> 3);
    uint8_t bit = 1 << (room & 7);

    if (!(*v & bit)) {
        *v |= bit;
        score_add(0x5C, 0x44, 0);
    }
}

static void strength_add(uint8_t by)
{
    uint8_t s = game.vars[V_STRENGTH] + by;

    if (by & 0x80) {
        if (s & 0x80) {
            over = OVER_WEAK;
            s = 0;
        }
    } else if (s > 24)
        s = 24;
    game.vars[V_STRENGTH] = s;
    show |= SHOW_PANEL;
}

static void script(const uint8_t *p, uint8_t left)
{
    uint8_t skip = 0, op, a, b, n, bit;
    uint8_t *v;
    obj_t *o;

    while (left) {
        op = *p & 0x3F;
        n = op_bytes[op];
        if (!(trigger & reacts[*p >> 6]))
            goto next;
        if (op == OP_END_IF) {
            skip = 0;
            goto next;
        }
        if (op == OP_ELSE) {
            skip ^= 1;
            goto next;
        }
        if (skip)
            goto next;
        a = p[1];
        b = p[2];
        v = game.vars + (uint8_t)(a - 1);
        switch (op) {
        case OP_SCORE:
            score_add(a, b, p[3]);
            break;
        case OP_STRENGTH:
            strength_add(a);
            break;
        case OP_SWAP: case OP_SHOW: case OP_HIDE: case OP_DESTROY:
        case OP_IF_SEEN: case OP_IF_HIDDEN:
            skip = obj_command(op, 0, a);
            break;
        case OP_SWAP_IN: case OP_SHOW_IN: case OP_HIDE_IN:
            skip = obj_command(op - OP_SWAP_IN + OP_SWAP, a, b);
            break;
        case OP_DESTROY_IN:
            skip = obj_command(OP_DESTROY, a, b);
            break;
        case OP_IF_SEEN_IN: case OP_IF_HIDDEN_IN:
            skip = obj_command(op - OP_IF_SEEN_IN + OP_IF_SEEN, a, b);
            break;
        case OP_INC:
            ++*v;
            break;
        case OP_DEC:
            --*v;
            break;
        case OP_SET:
            *v = b;
            break;
        case OP_IF_EQUAL:
            skip = *v != b;
            break;
        case OP_IF_MORE:
            skip = *v <= b;
            break;
        case OP_IF_LESS:
            skip = *v >= b;
            break;
        case OP_SET_FLAG: case OP_CLEAR_FLAG: case OP_IF_FLAG: case OP_SWAP_FLAG:
            --a;
            v = game.vars + (a >> 3);
            bit = 1 << (a & 7);
            if (op == OP_SET_FLAG)
                *v |= bit;
            else if (op == OP_CLEAR_FLAG)
                *v &= ~bit;
            else if (op == OP_SWAP_FLAG)
                *v ^= bit;
            else
                skip = ((*v & bit) != 0) != b;
            break;
        case OP_SOUND_LATER:
            if (show & SHOW_VIEW) {
                later_sound = a;
                break;
            }
            /* fall through */
        case OP_SOUND:
            do_sound(a);
            break;
        case OP_GOTO:
            rules_enter(a, b);
            room_seen(a);
            later_sound = 7;
            if (game.vars[3] & FLAG_WON)
                later_sound = 13;
            break;
        case OP_TEXT:
            if (a & 0x80)
                do_riddle(a & 0x7F);
            else {
                do_text(a);
                show |= SHOW_NAME;
            }
            break;
        case OP_EFFECT:
            if (a)
                show |= SHOW_MELT;
            else
                show &= ~SHOW_MELT;
            break;
        case OP_PICTURE:
            do_picture();
            break;
        case OP_WAIT:
            do_wait(a);
            break;
        case OP_SCRIPT_OF:
            o = obj_find(0, a);
            if (!o)
                return;
            n = obj_bytes[o->flags & OBJ_TYPE];
            p = (const uint8_t *)o + n;
            left = o->size - n;
            continue;
        }
next:
        if (!n || n >= left)
            return;
        p += n;
        left -= n;
    }
}

/* A row of scripts: how many, then the length and the bytes of each. */
static void script_list(const uint8_t *p)
{
    uint8_t n = *p++;

    for (; n; --n) {
        script(p + 1, *p);
        p += *p + 1;
    }
}

void scripts_run(void)
{
    const obj_t *o;
    const room_t *r;
    uint8_t n;

    if (!trigger)
        return;
    if (touched) {
        o = obj_find(0, touched);
        if (o) {
            n = obj_bytes[o->flags & OBJ_TYPE];
            if (o->size != n)
                script((const uint8_t *)o + n, o->size - n);
            else if (blocked && (trigger & TRIG_MOVE)) {
                if (show & SHOW_VIEW)
                    later_sound = 3;
                else
                    do_sound(3);
            }
        }
    }
    script_list(DB + WORD(DB + DB_SCRIPTS));
    /* A script above can change the room. The original then runs the new one's. */
    r = room_find(game.room);
    script_list((const uint8_t *)r + WORD(r->scripts));
}
