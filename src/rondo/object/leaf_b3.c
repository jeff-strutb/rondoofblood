/*
 * Small routines of stages $09 to $10 and the secret stages that call nothing: counts and state changes, screen
 * tests, speeds from tables.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "enemy_objects.h"
#include "leaf_b3.h"

enum {
    FIRST_CALMED = 0x11, CALMED_END = 0x27, CALMED_PACE = 0x87, CALMED_WAIT = 0x03,
    STATE3_COUNTS = 0xC6C6, LAUNCH_SPEEDS = 0xBEE2, DRIFT_STEPS = 0xD695, BOB_STEPS = 0xB91C, BOB_END = 0x10,
    WAIT_COUNTS = 0xD678, SLOW_STEPS = 0xB59B, CYCLE_OF_EIGHT = 0xBD61, CYCLE_OR_STATE2 = 0xB570,
    ROUTE_WAIT = 0x40, PREVIOUS_ABOVE = 0xFFEE
};

void leaf_b3_carry_exit_shim(bool answer)
{
    abi_flag(P_C, answer);
}

static uint8_t table_byte(uint16_t table, uint8_t index)
{
    return rd8((uint16_t)(table + index));
}

/* The animation restarted. */
static void restart_animation(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
}

static void to_state(uint8_t slot, uint8_t state)
{
    WR8(OBJ->state[slot], state);
    WR8(OBJ->substate[slot], 0);
}

/* A count in OBJ_WORK_K: while it runs, false; at its end it is set again, state 4 and true. */
static bool countdown_to_state4(uint8_t slot, uint8_t again)
{
    if (RD8(OBJ->work_k[slot]) == 0) {
        WR8(OBJ->work_p[slot], 0);
        WR8(OBJ->work_k[slot], again);
        to_state(slot, 4);
        return true;
    }
    DEC8(OBJ->work_k[slot]);
    return false;
}

/* The table's word at the offset added to the object's X. */
static void add_x_word(uint8_t slot, uint16_t table, uint8_t offset)
{
    uint8_t value, other;
    Sum sum;

    value = RD8(OBJ->x_lo[slot]);
    other = table_byte(table, offset);
    sum = add_bytes(value, other, false);
    WR8(OBJ->x_lo[slot], sum.value);
    value = RD8(OBJ->x_hi[slot]);
    other = table_byte((uint16_t)(table + 1), offset);
    sum = add_bytes(value, other, sum.carry);
    WR8(OBJ->x_hi[slot], sum.value);
}

/*
 * @routine 117B:178 FarOffScreenX117B
 * @run 70:B178
 * WHAT IT DOES: C set when the object is more than 32 dots off the screen along X (Stage 0B's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: C the answer; X kept.
 */
bool FarOffScreenX117B(uint8_t slot)
{
    uint8_t high = RD8(OBJ->x_hi[slot]);

    if (high == 0) {
        return false;
    }
    if (high == 0xFF) {
        return RD8(OBJ->x_lo[slot]) < 0xE0;
    }
    if (high == 0x01) {
        return RD8(OBJ->x_lo[slot]) >= 0x20;
    }
    return true;
}

void abi_FarOffScreenX117B(void)
{
    leaf_b3_carry_exit_shim(FarOffScreenX117B(cpu.x));
}

/*
 * @routine 0EBE:1EF LevelXBefore150_0EBE
 * @run 71:C9EF
 * WHAT IT DOES: C set while the object's level X is under $150 (Stage 09's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: C the answer; X kept; zTemp00 the low byte.
 */
bool LevelXBefore150_0EBE(uint8_t slot)
{
    uint8_t value, other;
    Sum sum;

    value = rd8(ScrollXLo);
    other = RD8(OBJ->x_lo[slot]);
    sum = add_bytes(value, other, false);
    WR8(ZP->temp00, sum.value);
    value = rd8(ScrollXHiScreen);
    other = RD8(OBJ->x_hi[slot]);
    sum = add_bytes(value, other, sum.carry);
    if ((sum.value & 0x80) != 0) {
        return true;
    }
    if (sum.value == 0x01) {
        return RD8(ZP->temp00) < 0x50;
    }
    return sum.value < 0x01;
}

void abi_LevelXBefore150_0EBE(void)
{
    leaf_b3_carry_exit_shim(LevelXBefore150_0EBE(cpu.x));
}

