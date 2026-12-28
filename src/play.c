/* The game: a pass of the rules, then the picture on its way to it. In main
 * memory, because it calls all the banks. */
#include <string.h>
#include "game.h"

#define PASS   16                       /* steps: the original's pass takes about 0.3 s */
#define LEVEL  8                        /* for the head to go level */
#define BLOCKED 4                       /* a step into a wall: the original reads the keys
                                           and plays its sound in about 80 ms */

static uint8_t in_seconds, in_ten;
static volatile uint8_t tick;
static uint8_t last_step;
static uint8_t key_map[62];
static uint8_t eye_left, last_eye;

/* The clock of the rules: once a second, and a tick for the scripts each ten. */
static void clock_run(void)
{
    uint8_t n = steps - last_step;

    last_step += n;
    in_seconds += n;
    while (in_seconds >= 50) {
        in_seconds -= 50;
        RULES(go_second);
        if (++in_ten == 10) {
            in_ten = 0;
            tick = 1;
        }
    }
}

static void clock_skip(void)            /* the clock stands during a page */
{
    last_step = steps;
}

/* --- what the rules ask for ------------------------------------------------*/

void do_sound(uint8_t n)
{
    sound_play(n);
}

#define TEXTS 0x6CBC
#define NAMES 0x6DBC

void do_text(uint8_t n)
{
    panel_text = TEXTS + 16 * n;
    PANEL(panel_name);
    pause_left = 50;
}

void do_wait(uint8_t n)
{
    pause_for(n);
    clock_skip();
}

void do_riddle(uint8_t n)
{
    riddle_n = n;
    sprite_off(SPR_POINTER);
    PANEL(riddle);
    clock_skip();
    show |= SHOW_VIEW | SHOW_MELT | SHOW_JUMP;
}

uint8_t do_pick(void)
{
    cam.x = game.x;
    cam.y = game.y;
    cam.z = game.z;
    cam.yaw = (uint16_t)game.yaw << 4;
    cam.pitch = (uint16_t)game.pitch << 4;
    VIEW(view_aim);
    return touched_at;
}

/* From the hand to the pointer, smaller on its way. */
void do_throw(void)
{
    uint8_t i, f = steps;

    sound_play(5);
    for (i = 0; i != 8; ++i) {
        sprite_put(SPR_ROCK, 32 + VIEW_X + 96 - 4 + (((int16_t)aim_x - 96) * i >> 3),
                   (uint8_t)(32 + VIEW_Y + 108 - ((aim_y - 0) * i >> 3)), PAT_ROCK + (i >> 1));
        while (f == steps)
            ;
        f = steps;
    }
    sprite_off(SPR_ROCK);
    sound_play(4);
}

void do_fall(void)
{
    sound_play(6);
    PANEL(view_black);
    PANEL(melt);
}

/* --- the picture ----------------------------------------------------------*/

static void sight_show(void)
{
    if (aiming)
        sprite_put(SPR_POINTER, 32 + VIEW_X + aim_x - 5, 32 + VIEW_Y + 111 - aim_y - 4, PAT_POINTER);
    else if (sight)
        sprite_put(SPR_POINTER, 32 + VIEW_X + 96 - 3, 32 + VIEW_Y + 56 - 3, PAT_SIGHT);
    else
        sprite_off(SPR_POINTER);
}

static void panel_show(void)
{
    rules_level = (uint8_t)(uint16_t)RULES(go_power);
    PANEL(panel_update);
}

/* The shorter way round, in the camera's steps. */
static int16_t turn_by(uint8_t to, int16_t from)
{
    int16_t d = ((int16_t)to << 4) - from;

    if (d >= ANGLE / 2)
        d -= ANGLE;
    else if (d < -(ANGLE / 2))
        d += ANGLE;
    return d;
}

static int16_t part(int16_t whole, uint8_t t, uint8_t all)
{
    return (int16_t)((int32_t)whole * t / all);
}

/* `all` steps from the old place to the new one. When the last move has only just
 * ended, this one starts at the time that it was due to end: the time of its last
 * picture and of the rules does not slow the player down. */
