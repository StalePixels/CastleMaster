/* The inner loops of the view, in Z80N assembly. view.c has each in C, under
 * HOST, with the same name. poly_fill in C is in test/view/compare.c. */
#include "view.h"

int16_t tab_top, tab_down;              /* high 16 bits of the 24: at 127, and the step */
uint8_t tab_low[2];                     /* their low 8 bits: the step, the value */
int16_t proj[3];
uint8_t proj_sx, proj_sy;
uint8_t view_page;
static uint16_t cut_at;

/* Writes 128 words from `end` down: tab_top, then less by the step each time. */
void tab_fill(int16_t *end) __naked __z88dk_fastcall
{
    (void)end;
__asm
    di
    ld (tf_sp + 1), sp
    ld sp, hl
    ld hl, (_tab_top)
    ld de, (_tab_down)
    ld bc, (_tab_low)
    ld a, 8
tf_loop:
    ex af, af
REPT 16
    push hl
    ld a, b
    add a, c
    ld b, a
    adc hl, de
ENDR
    ex af, af
    dec a
    jp nz, tf_loop
tf_sp:
    ld sp, 0
    ei
    ret
__endasm;
}

/* One point of an object, with its place among the edges of the view. The tables
 * are in the order that this reads them. */
void point(uint8_t i, uint8_t x, uint8_t y, uint8_t z) __naked __z88dk_callee
{
    (void)i; (void)x; (void)y; (void)z;
__asm
    pop hl
    pop bc                      ; C = i, B = x
    pop de                      ; E = y, D = z
    push hl
pt_go:
    ld a, c
    add a, a
    add a, a
    add a, a
    ld hl, _points
    add hl, a
    push hl
    ld a, e
    add a, a
    ld iyh, a
    ld a, d
    add a, a
    ld iyl, a
    ld a, b
    add a, a
    ld l, a
    ld h, TAB_XX / 256
    ld e, (hl)
    inc l
    ld d, (hl)
    inc h
    ld b, (hl)
    dec l
    ld c, (hl)
    ld a, iyl
    ld l, a
    inc h                       ; TAB_XZ
    ld a, e
    add a, (hl)
    ld e, a
    inc l
    ld a, d
    adc a, (hl)
    ld d, a                     ; DE = x of the view
    inc h                       ; TAB_ZZ
    dec l
    ld a, c
    add a, (hl)
    ld c, a
    inc l
    ld a, b
    adc a, (hl)
    ld b, a                     ; BC = depth
    inc h                       ; TAB_YY
    ld a, iyh
    ld l, a
    ld a, (_pitched)
    or a
    jr nz, pt_pitched
    ld a, (hl)
    inc l
    ld h, (hl)
    ld l, a                     ; HL = y of the view
pt_edges:
    ld iyl, 0
    ld a, c
    sub e
    ld a, b
    sbc a, d
    jp p, pt_1
    ld iyl, OUT_RIGHT
pt_1:
    ld a, c
    add a, e
    ld a, b
    adc a, d
    jp p, pt_2
    inc iyl
    inc iyl
pt_2:
    ld a, c
    sub l
    ld a, b
    sbc a, h
    jp p, pt_3
    ld a, iyl
    add a, OUT_TOP
    ld iyl, a
pt_3:
    ld a, c
    add a, l
    ld a, b
    adc a, h
    ld a, iyl
    jp p, pt_4
    add a, OUT_LOW
pt_4:
    ex (sp), hl
    ld (hl), e
    inc hl
    ld (hl), d
    inc hl
    pop de
    ld (hl), e
    inc hl
    ld (hl), d
    inc hl
    ld (hl), c
    inc hl
    ld (hl), b
    inc hl
    ld (hl), a
    inc hl
    ld (hl), 0
    ld hl, _all_out
    and (hl)
    ld (hl), a
    ret

pt_pitched:                     ; BC = depth before it, DE = x, HL = TAB_YY + 2 y
    push de
    push hl
    ld a, (_pitch_cos)
    call pt_scale
    pop hl
    inc h                       ; TAB_ZY
    ld a, e
    add a, (hl)
    ld e, a
    inc l
    ld a, d
    adc a, (hl)
    ld d, a
    push de                     ; the depth
    dec h
    dec l
    push hl
    ld a, (_pitch_sin)
    call pt_scale
    ex de, hl
    add hl, hl
    ex de, hl
    pop hl
    ld a, (hl)
    inc l
    ld h, (hl)
    ld l, a
    ld a, (_pitch_down)
    or a
    jr z, pt_up
    add hl, de
    jr pt_tilted
pt_up:
    sbc hl, de
pt_tilted:
    pop bc
    pop de
    jr pt_edges

    ; DE = BC * A / 256, towards 0. Keeps BC
pt_scale:
    ld l, a
    bit 7, b
    jr z, pt_scale_up
    push bc
    xor a
    sub c
    ld c, a
    sbc a, a
    sub b
    ld b, a
    call pt_scale_up
    pop bc
    xor a
    sub e
    ld e, a
    sbc a, a
    sub d
    ld d, a
    ret
pt_scale_up:
    ld d, c
    ld e, l
    mul d, e
    ld h, d
    ld d, b
    ld e, l
    mul d, e
    ld a, h
    add de, a
    ret
__endasm;
}

