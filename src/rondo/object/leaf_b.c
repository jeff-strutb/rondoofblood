/*
 * Routines of single stage overlays that call nothing: an object's hit box by its frame, its place moved with its
 * scroll band, its velocity summed, and its stop when slot 16 is marked.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "enemy_objects.h"
#include "leaf_b.h"

enum {
    HIT_BOX_FIRST_FRAME = 0x25,
    HIT_BOX_DX = 0xB81D, HIT_BOX_DY = 0xB823, HIT_BOX_HALF_W = 0xB829, HIT_BOX_HALF_H = 0xB82F,
    HIT_BOX_WORK_C = 0xB835, HIT_BOX_WORK_B = 0xB83B, HIT_BOX_ROWS = 0xB841,
    LOW_BOX_FIRST_FRAME = 0x07, LOW_BOX_END_FRAME = 0x0E,
    SUM_MOST = 0x18, SUM_LEAST = 0xEE,      /* the middle byte's bounds, $18 and -$12 */
    MARKED_STATE_END = 0x07, MARKED_WAIT = 0x60, MARKED_FRAME = 0x1E, MARKED_ATTR = 0x10
};

/*
 * @routine 101B:7ED HitBoxByFrameRow101B
 * @run 70:B7ED
 * WHAT IT DOES: Gives the object the hit box of its animation frame (Stage 0A's overlay): frames from $25 on name a
 * row by the table at $B841, and the row's bytes become the box and OBJ_WORK_C and OBJ_WORK_B.
 * HOW: The frame less $25, the row, then six table reads and stores.
 * WAITS: no.
 * Entry: X object. Exit: A the last byte, N and Z from it, Y the row, C and V from the subtract, X kept.
 */
HitBoxRow HitBoxByFrameRow101B(uint8_t slot)
{
    HitBoxRow r;
    uint8_t value;

    r.index = sub_bytes(RD8(OBJ->frame[slot]), HIT_BOX_FIRST_FRAME, true);
    r.row = rd8((uint16_t)(HIT_BOX_ROWS + r.index.value));
    value = rd8((uint16_t)(HIT_BOX_DX + r.row));
    WR8(OBJ->hitbox_dx[slot], value);
    value = rd8((uint16_t)(HIT_BOX_DY + r.row));
    WR8(OBJ->hitbox_dy[slot], value);
    value = rd8((uint16_t)(HIT_BOX_HALF_W + r.row));
    WR8(OBJ->hitbox_half_w[slot], value);
    value = rd8((uint16_t)(HIT_BOX_HALF_H + r.row));
    WR8(OBJ->hitbox_half_h[slot], value);
    value = rd8((uint16_t)(HIT_BOX_WORK_C + r.row));
    WR8(OBJ->work_c[slot], value);
    r.last = rd8((uint16_t)(HIT_BOX_WORK_B + r.row));
    WR8(OBJ->work_b[slot], r.last);
    return r;
}

void hit_box_row_exit_shim(HitBoxRow r)
{
    cpu.a = r.last;
    abi_nz(r.last);
    cpu.y = r.row;
    abi_flag(P_C, r.index.carry);
    abi_flag(P_V, r.index.overflow);
}

void abi_HitBoxByFrameRow101B(void)
{
    hit_box_row_exit_shim(HitBoxByFrameRow101B(cpu.x));
}

/*
 * @routine 161C:31A HitBoxByFrameRange161C
 * @run 70:BB1A
 * WHAT IT DOES: Gives the object a low, forward hit box while its frame is 7 to 13, else a tall one (Stage 0E's overlay).
 * HOW: Two compares of the frame, four stores.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void HitBoxByFrameRange161C(uint8_t slot)
{
    uint8_t frame = RD8(OBJ->frame[slot]);

    if (frame >= LOW_BOX_FIRST_FRAME && frame < LOW_BOX_END_FRAME) {
        WR8(OBJ->hitbox_dx[slot], 0xF1);
        WR8(OBJ->hitbox_dy[slot], 0x0D);
        WR8(OBJ->hitbox_half_w[slot], 0x10);
        WR8(OBJ->hitbox_half_h[slot], 0x0B);
        return;
    }
    WR8(OBJ->hitbox_dx[slot], 0);
    WR8(OBJ->hitbox_dy[slot], 0);
    WR8(OBJ->hitbox_half_w[slot], 0x0C);
    WR8(OBJ->hitbox_half_h[slot], 0x16);
}

void abi_HitBoxByFrameRange161C(void)
{
    HitBoxByFrameRange161C(cpu.x);
}

/*
 * @routine 117B:299 MoveXWithScrollBand117B
 * @run 70:B299
 * WHAT IT DOES: Takes from the object's X what the scroll is ahead of its band's (Stage 0B's overlay); the Y
 * differences are left in zTemp02-03 and the Y fraction's also at ScrollBandYFracStep by band.
 * HOW: The band (OBJ_SCROLL_BAND, bits 0 to 6); four subtracts; the X difference, sign extended into zTemp10, off the
 * 24-bit position.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads more.
 */