/*
 * @routine 072C:37E CalmSlots11To26_072C
 * @run 70:BB7E
 * WHAT IT DOES: Keeps only bits $87 of OBJ_PACE in slots $11 to $26, stops this object, sets OBJ_WORK_I 3 and counts its substate
 * (secret stage 03's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void CalmSlots11To26_072C(uint8_t slot)
{
    uint8_t other, pace;

    for (other = FIRST_CALMED; other < CALMED_END; other++) {
        pace = RD8(OBJ->pace[other]);
        WR8(OBJ->pace[other], (uint8_t)(pace & CALMED_PACE));
    }
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->work_i[slot], CALMED_WAIT);
    INC8(OBJ->substate[slot]);
}

void abi_CalmSlots11To26_072C(void)
{
    CalmSlots11To26_072C(cpu.x);
}

/*
 * @routine 161D:6A6 CountThenState4_161D
 * @run 71:C6A6
 * WHAT IT DOES: Counts OBJ_WORK_H down (C clear); at zero goes to state 4 and loads the next count by OBJ_WORK_G (C set)
 * (Stage 0E's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: C the answer; X kept.
 */
bool CountThenState4_161D(uint8_t slot)
{
    uint8_t row, count;

    if (RD8(OBJ->work_h[slot]) != 0) {
        DEC8(OBJ->work_h[slot]);
        return false;
    }
    to_state(slot, 4);
    row = (uint8_t)(RD8(OBJ->work_g[slot]) & 0x03);
    count = table_byte(STATE3_COUNTS, row);
    WR8(OBJ->work_h[slot], count);
    return true;
}

void abi_CountThenState4_161D(void)
{
    leaf_b3_carry_exit_shim(CountThenState4_161D(cpu.x));
}

/*
 * @routine 12DC:6C2 LaunchUpByFacing12DC
 * @run 70:BEC2
 * WHAT IT DOES: The X speed of its facing (both bytes the same table byte), an upward speed of -7.25, the substate counted on
 * (Stage 0C's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void LaunchUpByFacing12DC(uint8_t slot)
{
    uint8_t index, speed;

    index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    speed = table_byte(LAUNCH_SPEEDS, index);
    WR8(OBJ->vx_hi[slot], speed);
    speed = table_byte(LAUNCH_SPEEDS, index);
    WR8(OBJ->vx_lo[slot], speed);
    WR8(OBJ->vy_hi[slot], 0xF8);
    WR8(OBJ->vy_lo[slot], 0xC0);
    INC8(OBJ->substate[slot]);
}

void abi_LaunchUpByFacing12DC(void)
{
    LaunchUpByFacing12DC(cpu.x);
}

/*
 * @routine 0EBF:676 DriftWithScroll0EBF
 * @run 71:D676
 * WHAT IT DOES: While the screen scrolls along X, moves the object by the table's word for the direction (Stage 09's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void DriftWithScroll0EBF(uint8_t slot)
{
    uint8_t speed = rd8(ScrollSpeedX);

    if (speed == 0) {
        return;
    }
    add_x_word(slot, DRIFT_STEPS, (uint8_t)((speed >> 7) << 1));
}

void abi_DriftWithScroll0EBF(void)
{
    DriftWithScroll0EBF(cpu.x);
}

/*
 * @routine 0EBB:12F StartByRoute0EBB
 * @run 70:B12F
 * WHAT IT DOES: While zField8C's bit 7 is clear: the state counted on and OBJ_WORK_D $40; start arguments 2 to 5 count it once more
 * (Stage 09's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void StartByRoute0EBB(uint8_t slot)
{
    uint8_t route;

    if ((RD8(ZP->field8c) & 0x80) != 0) {
        return;
    }
    INC8(OBJ->state[slot]);
    WR8(OBJ->work_d[slot], ROUTE_WAIT);
    route = (uint8_t)(RD8(OBJ->start_arg[slot]) & 0x0F);
    if (route >= 0x02 && route < 0x06) {
        INC8(OBJ->state[slot]);
    }
}

void abi_StartByRoute0EBB(void)
{
    StartByRoute0EBB(cpu.x);
}

/*
 * @routine 088B:458 ClampAngle088B
 * @run 70:B458
 * WHAT IT DOES: Narrows an angle in A: under $40 to 0, $40 to $7F to $80, $A0 to $BF to $A0, $C0 to $DF to $E0 (secret stage 04's
 * overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: A the angle. Exit: A the angle clamped; X and Y kept.
 */