/* proj_x, proj_y, proj_z to proj_sx (0 to 191) and proj_sy (0 to 111). The depth
 * is shifted up until bit 14 is set, x and y with it. A table then has
 * 96 / depth and 56 / depth. */
void project(void) __naked
{
__asm
    ld de, (_proj + 4)
    ld a, d
    or a
    jr z, pr_small
    ld hl, pr_shifts - 1        ; how far the top bit of D is from bit 6
    ld b, 1
    cp 16
    jr nc, pr_high
    ld b, 5
    swapnib
pr_high:
    and 0xF0
    swapnib
    add hl, a
    ld a, (hl)
    add a, b
    ld b, a
    dec b
    bsla de, b
    inc b
    jr pr_ready
pr_shifts:                      ; for 1 to 15
    defb 2, 1, 1, 0, 0, 0, 0
    defb 255, 255, 255, 255, 255, 255, 255, 255
pr_small:
    or e
    jr nz, pr_near
    ld a, 96
    ld (_proj_sx), a
    ld a, 56
    ld (_proj_sy), a
    ret
pr_near:
    ld d, e
    ld e, 0
    srl d
    rr e
    ld b, 8
pr_shift:
    bit 6, d
    jr nz, pr_ready
    inc b
    sla e
    rl d
    jr pr_shift
pr_ready:
    EXTERN _inverse_96
    EXTERN _inverse_56
    ex de, hl
    add hl, hl
    add hl, hl
    ld a, h
    ld hl, _inverse_96
    add hl, a
    ld e, (hl)
    inc h
    ld d, (hl)
    push de
    ld hl, _inverse_56
    add hl, a
    ld e, (hl)
    inc h
    ld d, (hl)
    ex de, hl
    push bc
    ld de, (_proj + 2)
    bit 7, d
    jr nz, pr_below
    bsla de, b
    call pr_mul
    ld b, a
    ld a, 56
    sub b
    jr nc, pr_y
    xor a
    jr pr_y
pr_below:
    xor a
    sub e
    ld e, a
    sbc a, a
    sub d
    ld d, a
    bsla de, b
    call pr_mul
    add a, 56
    cp 112
    jr c, pr_y
    ld a, 111
pr_y:
    ld (_proj_sy), a
    pop bc
    pop hl
    ld de, (_proj)
    bit 7, d
    jr nz, pr_left
    bsla de, b
    call pr_mul
    add a, 96
    cp 192
    jr c, pr_x
    ld a, 191
    jr pr_x
pr_left:
    xor a
    sub e
    ld e, a
    sbc a, a
    sub d
    ld d, a
    bsla de, b
    call pr_mul
    ld b, a
    ld a, 96
    sub b
    jr nc, pr_x
    xor a
pr_x:
    ld (_proj_sx), a
    ret
    ; A = DE * HL / 2^24, to the nearest
pr_mul:
    ld b, d
    ld c, e
    ld e, l
    mul d, e
    ld a, d
    ld d, c
    ld e, h
    mul d, e
    add a, d
    ld c, a
    ld a, 0
    adc a, a
    ld d, b
    ld e, h
    mul d, e
    ld h, a
    ld l, c
    add hl, de
    ld de, 128
    add hl, de
    ld a, h
    ret
__endasm;
}