static void camera_to(uint8_t all)
{
    static uint8_t due;
    camera_t from;
    int16_t dx, dy, dz, turn, tilt;
    uint8_t t = 0, start = steps;

    if ((uint8_t)(start - due) < PASS * 3 / 4)
        start = due;
    due = start + all;

    memcpy(&from, &cam, sizeof from);
    dx = game.x - from.x;
    dy = game.y - from.y;
    dz = game.z - from.z;
    turn = turn_by(game.yaw, from.yaw);
    tilt = turn_by(game.pitch, from.pitch);
    do {
        t = steps - start;
        if (!t)
            t = 1;
        if (t >= all - 1)               /* not one more picture for the last step */
            t = all;
        cam.x = from.x + part(dx, t, all);
        cam.y = from.y + part(dy, t, all);
        cam.z = from.z + part(dz, t, all);
        cam.yaw = from.yaw + part(turn, t, all);
        if (cam.yaw < 0)
            cam.yaw += ANGLE;
        else if (cam.yaw >= ANGLE)
            cam.yaw -= ANGLE;
        cam.pitch = from.pitch + part(tilt, t, all);
        if (cam.pitch < 0)
            cam.pitch += ANGLE;
        else if (cam.pitch >= ANGLE)
            cam.pitch -= ANGLE;
        VIEW(view_frame);
        flip();
        clock_run();
        keys_watch();
    } while (t != all);
}

static void camera_set_now(void)
{
    cam.x = game.x;
    cam.y = game.y;
    cam.z = game.z;
    cam.yaw = (uint16_t)game.yaw << 4;
    cam.pitch = (uint16_t)game.pitch << 4;
}

static uint8_t name_due;

static void picture_now(void)
{
    static uint8_t was;

    RULES(go_settle);
    was = show;
    show = 0;
    if (was & (SHOW_THINGS | SHOW_ROOM))
        VIEW(view_room);
    if (was & SHOW_PANEL)
        panel_show();
    if (later_sound) {
        sound_play(later_sound);
        later_sound = 0;
    }
    if (was & SHOW_ROOM)
        name_due = 1;
    if (was & (SHOW_VIEW | SHOW_ROOM)) {
        if (over != OVER_CRUSHED) {
            if (was & SHOW_JUMP)
                camera_set_now();
            if (was & SHOW_MELT) {
                camera_set_now();
                VIEW(view_frame);
                PANEL(melt);
            } else
                camera_to(was & SHOW_LEVEL ? LEVEL : PASS);
        }
    }
    if (was & SHOW_NAME)
        name_due = 1;
    show &= SHOW_PANEL;
}

/* A script asks for a picture in the middle of its work. It stays for the time that
 * the original takes to draw the next one. */
void do_picture(void)
{
    picture_now();
    pause_for(PASS);
}

/* The name of the room, when a text has been there for its time. */
static void name_show(void)
{
    if (name_due && !pause_left) {
        name_due = 0;
        panel_text = NAMES + 16 * room_name;
        PANEL(panel_name);
    }
}

static void gate_move(uint8_t up)
{
    uint8_t h, f = steps;

    if (up)
        for (h = 0; h < 112; h += 1) {
            gate_at(h);
            while (f == steps)
                ;
            f = steps;
        }
    else {
        for (h = 112; h; --h) {
            gate_at(h - 1);
            while (f == steps)
                ;
            f = steps;
        }
        sound_play(9);
        pause_for(15);
        return;
    }
    gate_off();
    sound_play(7);
}

/* The commands of a key: 3 bytes for a key with one while the pointer moves, then
 * 2 for the others. */
static uint8_t command_of(uint8_t c)
{
    uint8_t i;
    const uint8_t *p = key_map;

    for (i = 12; i; --i, p += 3)
        if (*p == c)
            return aiming ? p[2] : p[1];
    for (i = 13; i; --i, p += 2)
        if (*p == c)
            return p[1];
    return 0;
}

