/* The commands of the player, and what time does. */
#include "rules.h"

/* How far a step goes on one axis. The product has 6 bits of fraction. */
static int16_t step_part(int16_t by, uint8_t index)
{
    return (int16_t)(mul_small(by, sines[index]) >> 6);
}

static void walk(uint8_t back)
{
    uint8_t speed = game.vars[V_SPEED], i = game.yaw << 1;
    int16_t by, x, z, eyes;

    if (back && speed == 2)
        speed = 1;                      /* nobody runs backwards */
    by = (int16_t)((uint16_t)DB[DB_SPEEDS + speed] * room_scale);
    x = step_part(by, i);
    z = step_part(by, i + 1);
    if (back) {
        x = -x;
        z = -z;
    }
    eyes = EYES();
    game.y -= eyes;
    if (player_move(game.x + x, game.y, game.z + z, 0))
        show |= SHOW_VIEW;
    game.y += eyes;
}

static uint8_t turned(uint8_t a, uint8_t by)
{
    a += by;
    return a >= TURN ? a - TURN : a;
}

static void crouch(void)
{
    --game.tall;
    game.y -= UNITS(room_scale);
}

/* The crawl, walk and run keys. */
static void gait(uint8_t speed)
{
    uint8_t s = game.vars[V_STRENGTH], was = game.vars[V_SPEED], text = TEXT_CRAWL + speed;
    int16_t y;

    if (speed != was) {
        if (speed && (s < 3 || (s < 5 && speed == 2)))
            text = TEXT_TOO_WEAK;
        else {
            if (!was) {                 /* is there room to stand up? */
                y = game.y;
                player_move(game.x, y + UNITS(room_scale), game.z, 1);
                if (game.y != (int16_t)(y + UNITS(room_scale))) {
                    game.y = y;
                    text = TEXT_NO_ROOM;
                    goto say;
                }
                ++game.tall;
            }
            game.vars[V_SPEED] = speed;
            if (!speed)
                crouch();
            show |= SHOW_VIEW;
        }
    }
say:
    do_text(text);
    do_sound(3);
    show |= SHOW_NAME;
}

static void aim(int8_t dx, int8_t dy)
{
    uint8_t v;

    if (dx) {
        v = aim_x + dx;
        aim_x = !v || v == 255 ? 1 : v >= 192 ? 192 : v;
    } else {
        v = aim_y + dy;
        aim_y = v >= 254 ? 0 : v >= 111 ? 111 : v;
    }
}

static void throw_rock(void)
{
    do_throw();
    touched = do_pick();
    trigger = TRIG_THROW;
    if ((game.vars[3] & FLAG_ROCK) && game.room != 21 && game.room != 16)
        trigger |= TRIG_MOVE;
}

/* The use key: the object under the pointer, when it is near and reacts. */
static void use(void)
{
    obj_t *o;
    const uint8_t *p;
    const int16_t *g = &game.x;
    uint16_t away = 0;
    int16_t d;
    uint8_t i, n, left, op;

    touched = do_pick();
    if (!touched || !(o = obj_find(0, touched)))
        return;
    for (i = 0; i != 3; ++i) {
        if ((uint8_t)(room_scale * 5) < o->dim[i])
            return;                     /* too large to be a thing to use */
        d = UNITS(o->pos[i]) + ((int16_t)o->dim[i] << 5) - g[i];
        away += d < 0 ? -d : d;
    }
    if (room_scale >= 2)
        away /= room_scale;
    if (away >= 300)
        n = TEXT_OUT_OF_REACH;
    else {
        n = obj_bytes[o->flags & OBJ_TYPE];
        p = (const uint8_t *)o + n;
        for (left = o->size - n; left; left -= n, p += n) {
            if (*p >= 0xC0) {
                trigger = TRIG_USE;
                return;
            }
            op = op_bytes[*p & 0x3F];
            n = op > left ? left : op;
        }
        n = TEXT_NO_EFFECT;
    }
    do_text(n);
    show |= SHOW_NAME;
}