uint8_t ClampAngle088B(uint8_t angle)
{
    if (angle >= 0xC0) {
        return angle < 0xE0 ? 0xE0 : angle;
    }
    if (angle < 0x40) {
        return 0;
    }
    if (angle < 0x80) {
        return 0x80;
    }
    return angle >= 0xA0 ? 0xA0 : angle;
}

void clamp_angle_exit_shim(uint8_t angle)
{
    cpu.a = angle;
    abi_nz(angle);
}

void abi_ClampAngle088B(void)
{
    clamp_angle_exit_shim(ClampAngle088B(cpu.a));
}

/*
 * @routine 0EBC:673 NotePlaceAbovePrevious0EBC
 * @run 70:BE73
 * WHAT IT DOES: Keeps the place 18 dots above the slot before in OBJ_WORK_D to G (Stage 09's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: C from the Y add (PlaceByOffsets0EBC adds it); X kept.
 */
bool NotePlaceAbovePrevious0EBC(uint8_t slot)
{
    uint8_t place;
    Sum low, high;

    low = add_bytes((uint8_t)PREVIOUS_ABOVE, RD8_IDX((uint16_t)(COL(OBJ->y_lo) - 1), slot), false);
    WR8(OBJ->work_d[slot], low.value);
    high = add_bytes((uint8_t)(PREVIOUS_ABOVE >> 8), RD8_IDX((uint16_t)(COL(OBJ->y_hi) - 1), slot), low.carry);
    WR8(OBJ->work_e[slot], high.value);
    place = RD8_IDX((uint16_t)(COL(OBJ->x_lo) - 1), slot);
    WR8(OBJ->work_f[slot], place);
    place = RD8_IDX((uint16_t)(COL(OBJ->x_hi) - 1), slot);
    WR8(OBJ->work_g[slot], place);
    return high.carry;
}

void abi_NotePlaceAbovePrevious0EBC(void)
{
    leaf_b3_carry_exit_shim(NotePlaceAbovePrevious0EBC(cpu.x));
}

/*
 * @routine 0EBC:0FE BobByTable0EBC
 * @run 70:B8FE
 * WHAT IT DOES: While OBJ_WORK_E's bit 7 is set, moves the object down by the table's step and counts it on, 16 steps (Stage 09's
 * overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void BobByTable0EBC(uint8_t slot)
{
    uint8_t count, step, y;

    count = RD8(OBJ->work_e[slot]);
    if ((count & 0x80) == 0) {
        return;
    }
    count &= 0x7F;
    if (count == BOB_END) {
        WR8(OBJ->work_e[slot], 0);
        return;
    }
    step = table_byte(BOB_STEPS, count);
    y = RD8(OBJ->y_lo[slot]);
    WR8(OBJ->y_lo[slot], (uint8_t)(step + y));
    INC8(OBJ->work_e[slot]);
}

void abi_BobByTable0EBC(void)
{
    BobByTable0EBC(cpu.x);
}

/*
 * @routine 18DB:394 HitBoxByAnimationStep18DB
 * @run 70:B394
 * WHAT IT DOES: The hit box on only in animation steps 6 to 11; else off with attribute $10 (Stage 10's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void HitBoxByAnimationStep18DB(uint8_t slot)
{
    uint8_t step = RD8(OBJ->anim_step[slot]);

    if (step >= 0x06 && step < 0x0C) {
        WR8(OBJ->hitbox_on[slot], 0x02);
        WR8(OBJ->sprite_attr[slot], 0);
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->sprite_attr[slot], 0x10);
}

void abi_HitBoxByAnimationStep18DB(void)
{
    HitBoxByAnimationStep18DB(cpu.x);
}

/*
 * @routine 101B:107 WaitThenState3_101B
 * @run 70:B107
 * WHAT IT DOES: Counts OBJ_WORK_H down; at zero restarts the animation, sets the count 104 and goes to state 3 (Stage 0A's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void WaitThenState3_101B(uint8_t slot)
{
    if (RD8(OBJ->work_h[slot]) != 0) {
        DEC8(OBJ->work_h[slot]);
        return;
    }
    restart_animation(slot);
    WR8(OBJ->work_h[slot], 0x68);
    to_state(slot, 3);
}

void abi_WaitThenState3_101B(void)
{
    WaitThenState3_101B(cpu.x);
}

/*
 * @routine 12DC:4DB CountToState4_12DC
 * @run 70:BCDB
 * WHAT IT DOES: Counts OBJ_WORK_K down (C clear); at zero sets it to 128, clears OBJ_WORK_P and goes to state 4 (C set).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: C the answer; X kept.
 */