void MoveXWithScrollBand117B(uint8_t slot)
{
    uint8_t band, value, other;
    Sum difference;

    band = (uint8_t)(RD8(OBJ->scroll_band[slot]) & 0x7F);

    value = RD8(SCROLL->x_frac[band]);
    other = rd8((uint16_t)(ScrollBandFirst + band));
    difference = sub_bytes(value, other, true);
    WR8(ZP->temp00, difference.value);
    value = RD8(SCROLL->x_lo[band]);
    other = rd8((uint16_t)(ScrollBgxLo + band));
    difference = sub_bytes(value, other, difference.carry);
    WR8(ZP->temp01, difference.value);

    value = RD8(SCROLL->y_frac[band]);
    other = rd8((uint16_t)(ScrollBandFourth + band));
    difference = sub_bytes(value, other, true);
    WR8(ZP->temp02, difference.value);
    wr8((uint16_t)(ScrollBandYFracStep + band), difference.value);
    value = RD8(SCROLL->y_lo[band]);
    other = rd8((uint16_t)(ScrollBgyLo + band));
    difference = sub_bytes(value, other, difference.carry);
    WR8(ZP->temp03, difference.value);

    WR8(ZP->temp10, 0);
    if ((RD8(ZP->temp01) & 0x80) != 0) {
        DEC8(ZP->temp10);
    }
    value = RD8(OBJ->x_frac[slot]);
    other = RD8(ZP->temp00);
    difference = sub_bytes(value, other, true);
    WR8(OBJ->x_frac[slot], difference.value);
    value = RD8(OBJ->x_lo[slot]);
    other = RD8(ZP->temp01);
    difference = sub_bytes(value, other, difference.carry);
    WR8(OBJ->x_lo[slot], difference.value);
    value = RD8(OBJ->x_hi[slot]);
    other = RD8(ZP->temp10);
    difference = sub_bytes(value, other, difference.carry);
    WR8(OBJ->x_hi[slot], difference.value);
}

void abi_MoveXWithScrollBand117B(void)
{
    MoveXWithScrollBand117B(cpu.x);
}

/*
 * @routine 0EBC:6B7 SumXVelocity0EBC
 * @run 70:BEB7
 * WHAT IT DOES: Adds the object's X velocity into a 24-bit sum of its own (Stage 09's overlay), keeping the sum's
 * middle byte between -$12 and $18.
 * HOW: The velocity sign extended through zTemp00 and added; two compares clamp.
 * WAITS: no.
 * Entry: X object, D clear. Exit: C from the middle byte's compare with its bound (PlaceByOffsets0EBC
 * adds it); X and Y kept.
 */
bool SumXVelocity0EBC(uint8_t slot)
{
    uint8_t value, other, middle;
    Sum sum;

    WR8(ZP->temp00, 0);
    if ((RD8(OBJ->vx_hi[slot]) & 0x80) != 0) {
        DEC8(ZP->temp00);
    }
    value = RD8(OBJ->vx_lo[slot]);
    other = RD8(OBJ->vx_sum_frac[slot]);
    sum = add_bytes(value, other, false);
    WR8(OBJ->vx_sum_frac[slot], sum.value);
    value = RD8(OBJ->vx_hi[slot]);
    other = RD8(OBJ->vx_sum[slot]);
    sum = add_bytes(value, other, sum.carry);
    WR8(OBJ->vx_sum[slot], sum.value);
    value = RD8(ZP->temp00);
    other = RD8(OBJ->vx_sum_hi[slot]);
    sum = add_bytes(value, other, sum.carry);
    WR8(OBJ->vx_sum_hi[slot], sum.value);

    middle = RD8(OBJ->vx_sum[slot]);
    if ((middle & 0x80) == 0) {
        if (middle >= SUM_MOST) {
            WR8(OBJ->vx_sum[slot], SUM_MOST);
        }
        return middle >= SUM_MOST;
    }
    if (middle < SUM_LEAST) {
        WR8(OBJ->vx_sum[slot], SUM_LEAST);
    }
    return middle >= SUM_LEAST;
}

void sum_x_velocity_exit_shim(bool carry)
{
    abi_flag(P_C, carry);
}

void abi_SumXVelocity0EBC(void)
{
    sum_x_velocity_exit_shim(SumXVelocity0EBC(cpu.x));
}

/*
 * @routine 0E0C:0F1 StopWhenSlot16Marked0E0C
 * @run 70:B8F1
 * WHAT IT DOES: While in states 1 to 6, stops the object once bit 7 of slot $10's OBJ_HIT_STATUS is set (Secret stage
 * 08's overlay): Y velocity, hit box and animation cleared, attribute bit 4, frame $1E, OBJ_WORK_E $60, state 7.
 * HOW: Two tests of the state, one of slot $10's byte, the stores.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads more.
 */
void StopWhenSlot16Marked0E0C(uint8_t slot)
{
    uint8_t state, attr;

    state = RD8(OBJ->state[slot]);
    if (state == 0 || state >= MARKED_STATE_END) {
        return;
    }
    if ((RD8(OBJ->hit_status[0x10]) & 0x80) == 0) {
        return;
    }
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    attr = RD8(OBJ->sprite_attr[slot]);
    WR8(OBJ->sprite_attr[slot], (uint8_t)(attr | MARKED_ATTR));
    WR8(OBJ->frame[slot], MARKED_FRAME);
    WR8(OBJ->work_e[slot], MARKED_WAIT);
    WR8(OBJ->state[slot], MARKED_STATE_END);
}

void abi_StopWhenSlot16Marked0E0C(void)
{
    StopWhenSlot16Marked0E0C(cpu.x);
}
