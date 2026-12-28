/* The state of the game. In main memory: every bank and every test reads it. */
#include "rules.h"

game_t game;
uint8_t over;
const obj_t *room_obj, *common_obj;
uint8_t room_objs, common_objs;
uint8_t room_scale, room_sky, room_attr, room_name;
uint8_t spirits_here;
uint8_t show;
uint8_t aiming, sight, aim_x, aim_y;
uint8_t touched;
uint8_t quarter, bolt_in;
uint8_t trigger, blocked, check_fall, check_crush, later_sound;
uint8_t obj_bytes[16], op_bytes[64];
int8_t sines[2 * (TURN + 1)];