bool CountToState4_12DC(uint8_t slot)
{
    return countdown_to_state4(slot, 0x80);
}

void abi_CountToState4_12DC(void)
{
    leaf_b3_carry_exit_shim(CountToState4_12DC(cpu.x));
}

/*
 * @routine 101E:1EB CountToState4_101E
 * @run 71:C9EB
 * WHAT IT DOES: Counts OBJ_WORK_K down (C clear); at zero sets it to 192, clears OBJ_WORK_P and goes to state 4 (C set).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: C the answer; X kept.
 */
bool CountToState4_101E(uint8_t slot)
{
    return countdown_to_state4(slot, 0xC0);
}

void abi_CountToState4_101E(void)
{
    leaf_b3_carry_exit_shim(CountToState4_101E(cpu.x));
}

/*
 * @routine 1020:23E MoveWithScrollY1020
 * @run 71:DA3E
 * WHAT IT DOES: Adds this frame's scroll speed along Y to the object's Y (Stage 0A's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void MoveWithScrollY1020(uint8_t slot)
{
    uint8_t value, other;
    Sum sum;

    WR8(ZP->temp00, 0);
    if ((rd8(ScrollSpeedY) & 0x80) != 0) {
        DEC8(ZP->temp00);
    }
    value = RD8(OBJ->y_lo[slot]);
    other = rd8(ScrollSpeedY);
    sum = add_bytes(value, other, false);
    WR8(OBJ->y_lo[slot], sum.value);
    value = RD8(OBJ->y_hi[slot]);
    other = RD8(ZP->temp00);
    sum = add_bytes(value, other, sum.carry);
    WR8(OBJ->y_hi[slot], sum.value);
}

void abi_MoveWithScrollY1020(void)
{
    MoveWithScrollY1020(cpu.x);
}

/*
 * @routine 117F:65D NextWaitToState3_117F
 * @run 71:D65D
 * WHAT IT DOES: State 3 with the animation restarted and the next of four counts in OBJ_WORK_E (Stage 0B's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void NextWaitToState3_117F(uint8_t slot)
{
    uint8_t row, count;

    restart_animation(slot);
    WR8(OBJ->state[slot], 0x03);
    INC8(OBJ->work_g[slot]);
    row = (uint8_t)(RD8(OBJ->work_g[slot]) & 0x03);
    count = table_byte(WAIT_COUNTS, row);
    WR8(OBJ->work_e[slot], count);
}

void abi_NextWaitToState3_117F(void)
{
    NextWaitToState3_117F(cpu.x);
}

/*
 * @routine 101B:580 SlowByFacing101B
 * @run 70:B580
 * WHAT IT DOES: Takes the facing's step off the X speed (Stage 0A's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void SlowByFacing101B(uint8_t slot)
{
    uint8_t offset, value, other;
    Sum difference;

    offset = (uint8_t)((RD8(OBJ->facing_left[slot]) & 0x01) << 1);
    value = RD8(OBJ->vx_lo[slot]);
    other = table_byte(SLOW_STEPS, offset);
    difference = sub_bytes(value, other, true);
    WR8(OBJ->vx_lo[slot], difference.value);
    value = RD8(OBJ->vx_hi[slot]);
    other = table_byte(SLOW_STEPS + 1, offset);
    difference = sub_bytes(value, other, difference.carry);
    WR8(OBJ->vx_hi[slot], difference.value);
}

void abi_SlowByFacing101B(void)
{
    SlowByFacing101B(cpu.x);
}

/*
 * @routine 18DB:30D StartWhenSlot18Step7_18DB
 * @run 70:B30D
 * WHAT IT DOES: When slot $18 reaches animation step 7: frame 1, attribute $10, OBJ_WORK_E 16, substate on (Stage 10's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void StartWhenSlot18Step7_18DB(uint8_t slot)
{
    if (RD8(OBJ->anim_step[0x18]) != 0x07) {
        return;
    }
    WR8(OBJ->frame[slot], 0x01);
    WR8(OBJ->sprite_attr[slot], 0x10);
    WR8(OBJ->work_e[slot], 0x10);
    INC8(OBJ->substate[slot]);
}

void abi_StartWhenSlot18Step7_18DB(void)
{
    StartWhenSlot18Step7_18DB(cpu.x);
}

/*
 * @routine 18DB:203 StartAtLevelX100_18DB
 * @run 70:B203
 * WHAT IT DOES: When the scroll is exactly at level X $100, stops it there (ScrollXMaxHi 1), sets OBJ_WORK_E 96, substate on
 * (Stage 10's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void StartAtLevelX100_18DB(uint8_t slot)
{
    if (rd8(ScrollXHiScreen) != 0x01) {
        return;
    }
    if (rd8(ScrollXLo) != 0) {
        return;
    }
    wr8(ScrollXMaxHi, 0x01);
    WR8(OBJ->work_e[slot], 0x60);
    INC8(OBJ->substate[slot]);
}

void abi_StartAtLevelX100_18DB(void)
{
    StartAtLevelX100_18DB(cpu.x);
}

/*
 * @routine 13FB:2F5 HitToState5_13FB
 * @run 70:B2F5
 * WHAT IT DOES: Under state 5, once hit: OBJ_WORK_L cleared, state 5 (secret stage 0C's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void HitToState5_13FB(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) >= 0x05) {
        return;
    }
    if ((RD8(OBJ->hit_status[slot]) & 0x80) == 0) {
        return;
    }
    WR8(OBJ->work_l[slot], 0);
    to_state(slot, 5);
}

void abi_HitToState5_13FB(void)
{
    HitToState5_13FB(cpu.x);
}

/*
 * @routine 12DB:687 RasterWhenLow12DB
 * @run 70:B687
 * WHAT IT DOES: Raster effect $0B from line $C0 while the object is low on the first screen, else none (Stage 0C's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void RasterWhenLow12DB(uint8_t slot)
{
    if (RD8(OBJ->y_hi[slot]) == 0 && RD8(OBJ->y_lo[slot]) >= 0x7E) {
        WR8(ZP->raster_effect, 0x0B);
        WR8(ZP->raster_arg, 0xC0);
        return;
    }
    WR8(ZP->raster_effect, 0);
    WR8(ZP->raster_arg, 0);
}

void abi_RasterWhenLow12DB(void)
{
    RasterWhenLow12DB(cpu.x);
}

/*
 * @routine 0CAC:0B4 InWindow0CAC
 * @run 70:B8B4
 * WHAT IT DOES: C set when the object's place is within X $7F-$81 and Y $1F-$21 (secret stage 07's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: C the answer; X kept.
 */
