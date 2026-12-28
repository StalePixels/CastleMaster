/* The original's beeper sounds. Channel 0 of the CTC gives an interrupt at each
 * change of the speaker, so the game goes on during a sound.
 *
 * The original gives the ROM's beeper routine a number: a half period is
 * 4 * number + 120 T-states of 3.5 MHz. The CTC counts at 1.75 MHz here, so that
 * is 2 * number + 60. A sound is a list of half periods, each with a count. While
 * the original works out the next tone, the speaker waits, so the first change of
 * each tone comes after that time and not after a half period. */
#include "game.h"

#define CTC_0        0x183B
#define TONES        232
#define GAP_COMPUTED 1650               /* the times before a tone, in counts */
#define GAP_COUNTED  188

typedef struct {
    uint16_t units;
    uint16_t edges;
} tone_t;

tone_t tones[TONES];
uint16_t tone_n;
uint16_t gap;
static uint8_t sound_list[60];          /* 4 bytes each: sound, start, start, times */
static uint8_t sound_steps[0x7565 - 0x74DC];

#ifndef HOST
#include <z80.h>

/* The interrupt's own state. */
static tone_t *now;
static uint16_t left;                   /* tones after this one */
static uint8_t wait_low, wait_high;     /* what is left of this half period */
static uint8_t speaker;

static void sound_isr(void) __naked
{
__asm
    push af
    push bc
    push hl
    ld a, (_wait_high)
    or a
    jr z, si_edge
    dec a
    ld (_wait_high), a
    jr nz, si_exit              ; the counter goes on with 256
    ld a, (_wait_low)
    jr si_set
si_edge:
    ld a, (_speaker)
    xor 0x10
    ld (_speaker), a
    out (0xFE), a
    ld hl, (_now)
    inc hl
    inc hl
    ld c, (hl)
    inc hl
    ld b, (hl)
    dec bc
    ld a, b
    or c
    jr nz, si_same
    inc hl
    ld (_now), hl
    ld hl, (_left)
    ld a, h
    or l
    jr z, si_end
    dec hl
    ld (_left), hl
    ld hl, _gap
    jr si_load
si_same:
    ld (hl), b
    dec hl
    ld (hl), c
    dec hl
    dec hl
si_load:
    ld a, (hl)
    ld (_wait_low), a
    inc hl
    ld h, (hl)
    ld l, a
    ld a, h
    ld (_wait_high), a
    or a
    ld a, 0
    jr nz, si_set
    ld a, l
si_set:
    ld bc, CTC_0
    ld l, 0x87
    out (c), l
    out (c), a
si_exit:
    pop hl
    pop bc
    pop af
    ei
    reti
si_end:
    ld bc, CTC_0
    ld a, 0x03
    out (c), a
    xor a
    out (0xFE), a
    jr si_exit
__endasm;
}
#endif

static void tone(uint16_t number, uint16_t times)
{
    if (tone_n != TONES) {
        tones[tone_n].units = (number << 1) + 60;
        tones[tone_n++].edges = times << 1;
    }
}

/* Puts sound n in `tones`. */
void sound_make(uint8_t n)
{
    const uint8_t *s = sound_list + ((n - 1) << 2), *p = sound_steps + (s[0] << 2), *q;
    uint16_t at = s[1] | (uint16_t)s[2] << 8, number, count;
    uint8_t times = s[3], groups, g, k;
    int16_t by;

    tone_n = 0;
    if (*p & 0x80) {
        if (*p != 0x81)
            return;                     /* the other kinds are in no sound that plays */
        gap = GAP_COUNTED;
        for (; times; --times) {
            number = at;
            count = p[1] | (uint16_t)p[2] << 8;
            by = (int16_t)(p[5] | (uint16_t)p[6] << 8);
            for (; count; --count) {
                tone(number, (p[3] | (uint16_t)p[4] << 8) + 1);
                number += by;
            }
        }
        return;
    }
    groups = *p++;
    gap = GAP_COMPUTED;
    for (; times; --times)
        for (g = groups, q = p; g; --g, q += 3)
            for (k = q[0]; k; --k) {
                number = at * 7;
                number = number > 30 ? number - 30 : 1;
                tone(number, (uint16_t)((uint16_t)q[2] * 0xD0 / at) + 2);
                at = (at + (int8_t)q[1]) & 0x0FFF;
            }
}

#ifndef HOST
void sound_start(void)
{
    orig_copy(sound_list, 0x74A0, sizeof sound_list);
    orig_copy(sound_steps, 0x74DC, sizeof sound_steps);
    *(uint16_t *)SP_PTR(0xBB06) = (uint16_t)sound_isr;  /* vector 3: the CTC's channel 0 */
    ZXN_NEXTREG(0xC5, 0x01);
}

void sound_stop(void)
{
    z80_outp(CTC_0, 0x03);
    z80_outp(0xFE, 0);
}

void sound_play(uint8_t n)
{
    sound_stop();
    sound_make(n);
    if (!tone_n)
        return;
    now = tones;
    left = tone_n - 1;
    wait_high = 0;
    speaker = 0;
    z80_outp(CTC_0, 0x87);
    z80_outp(CTC_0, 20);
}
#endif