uint8_t poly_put(const uint8_t *ring, uint8_t n) __naked __z88dk_callee
{
    (void)ring; (void)n;
__asm
    pop hl
    pop de                      ; ring
    dec sp
    pop bc                      ; B = n
    push hl
    push bc
    push de
    ld c, OUT_ALL
    ld iyl, 0
pp_edges:
    ld a, (de)
    inc de
    add a, a
    add a, a
    add a, a
    add a, 6
    ld hl, _points
    add hl, a
    ld a, (hl)
    ld l, a
    and c
    ld c, a
    ld a, l
    or iyl
    ld iyl, a
    djnz pp_edges
    pop de
    pop hl
    ld b, h
    ld a, c
    or a
    ld l, PUT_NONE
    ret nz
    ld a, iyl
    ld (_some_out), a
    or a
    ld l, PUT_CUT
    ret nz
    ld a, b
    ld (_poly_n), a
    ld hl, _poly_x
pp_next:
    ld a, (de)
    inc de
    push de
    push bc
    push hl
    ld c, a
    add a, a
    add a, a
    add a, a
    ld hl, _points + 7
    add hl, a
    ld a, (hl)
    or a
    jr nz, pp_known
    inc (hl)
    push bc
    ld de, 0xFFF9
    add hl, de
    ld de, _proj
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    call _project
    pop bc
    ld a, c
    ld hl, _on_screen
    add hl, a
    ld a, (_proj_sx)
    ld (hl), a
    ld a, 8
    add hl, a
    ld a, (_proj_sy)
    ld (hl), a
pp_known:
    ld a, c
    ld hl, _on_screen
    add hl, a
    ld c, (hl)
    ld a, 8
    add hl, a
    ld b, (hl)
    pop hl
    ld (hl), c
    ld a, MAX_POINTS
    ld d, h
    ld e, l
    add hl, a
    ld (hl), b
    ex de, hl
    inc hl
    pop bc
    pop de
    djnz pp_next
    ld l, PUT_DONE
    ret
__endasm;
}

/* Each row is 96 times PUSH. In C: memset of 192 bytes at each row of the view. */
void sky_fill(void) __naked
{
__asm
    push ix
    ld a, (_view_page)
    nextreg 0x52, a
    inc a
    nextreg 0x53, a
    ld ix, 0
    add ix, sp
    ld hl, _row_colours
    ld bc, VIEW_H_ * 256
sf_row:
    ld a, (hl)
    inc hl
    exx
    ld d, a
    ld e, a
    exx
    ld a, c
    exx
    ld h, a
    ld l, VIEW_X_LAST + 1
    di
    ld sp, hl
REPT 96
    push de
ENDR
    ld sp, ix
    ei
    exx
    inc c
    dec b
    jp nz, sf_row
    nextreg 0x52, DB_PAGE
    nextreg 0x53, DB_PAGE_2
    pop ix
    ret
__endasm;
}

static int16_t *column_to;

void column(uint8_t i, uint8_t x, uint8_t z) __naked __z88dk_callee
{
    (void)i; (void)x; (void)z;
__asm
    pop hl
    pop bc                      ; C = i, B = x
    dec sp
    pop de                      ; D = z
    push hl
    ld a, (_pitched)
    or a
    jr z, cl_level
    ld a, (_column_y)
    ld e, a
    push bc
    push de
    call pt_go
    pop de
    pop bc
    ld a, (_column_y + 1)
    ld e, a
    inc c
    inc c
    jp pt_go
cl_level:
    ld a, c
    add a, a
    add a, a
    add a, a
    ld hl, _points
    add hl, a
    ld (_column_to), hl
    ld a, d
    add a, a
    ld iyl, a
    ld a, b
    add a, a
    ld l, a
    ld h, TAB_XX / 256
    ld e, (hl)
    inc l
    ld d, (hl)
    inc h
    ld b, (hl)
    dec l
    ld c, (hl)
    ld a, iyl
    ld l, a
    inc h                       ; TAB_XZ
    ld a, e
    add a, (hl)
    ld e, a
    inc l
    ld a, d
    adc a, (hl)
    ld d, a
    inc h                       ; TAB_ZZ
    dec l
    ld a, c
    add a, (hl)
    ld c, a
    inc l
    ld a, b
    adc a, (hl)
    ld b, a
    ld iyl, 0
    ld a, c
    sub e
    ld a, b
    sbc a, d
    jp p, cl_1
    ld iyl, OUT_RIGHT
cl_1:
    ld a, c
    add a, e
    ld a, b
    adc a, d
    jp p, cl_2
    inc iyl
    inc iyl
cl_2:
    ld a, iyl
    ld iyh, a
    push de
    ld hl, cl_low
    push hl
    ld hl, (_column_to)
    push hl
    ld hl, (_column_at)
    jp pt_2
cl_low:
    pop de
    ld a, iyh
    ld iyl, a
    ld hl, (_column_to)
    ld a, 16
    add hl, a
    push hl
    ld hl, (_column_at + 2)
    jp pt_2
__endasm;
}