void rules_command(uint8_t c)
{
    uint8_t by = quarter ? 18 : DB[DB_TURN], p;

    switch (c) {
    case CMD_CRAWL: case CMD_WALK: case CMD_RUN:
        gait(c - CMD_CRAWL);
        return;
    case CMD_FORWARD: case CMD_BACK:
        walk(c == CMD_BACK);
        trigger = TRIG_MOVE;
        return;
    case CMD_LEFT:
        game.yaw = turned(game.yaw, TURN - by);
        break;
    case CMD_RIGHT:
        game.yaw = turned(game.yaw, by);
        break;
    case CMD_ABOUT:
        game.yaw = turned(game.yaw, TURN / 2);
        break;
    case CMD_LEVEL:
        if (game.pitch) {
            game.pitch = 0;
            show |= SHOW_LEVEL;
        }
        break;
    case CMD_UP: case CMD_DOWN:         /* 54 is straight up, 18 straight down */
        if (c == CMD_UP) {
            p = quarter ? 54 : turned(game.pitch, TURN - by);
            game.pitch = p >= 54 || p < 18 ? p : 54;
        } else {
            p = quarter ? 18 : turned(game.pitch, by);
            game.pitch = p >= 54 || p < 18 ? p : 18;
        }
        break;
    case CMD_AIM:
        aiming ^= 1;
        aim_x = 96;
        aim_y = 56;
        do_sound(3);
        return;
    case CMD_SIGHT:
        if (!aiming) {
            sight ^= 1;
            do_sound(3);
        }
        return;
    case CMD_AIM_LEFT:
        aim(-2, 0);
        return;
    case CMD_AIM_RIGHT:
        aim(2, 0);
        return;
    case CMD_AIM_DOWN:
        aim(0, -2);
        return;
    case CMD_AIM_UP:
        aim(0, 2);
        return;
    case CMD_THROW:                     /* without the pointer: straight ahead */
        if (!aiming) {
            aim_x = 96;
            aim_y = 56;
        }
        throw_rock();
        return;
    case CMD_USE:
        if (!aiming) {
            aim_x = 96;
            aim_y = 56;
        }
        use();
        return;
    default:
        return;
    }
    show |= SHOW_VIEW;
    trigger = TRIG_MOVE;
}

void rules_begin(void)
{
    show = 0;
    touched = 0;
    trigger = 0;
    blocked = 0;
    later_sound = 0;
    if (game.vars[3] & FLAG_WON)
        over = OVER_WON;
}

void rules_end(uint8_t tick)
{
    if (tick)
        trigger |= TRIG_TIME;
    scripts_run();
}

/* A thing that appears where the player stands. */
static uint8_t crushed(obj_t *o, uint8_t n)
{
    uint8_t t;

    for (; n; --n, o = NEXT_OBJ(o)) {
        if (!(o->flags & OBJ_NEW))
            continue;
        o->flags &= ~OBJ_NEW;
        t = (uint8_t)(game.tall * room_scale) - 1;
        if (UNITS(o->pos[0]) - 9 < game.x && UNITS(o->pos[0] + o->dim[0]) + 9 >= game.x &&
            UNITS(o->pos[2]) - 9 < game.z && UNITS(o->pos[2] + o->dim[2]) + 9 >= game.z &&
            UNITS(o->pos[1]) < game.y && UNITS((uint8_t)(t + o->pos[1] + o->dim[1])) >= game.y)
            return 1;
    }
    return 0;
}

uint8_t rules_power(void)
{
    uint8_t all = DB[DB_SPIRITS];

    return (uint8_t)((uint16_t)(uint8_t)(all - game.vars[V_SPIRITS]) * game.spirit_power / all);
}

void rules_settle(void)
{
    uint8_t k, bit, *v;

    if (check_crush) {
        check_crush = 0;
        if (crushed((obj_t *)room_obj, room_objs) || crushed((obj_t *)common_obj, common_objs)) {
            over = OVER_CRUSHED;
            do_fall();
        }
    }
    k = game.vars[V_KEY] - 1;
    game.vars[V_KEY] = 0;
    if (k < 10) {
        v = game.vars + (k >> 3);
        bit = 1 << (k & 7);
        if (!(*v & bit)) {
            *v |= bit;
            game.key_list[game.vars[V_KEYS]++] = k;
            score_add(0x48, 0xE8, 1);
            show |= SHOW_PANEL;
        }
    }
    if (game.vars[V_STRENGTH] < 3) {
        if (game.vars[V_SPEED]) {
            game.vars[V_SPEED] = 0;
            crouch();
            show |= SHOW_VIEW;
        }
        if (!game.vars[V_STRENGTH] && !over)
            over = OVER_WEAK;
    } else if (game.vars[V_STRENGTH] < 5 && game.vars[V_SPEED] == 2)
        game.vars[V_SPEED] = 1;
    if (rules_power() >= 64 && !over)
        over = OVER_POWER;
}

void rules_second(void)
{
    /* WORKAROUND(z88dk bank-static-local-init): the plain form starts them at 5 and
     * 120 and counts down. */
    static uint8_t drain, grow;

    if (bolt_in)
        --bolt_in;
    if (++drain == 5) {
        drain = 0;
        if (spirits_here && game.vars[V_STRENGTH]) {
            --game.vars[V_STRENGTH];
            show |= SHOW_PANEL;
        }
    }
    if (++grow == 120) {
        grow = 0;
        ++game.spirit_power;
        show |= SHOW_PANEL;
    }
}
