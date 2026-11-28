/*
 * More routines of single stage overlays that call nothing: speeds and hit boxes from tables, a place from the level
 * position, a screen tile's address.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "enemy_objects.h"
#include "leaf_b2.h"

enum {
    PLACE_COUNTS = 0xB112,          /* OBJ_WORK_H then G by start argument */
    FACING_ROWS = 0xC934,           /* the first row by facing */
    FACING_SPEEDS = 0xC936,         /* X then Y speed words, four bytes a row */
    SWING_HALVES = 0xC41E,          /* the raster stage by the half of the swing */
    SWING_ADVANCE = 0x04, SWING_MOST = 0x18, SWING_HALF_STEP = 0x80,
    HIT_STATE = 0x06,
    SPEED_TARGETS = 0xB1CC, SPEED_STEPS = 0xB1D0,
    BOX_ROWS = 0xD2FD,              /* a box number by frame less 2 */
    BOXES = 0xD8A6,                 /* X and Y offset, half width and half height */
    BOX_FIRST_FRAME = 0x02, BOX_WIDER = 0x08,
    LAUNCH_SPEEDS = 0xB4AB, LAUNCH_FRAME = 0x11, LAUNCH_WAIT = 0x20
};

/* A byte of a table at an index, offset from its start. */
static uint8_t table_byte(uint16_t table, uint8_t index)
{
    return rd8((uint16_t)(table + index));
}

/*
 * @routine 117B:14A PlaceAtLevelWhenCount117B
 * @run 70:B14A
 * WHAT IT DOES: With OBJ_WORK_F 0 and OBJ_WORK_G-H at the count the table at $B112 gives for its start argument, puts the object at
 * the level X kept in OBJ_WORK_J-K (Stage 0B's overlay).
 * HOW: Loads, adds and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void PlaceAtLevelWhenCount117B(uint8_t slot)
{
    uint8_t index, count, value, other;
    Sum difference;

    if (RD8(OBJ->work_f[slot]) != 0) {
        return;
    }
    index = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
    count = RD8(OBJ->work_h[slot]);
    if (count != table_byte(PLACE_COUNTS, index)) {
        return;
    }
    count = RD8(OBJ->work_g[slot]);
    if (count != table_byte(PLACE_COUNTS + 1, index)) {
        return;
    }
    value = RD8(OBJ->work_k[slot]);
    other = rd8(ScrollXLo);
    difference = sub_bytes(value, other, true);
    WR8(OBJ->x_lo[slot], difference.value);
    value = RD8(OBJ->work_j[slot]);
    other = rd8(ScrollXHiScreen);
    difference = sub_bytes(value, other, difference.carry);
    WR8(OBJ->x_hi[slot], difference.value);
}

void abi_PlaceAtLevelWhenCount117B(void)
{
    PlaceAtLevelWhenCount117B(cpu.x);
}

/*
 * @routine 0EBE:107 SpeedByFacingAndStep0EBE
 * @run 71:C907
 * WHAT IT DOES: Gives the object the speeds of its facing and OBJ_WORK_D from the tables at $C934, and counts its state on
 * (Stage 09's overlay).
 * HOW: Loads, adds and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void SpeedByFacingAndStep0EBE(uint8_t slot)
{
    uint8_t facing, row, value;

    facing = RD8(OBJ->facing_left[slot]);
    value = table_byte(FACING_ROWS, facing);
    WR8(ZP->temp00, value);
    value = (uint8_t)(RD8(OBJ->work_d[slot]) << 2);
    row = (uint8_t)(value + RD8(ZP->temp00));
    value = table_byte(FACING_SPEEDS + 1, row);
    WR8(OBJ->vx_hi[slot], value);
    value = table_byte(FACING_SPEEDS, row);
    WR8(OBJ->vx_lo[slot], value);
    value = table_byte(FACING_SPEEDS + 3, row);
    WR8(OBJ->vy_hi[slot], value);
    value = table_byte(FACING_SPEEDS + 2, row);
    WR8(OBJ->vy_lo[slot], value);
    INC8(OBJ->state[slot]);
}

void abi_SpeedByFacingAndStep0EBE(void)
{
    SpeedByFacingAndStep0EBE(cpu.x);
}

/*
 * @routine 13FD:3F2 SwingStep13FD
 * @run 71:C3F2
 * WHAT IT DOES: Counts OBJ_WORK_F on by 4, gives zero page $9E the byte at $C41E its bit 7 picks, and adds half a step to
 * OBJ_WORK_G-H up to $18 (secret stage 0C's overlay).
 * HOW: Loads, adds and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void SwingStep13FD(uint8_t slot)
{
    uint8_t angle, half, value;
    Sum sum;

    sum = add_bytes(RD8(OBJ->work_f[slot]), SWING_ADVANCE, false);
    angle = sum.value;
    WR8(OBJ->work_f[slot], angle);
    /* two ROLs bring the angle's bit 7 down to bit 0 */
    half = (uint8_t)((angle >> 7) & 0x01);
    value = table_byte(SWING_HALVES, half);
    wr8(zRasterStage, value);
    if (RD8(OBJ->work_g[slot]) >= SWING_MOST) {
        return;
    }
    sum = add_bytes(RD8(OBJ->work_h[slot]), SWING_HALF_STEP, false);
    WR8(OBJ->work_h[slot], sum.value);
    sum = add_bytes(RD8(OBJ->work_g[slot]), 0, sum.carry);
    WR8(OBJ->work_g[slot], sum.value);
}