static int16_t clip_was, clip_now;

/* One edge of the view: L is OUT_*. The distance of a point from it is z - x, z + x,
 * z - y or z + y, so the code writes that into itself. */
void clip_edge(uint8_t edge) __naked __z88dk_fastcall
{
    (void)edge;
__asm
    push ix
    ld a, l
    cp OUT_TOP
    ld h, 0
    jr c, ce_x
    ld h, 2
ce_x:
    and OUT_RIGHT | OUT_TOP
    ld a, 0x52                  ; sbc hl, de
    jr nz, ce_minus
    ld a, 0x5A                  ; adc hl, de
ce_minus:
    ld (ce_sum + 1), a
    ld a, h
    ld (ce_low + 2), a
    inc a
    ld (ce_high + 2), a
    ld a, (_clip_n)
    ld b, a
    dec a
    ld d, a
    ld e, 6
    mul d, e
    ld iy, (_clip_from)
    push iy
    add iy, de
    call ce_distance
    ld (_clip_was), hl
    push iy
    pop ix
    pop iy
    ld hl, (_clip_to)
    ld (ce_to + 1), hl
    xor a
    ld (_clip_n), a
ce_next:
    push bc
    call ce_distance
    ld (_clip_now), hl
    ld de, (_clip_was)
    ld a, h
    xor d
    jp p, ce_same
    bit 7, d
    jr nz, ce_enters
    ex de, hl
    call ce_cut
    jr ce_same
ce_enters:
    push ix
    push iy
    pop ix
    pop iy
    call ce_cut
    push ix
    push iy
    pop ix
    pop iy
ce_same:
    ld a, (_clip_now + 1)
    rla
    jr c, ce_outside
    push iy
    pop hl
    ld de, (ce_to + 1)
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ld (ce_to + 1), de
    ld hl, _clip_n
    inc (hl)
ce_outside:
    ld hl, (_clip_now)
    ld (_clip_was), hl
    push iy
    pop ix
    ld de, 6
    add iy, de
    pop bc
    dec b
    jp nz, ce_next
    pop ix
    ret

    ; HL = how far the point at IY is inside
ce_distance:
    ld l, (iy+4)
    ld h, (iy+5)
ce_low:
    ld e, (iy+0)
ce_high:
    ld d, (iy+1)
    or a
ce_sum:
    sbc hl, de
    ret

    ; A point between IX, inside by HL, and IY, outside by -DE
ce_cut:
    ld a, l
    sub e
    ld e, a
    ld a, h
    sbc a, d
    ld d, a
    ld a, 16
cs_loop:
    add hl, hl
    jr c, cs_over
    sbc hl, de
    jr nc, cs_one
    add hl, de
    jr cs_bit
cs_over:
    or a
    sbc hl, de
cs_one:
    or a
cs_bit:
    rl c
    rl b
    dec a
    jr nz, cs_loop
    ld a, c
    cpl
    ld l, a
    ld a, b
    cpl
    ld h, a
    ld (_cut_at), hl
    ld e, (ix+0)
    ld d, (ix+1)
    ld l, (iy+0)
    ld h, (iy+1)
    call ct_between
    ld e, (ix+2)
    ld d, (ix+3)
    ld l, (iy+2)
    ld h, (iy+3)
    call ct_between
    ld e, (ix+4)
    ld d, (ix+5)
    ld l, (iy+4)
    ld h, (iy+5)
    call ct_between
    ex de, hl                   ; the depth: x or y is the same, or its negative
    ld a, (ce_sum + 1)
    cp 0x52
    jr z, ce_edge
    xor a
    sub l
    ld l, a
    sbc a, a
    sub h
    ld h, a
ce_edge:
    ex de, hl
    ld hl, (ce_to + 1)
    ld bc, 0xFFFA
    add hl, bc
    ld a, (ce_low + 2)
    add hl, a
    ld (hl), e
    inc hl
    ld (hl), d
    ld a, (ce_low + 2)
    or a
    jr z, ce_made
    call ce_side                ; between two points on the right or the left edge,
    or a                        ; it is there too
    jr z, ce_made
    ld c, a
    push ix
    push iy
    pop ix
    call ce_side
    pop ix
    cp c
    jr nz, ce_made
    ld hl, (ce_to + 1)
    dec hl
    ld d, (hl)
    dec hl
    ld e, (hl)
    dec a
    jr z, ce_right
    xor a
    sub e
    ld e, a
    sbc a, a
    sub d
    ld d, a
ce_right:
    ld bc, 0xFFFC
    add hl, bc
    ld (hl), e
    inc hl
    ld (hl), d
ce_made:
    ld hl, _clip_n
    inc (hl)
    ret

    ; A = 1 when the point at IX is on the right edge, 2 on the left, or 0
ce_side:
    ld l, (ix+0)
    ld h, (ix+1)
    ld e, (ix+4)
    ld d, (ix+5)
    or a
    sbc hl, de
    ld a, 1
    ret z
    add hl, de
    add hl, de
    ld a, h
    or l
    ld a, 2
    ret z
    xor a
    ret

    ; DE + (HL - DE) * cut_at, to the next word of clip_to
ct_between:
    or a
    sbc hl, de
    push de
    jp m, ct_neg
    call ct_mul
    pop de
    add hl, de
    jr ct_put
ct_neg:
    xor a
    sub l
    ld l, a
    sbc a, a
    sub h
    ld h, a
    call ct_mul
    ex de, hl
    pop hl
    or a
    sbc hl, de
ct_put:
    ex de, hl
ce_to:
    ld hl, 0
    ld (hl), e
    inc hl
    ld (hl), d
    inc hl
    ld (ce_to + 1), hl
    ret
ct_mul:                         ; HL = HL * cut_at / 65536, all 32 bits of it
    ld b, h
    ld c, l
    ld hl, (_cut_at)
    ld d, c
    ld e, l
    mul d, e
    ld a, d
    ld d, b
    ld e, l
    mul d, e
    add de, a
    ld a, h
    ex de, hl
    ld d, c
    ld e, a
    ld c, a
    mul d, e
    add hl, de
    ld a, 0
    adc a, a
    ld d, b
    ld e, c
    mul d, e
    ld l, h
    ld h, a
    add hl, de
    ret
__endasm;
}