bool InWindow0CAC(uint8_t slot)
{
    uint8_t place = RD8(OBJ->x_lo[slot]);

    if (place < 0x7F || place >= 0x82) {
        return false;
    }
    place = RD8(OBJ->y_lo[slot]);
    return place >= 0x1F && place < 0x22;
}

void abi_InWindow0CAC(void)
{
    leaf_b3_carry_exit_shim(InWindow0CAC(cpu.x));
}

/*
 * @routine 12DC:62F ThrowUp12DC
 * @run 70:BE2F
 * WHAT IT DOES: No X speed, an upward speed of -7, OBJ_WORK_L 48, substate on (Stage 0C's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void ThrowUp12DC(uint8_t slot)
{
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0xF9);
    WR8(OBJ->vy_lo[slot], 0x00);
    WR8(OBJ->work_l[slot], 0x30);
    INC8(OBJ->substate[slot]);
}

void abi_ThrowUp12DC(void)
{
    ThrowUp12DC(cpu.x);
}

/*
 * @routine 12DC:548 NextSubstateOfEight12DC
 * @run 70:BD48
 * WHAT IT DOES: The next substate of a cycle of eight (OBJ_WORK_N), the animation restarted (Stage 0C's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void NextSubstateOfEight12DC(uint8_t slot)
{
    uint8_t place, substate;

    restart_animation(slot);
    WR8(OBJ->work_p[slot], 0);
    place = (uint8_t)(RD8(OBJ->work_n[slot]) & 0x07);
    substate = table_byte(CYCLE_OF_EIGHT, place);
    WR8(OBJ->substate[slot], substate);
    INC8(OBJ->work_n[slot]);
}

void abi_NextSubstateOfEight12DC(void)
{
    NextSubstateOfEight12DC(cpu.x);
}

/*
 * @routine 117F:486 CountOnScreenToState4_117F
 * @run 71:D486
 * WHAT IT DOES: On the first screen, counts OBJ_WORK_E down (C clear); at zero state 4 (C set) (Stage 0B's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: C the answer; X kept.
 */