static void commands(void)
{
    uint8_t i, c, n = key_n;
    static uint8_t codes[5];

    memcpy(codes, key_codes, 5);
    for (i = 0; i != n && !over; ++i) {
        c = command_of(codes[i]);
        if (!c)
            continue;
        if (c == CMD_INFO) {
            if (n != 1)
                continue;
            sprite_off(SPR_POINTER);
            PANEL(info);
            clock_skip();
            if (loaded) {
                loaded = 0;
                RULES(go_loaded);
            }
            return;
        }
        if (c >= CMD_LEFT && c <= CMD_DOWN)
            eye = c == CMD_UP ? 1 : c == CMD_DOWN ? 2 : c == CMD_LEFT ? 3 : 4;
        else if (c == CMD_FORWARD || c == CMD_BACK)
            eye = c == CMD_FORWARD ? 9 : 10;
        else if (c == CMD_LEVEL)
            eye = 6;
        else
            eye = 0;
        if (eye) {
            eye_left = PASS + 2;
            PANEL(panel_eye);
        }
        command_now = c;
        RULES(go_do);
    }
}

/* Keys that go on while they are down: the steps, the turns, the rocks and the pointer. The
 * original does the same with the switches, which then go on and off. */
static uint8_t keys_ready(void)
{
    static uint8_t held;
    uint8_t c = keys_taken(), k;

    if (!c) {
        held = 0;
        return 0;
    }
    if (c == 0x7F && key_n > 1)
        c = key_codes[1];
    k = command_of(c);
    if (c != held) {
        held = c;
        return 1;
    }
    return (k >= CMD_FORWARD && k <= CMD_DOWN) || k == CMD_THROW || (k >= CMD_AIM_RIGHT && k <= CMD_AIM_UP);
}

/* Each 10 to 73 seconds. Inside, nobody sees it. */
static void lightning(void)
{
    uint8_t n;

    if (room_sky) {
        sound_play(8);
        for (n = 2; n; --n) {
            bolt_in = 0;
            VIEW(view_frame);
            flip();
            pause_for(5);
            bolt_in = 1;
            VIEW(view_frame);
            flip();
            pause_for(3);
        }
    }
    bolt_in = 10 + (ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L) & 63);
}

static void pass(void)
{
    uint8_t t, seen = shown;

    clock_run();
    RULES(go_begin);
    if (over)
        return;                         /* won */
    if (check_fall) {
        RULES(go_falling);
        key_n = 0;
    } else if (keys_ready())
        commands();
    else if (!tick)
        goto still;
    t = tick;
    tick = 0;
    tick_now = t;
    RULES(go_finish);
still:
    if (!over || show)
        picture_now();
    if (!bolt_in)
        lightning();
    if (eye_left) {
        t = steps - last_eye;
        last_eye = steps;
        if (t >= eye_left) {
            eye_left = 0;
            eye = 0;
            PANEL(panel_eye);
        } else
            eye_left -= t;
    } else
        last_eye = steps;
    sight_show();
    name_show();
    if (seen == shown) {                /* nothing moved */
        t = steps;
        do
            wait_frame();
        while ((trigger & TRIG_MOVE) && (uint8_t)(steps - t) < BLOCKED);
    }
}

void play(void)
{
    if (!key_map[0]) {
        orig_copy(key_map, 0x7565, sizeof key_map);
        orig_copy(obj_bytes, 0x6B1D, sizeof obj_bytes);
        orig_copy(op_bytes, 0x6B2D, 49);
        orig_copy(sines, 0x7299, sizeof sines);
    }
    playing = 1;
    PANEL(front);
    /* Sinclair keys: 9 and 8 for forward and back, 6 and 7 to turn. */
    if (joystick == 1) {
        key_map[0] = '9';
        key_map[9] = '8';
        key_map[18] = '6';
        key_map[27] = '7';
    } else {
        key_map[0] = '7';
        key_map[9] = '6';
        key_map[18] = '5';
        key_map[27] = '8';
    }
    RULES(go_new);
    bolt_in = 10 + (steps & 63);
    show = 0;
    VIEW(view_room);
    camera_set_now();
    VIEW(view_frame);
    panel_show();
    gate_at(0);
    flip();
    VIEW(view_frame);
    gate_move(1);
    playing = 1;
    name_due = 1;
    pause_left = 0;
    clock_skip();
    while (!over)
        pass();
    playing = 1;
    sprite_off(SPR_POINTER);
    panel_show();
    if (over != OVER_WON)
        gate_move(0);
    PANEL(over_page);
    gate_off();
}