/* --- the order of the objects: order.c has them in C -----------------------*/

/* How many objects the one with this row of planes can hide, with the camera at
 * order_side. */
uint8_t order_count(const uint8_t *row) __naked __z88dk_fastcall
{
    (void)row;
__asm
    ld a, (_things_n)
    ld b, a
    ld a, (_order_side)
    ld c, a
    ld d, 0
oc_next:
    ld a, (hl)
    inc hl
    or a
    jr z, oc_no
    and c
    jr nz, oc_no
    inc d
oc_no:
    djnz oc_next
    ld l, d
    ret
__endasm;
}

/* The object with this row is in the list: what can hide it waits for one less. */
void order_drop(const uint8_t *row) __naked __z88dk_fastcall
{
    (void)row;
__asm
    ld a, (_things_n)
    ld b, a
    ld iy, _order_waits
od_next:
    ld a, (hl)
    inc hl
    or a
    jr z, od_no
    and (iy + MAX_THINGS)
    jr nz, od_no
    ld a, (iy + 0)
    inc a
    jr z, od_no
    dec (iy + 0)
od_no:
    inc iy
    djnz od_next
    ret
__endasm;
}

/* The first object that waits for nothing, or 255. */
uint8_t order_free(void) __naked
{
__asm
    ld hl, _order_waits
    ld a, (_things_n)
    ld c, a
    ld b, 0
    ld e, a
    xor a
    cpir
    ld l, 255
    ret nz
    ld a, e
    sub c
    dec a
    ld l, a
    ret
__endasm;
}

/* Fills the polygon in poly_x, poly_y. An edge that goes down is in EDGE_A, one
 * that goes up in EDGE_B, so the two sides are in one table each. A row is one run
 * of PUSH. The hidden buffer's first 64 rows are in slots 0 and 1; the rest goes
 * in slots 2 and 3 for the fill, where the rooms' data is at other times. */