bool CountOnScreenToState4_117F(uint8_t slot)
{
    if (RD8(OBJ->x_hi[slot]) != 0) {
        return false;
    }
    if (RD8(OBJ->work_e[slot]) != 0) {
        DEC8(OBJ->work_e[slot]);
        return false;
    }
    to_state(slot, 4);
    return true;
}

void abi_CountOnScreenToState4_117F(void)
{
    leaf_b3_carry_exit_shim(CountOnScreenToState4_117F(cpu.x));
}

/*
 * @routine 0EBB:3E4 FallUpToSpeed7_0EBB
 * @run 70:B3E4
 * WHAT IT DOES: Gravity of $48 a frame until the Y speed reaches 7 (Stage 09's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void FallUpToSpeed7_0EBB(uint8_t slot)
{
    uint8_t speed;
    Sum sum;

    speed = RD8(OBJ->vy_hi[slot]);
    if ((speed & 0x80) == 0 && speed >= 0x07) {
        return;
    }
    sum = add_bytes(RD8(OBJ->vy_lo[slot]), 0x48, false);
    WR8(OBJ->vy_lo[slot], sum.value);
    if (sum.carry) {
        INC8(OBJ->vy_hi[slot]);
    }
}

void abi_FallUpToSpeed7_0EBB(void)
{
    FallUpToSpeed7_0EBB(cpu.x);
}

/*
 * @routine 12DC:648 SpinCount12DC
 * @run 70:BE48
 * WHAT IT DOES: Adds 6 to OBJ_WORK_D and counts OBJ_WORK_L; at zero sets it to 28 and counts the substate (Stage 0C's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void SpinCount12DC(uint8_t slot)
{
    uint8_t angle = RD8(OBJ->work_d[slot]);

    WR8(OBJ->work_d[slot], (uint8_t)(angle + 0x06));
    if (DEC8(OBJ->work_l[slot]) != 0) {
        return;
    }
    WR8(OBJ->work_l[slot], 0x1C);
    INC8(OBJ->substate[slot]);
}

void abi_SpinCount12DC(void)
{
    SpinCount12DC(cpu.x);
}

/*
 * @routine 12DB:559 NextSubstateOrState2_12DB
 * @run 70:B559
 * WHAT IT DOES: The next substate of a cycle of eight (OBJ_WORK_I); a 0 in the cycle means state 2 (Stage 0C's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void NextSubstateOrState2_12DB(uint8_t slot)
{
    uint8_t place, substate;

    place = (uint8_t)(RD8(OBJ->work_i[slot]) & 0x07);
    substate = table_byte(CYCLE_OR_STATE2, place);
    WR8(OBJ->substate[slot], substate);
    if (substate == 0) {
        WR8(OBJ->state[slot], 0x02);
    }
    INC8(OBJ->work_i[slot]);
}

void abi_NextSubstateOrState2_12DB(void)
{
    NextSubstateOrState2_12DB(cpu.x);
}

/*
 * @routine 10CC:539 RestartWhenAboveSlot12_10CC
 * @run 70:BD39
 * WHAT IT DOES: Once slot $12 is on the first screen below this object, restarts the animation and counts the substate (secret
 * stage 0A's overlay).
 * HOW: Loads, compares and stores in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads a register after it.
 */
void RestartWhenAboveSlot12_10CC(uint8_t slot)
{
    uint8_t place, other;

    if (RD8(OBJ->y_hi[0x12]) != 0) {
        return;
    }
    place = RD8(OBJ->y_lo[slot]);
    other = RD8(OBJ->y_lo[0x12]);
    if (place >= other) {
        return;
    }
    restart_animation(slot);
    INC8(OBJ->substate[slot]);
}

void abi_RestartWhenAboveSlot12_10CC(void)
{
    RestartWhenAboveSlot12_10CC(cpu.x);
}