void abi_SwingStep13FD(void)
{
    SwingStep13FD(cpu.x);
}

/*
 * @routine 12DC:35C HitStopToState6_12DC
 * @run 70:BB5C
 * WHAT IT DOES: Under state 6, once hit: stopped with no hit box, the animation restarted, state 6 (Stage 0C's overlay).
 * HOW: Loads, adds and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void HitStopToState6_12DC(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) >= HIT_STATE) {
        return;
    }
    if ((RD8(OBJ->hit_status[slot]) & 0x80) == 0) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    WR8(OBJ->state[slot], HIT_STATE);
    WR8(OBJ->substate[slot], 0);
}

void abi_HitStopToState6_12DC(void)
{
    HitStopToState6_12DC(cpu.x);
}

/*
 * @routine 117B:26F SpeedXTowardTarget117B
 * @run 70:B26F
 * WHAT IT DOES: Adds the step the table at $B1D0 gives for OBJ_WORK_F to the X speed until it is the target at $B1CC (Stage 0B's
 * overlay).
 * HOW: Loads, adds and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void SpeedXTowardTarget117B(uint8_t slot)
{
    uint8_t index, speed, other;
    Sum sum;

    index = (uint8_t)(RD8(OBJ->work_f[slot]) << 1);
    speed = RD8(OBJ->vx_lo[slot]);
    if (speed == table_byte(SPEED_TARGETS, index)) {
        speed = RD8(OBJ->vx_hi[slot]);
        if (speed == table_byte(SPEED_TARGETS + 1, index)) {
            return;
        }
    }
    speed = RD8(OBJ->vx_lo[slot]);
    other = table_byte(SPEED_STEPS, index);
    sum = add_bytes(speed, other, false);
    WR8(OBJ->vx_lo[slot], sum.value);
    speed = RD8(OBJ->vx_hi[slot]);
    other = table_byte(SPEED_STEPS + 1, index);
    sum = add_bytes(speed, other, sum.carry);
    WR8(OBJ->vx_hi[slot], sum.value);
}

void abi_SpeedXTowardTarget117B(void)
{
    SpeedXTowardTarget117B(cpu.x);
}

/*
 * @routine 117F:2D4 HitBoxByFrameRow117F
 * @run 71:D2D4
 * WHAT IT DOES: Gives the object the hit box of its frame's row, 8 wider (Stage 0B's overlay).
 * HOW: Loads, adds and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void HitBoxByFrameRow117F(uint8_t slot)
{
    uint8_t frame, box, value;

    frame = (uint8_t)(RD8(OBJ->frame[slot]) - BOX_FIRST_FRAME);
    box = (uint8_t)(table_byte(BOX_ROWS, frame) << 2);
    value = table_byte(BOXES, box);
    WR8(OBJ->hitbox_dx[slot], value);
    value = table_byte(BOXES + 1, box);
    WR8(OBJ->hitbox_dy[slot], value);
    value = table_byte(BOXES + 2, box);
    WR8(OBJ->hitbox_half_w[slot], (uint8_t)(value + BOX_WIDER));
    value = table_byte(BOXES + 3, box);
    WR8(OBJ->hitbox_half_h[slot], value);
}

void abi_HitBoxByFrameRow117F(void)
{
    HitBoxByFrameRow117F(cpu.x);
}

/*
 * @routine 18DB:483 LaunchByFacing18DB
 * @run 70:B483
 * WHAT IT DOES: The hit box off, the animation restarted, frame $11, OBJ_WORK_E 32 and the X speed of its facing; the substate is
 * counted on (Stage 10's overlay).
 * HOW: Loads, adds and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void LaunchByFacing18DB(uint8_t slot)
{
    uint8_t index, value;

    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    WR8(OBJ->frame[slot], LAUNCH_FRAME);
    WR8(OBJ->work_e[slot], LAUNCH_WAIT);
    index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    value = table_byte(LAUNCH_SPEEDS, index);
    WR8(OBJ->vx_lo[slot], value);
    value = table_byte(LAUNCH_SPEEDS + 1, index);
    WR8(OBJ->vx_hi[slot], value);
    INC8(OBJ->substate[slot]);
}

void abi_LaunchByFacing18DB(void)
{
    LaunchByFacing18DB(cpu.x);
}

/*
 * @routine 0ECB:558 ScreenTileAddress0ECB
 * @run 74:D558
 * WHAT IT DOES: The tile map address (zTemp07 high, zTemp05 low) of the screen point zTemp00-01 along X, zTemp02-03 along Y, with
 * the scroll added (Stage 09's overlay).
 * HOW: Loads, adds and stores in turn.
 * WAITS: no.
 * Entry: nothing. Exit: X and Y kept; no caller reads a register after it.
 */