void poly_fill(void) __naked
{
__asm
    push ix
    ld a, (_poly_n)
    ld b, a
    dec a
    ld hl, _poly_x
    add hl, a
    ld e, (hl)
    ld a, MAX_POINTS
    add hl, a
    ld d, (hl)                  ; E, D: the point before
    ld hl, _poly_x
    ld iy, 0xFF00               ; the first row, the last row
pf_next:
    ld c, (hl)
    push hl
    ld a, MAX_POINTS
    add hl, a
    ld a, (hl)
    push bc
    push af
    cp iyh
    jr nc, pf_not_first
    ld iyh, a
pf_not_first:
    cp iyl
    jr c, pf_not_last
    ld iyl, a
pf_not_last:
    cp d
    jp z, pf_flat
    ld b, EDGE_A / 256
    jr nc, pf_edge
    ld l, a
    ld a, d
    ld d, l
    ld l, e
    ld e, c
    ld c, l
    ld b, EDGE_B / 256
pf_edge:                        ; from E, D down to C, A
    sub d
    ld ixl, a
    ld h, b
    ld l, d
    push hl
    ld b, e
    ld ixh, 0
    ld a, c
    sub e
    jr nc, pf_right
    neg
    ld ixh, 1
pf_right:
    ld c, a
    ld a, ixl
    EXTERN _inverse_row
    ld hl, _inverse_row
    add hl, a
    ld e, (hl)
    ld a, 128
    add hl, a
    ld a, (hl)
    ld d, c
    mul d, e
    ld l, d
    ld h, 0
    ld d, c
    ld e, a
    mul d, e
    add hl, de
    ex de, hl
    ld a, ixh
    or a
    jr z, pf_step
    xor a
    sub e
    ld e, a
    sbc a, a
    sub d
    ld d, a
pf_step:
    ld a, b
    add a, VIEW_X
    ld h, a
    ld l, 0x80
    pop bc
    inc ixl
pf_walk:
    ld a, h
    ld (bc), a
    inc c
    add hl, de
    dec ixl
    jp nz, pf_walk
pf_flat:
    pop af
    ld d, a
    pop bc
    ld e, c
    pop hl
    inc hl
    dec b
    jp nz, pf_next

    ld a, iyl
    sub iyh
    jr z, pf_one_row
    ld b, a                     ; rows less 1
    ld a, (_poly_n)
    cp 2
    jr nz, pf_rows
    ld h, EDGE_B / 256          ; a line: each row goes on to the next one
    ld a, iyh
    ld l, a
pf_line:
    inc l
    ld a, (hl)
    dec l
    ld (hl), a
    inc l
    djnz pf_line
    jr pf_rows
pf_one_row:                     ; from the least x to the greatest
    ld a, (_poly_n)
    ld b, a
    ld hl, _poly_x
    ld de, 0xFF00
pf_wide:
    ld a, (hl)
    inc hl
    cp d
    jr nc, pf_not_least
    ld d, a
pf_not_least:
    cp e
    jr c, pf_not_most
    ld e, a
pf_not_most:
    djnz pf_wide
    ld h, EDGE_A / 256
    ld a, iyh
    ld l, a
    ld a, d
    add a, VIEW_X
    ld (hl), a
    inc h
    ld a, e
    add a, VIEW_X
    ld (hl), a

pf_rows:
    ld a, iyl
    cp 64
    jr c, pf_mapped
    ld a, (_view_page)
    nextreg 0x52, a
    inc a
    nextreg 0x53, a
pf_mapped:
    ld a, (_poly_colour)
    ld d, a
    ld e, a
    exx
    ld d, a
    ld e, a
    ld b, 0
    exx
    ld c, iyh
    ld a, iyl
    sub c
    inc a
    ld b, a
    ld ix, 0
    add ix, sp
pf_row:
    ld h, EDGE_A / 256
    ld l, c
    ld a, (hl)
    inc h
    ld l, (hl)
    cp l
    jr c, pf_ordered
    ld h, a
    ld a, l
    ld l, h
pf_ordered:
    sub l
    neg
    inc a                       ; pixels
    ld h, c
    srl a
    jr c, pf_odd
    inc l
    jr pf_pairs
pf_odd:
    ld (hl), e
    or a
    jr z, pf_done
pf_pairs:
    di
    ld sp, hl
    exx
    ld c, a
    ld hl, pf_end
    or a
    sbc hl, bc
    jp (hl)
REPT 96
    push de
ENDR
pf_end:
    exx
    ld sp, ix
    ei
pf_done:
    inc c
    dec b
    jp nz, pf_row
    ld a, iyl
    cp 64
    jr c, pf_exit
    nextreg 0x52, DB_PAGE
    nextreg 0x53, DB_PAGE_2
pf_exit:
    pop ix
    ret
__endasm;
}