void ScreenTileAddress0ECB(void)
{
    uint8_t value, other, column, row_low, shift;
    uint8_t carry;
    Sum sum;

    /* the column: X plus scroll, bits 3 to 8 */
    value = RD8(ZP->temp00);
    other = rd8(ScrollXLo);
    sum = add_bytes(value, other, false);
    WR8(ZP->temp04, sum.value);
    value = RD8(ZP->temp01);
    other = rd8(ScrollXHi);
    sum = add_bytes(value, other, sum.carry);
    carry = (uint8_t)(sum.value & 0x01);
    column = RD8(ZP->temp04);
    column = (uint8_t)((column >> 1) | (carry << 7));
    column = (uint8_t)((column >> 2) & 0x3F);
    WR8(ZP->temp05, column);

    /* the row: Y plus scroll, shifted up into the address */
    value = RD8(ZP->temp02);
    other = rd8(ScrollYLo);
    sum = add_bytes(value, other, false);
    WR8(ZP->temp06, sum.value);
    value = RD8(ZP->temp03);
    other = rd8(ScrollYHi);
    sum = add_bytes(value, other, sum.carry);
    WR8(ZP->temp07, (uint8_t)(sum.value & 0x01));
    row_low = RD8(ZP->temp06);
    for (shift = 0; shift < 3; shift++) {
        carry = (uint8_t)(row_low >> 7);
        row_low = (uint8_t)(row_low << 1);
        ROL8(ZP->temp07, carry);
    }
    value = (uint8_t)(row_low & 0xC0);
    other = RD8(ZP->temp05);
    WR8(ZP->temp05, (uint8_t)(value + other));
}

void abi_ScreenTileAddress0ECB(void)
{
    ScreenTileAddress0ECB();
}
