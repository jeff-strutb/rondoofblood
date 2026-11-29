/*
 * More calling routines of stages $09 to $10 and the secret stages.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "enemy_objects.h"
#include "stage_enemies_l7.h"
#include "stage_enemies_l8.h"
#include "richter.h"
#include "calls_b.h"
#include "calls_b3.h"
#include "calls_b39.h"
#include "calls_lift_c.h"
#include "calls_b3.h"
#include "calls_b7.h"
#include "calls_b14.h"
#include "calls_b21.h"
#include "calls_b23.h"
#include "calls_b38.h"
#include "common_objects.h"

enum {
    THROW_05CB_COUNTS = 0xB7D7, THROW_05CB_SPEEDS = 0xB7DF, THROW_09EB_COUNTS = 0xB4E7, THROW_09EB_SPEEDS = 0xB4EF,
    TWO_STEPS = 0xBAB5, TWO_SPEEDS = 0xBAC5, TWO_FIRST_SLOT = 0x25, TWO_LIST = 0xBB0D,
    LEAP_SPEEDS_0EBE = 0xCDDF, LEAP_LIST_0EBE = 0xCBD1, LEAP_SPEEDS_161C = 0xBA54, LEAP_LIST_161C = 0xB867,
    AWAY_SPEEDS = 0xD422, AWAY_DELAYS = 0xD426,
    BEAT_SPEEDS = 0xB249,
    FACING_SPEEDS = 0xBE55,
    LAUNCH_SPEEDS = 0xC1CA, FRONT_HEIGHT = 0x0C,
    WORK_SPEEDS = 0xB0D0, PIECE_SPEEDS = 0xB773,
    HOP_STEPS = 0xBE2C, HOP_SPEEDS = 0xBE2E, HOP_LIST = 0xBE5D,
    SLOT_HEADINGS = 0xC4A0, SLOT_TURNS = 0xC4A3, SLOT_FIRST = 0x12, HOME_LIST = 0xC4FE,
    SOUND_DELAYS = 0xBE6C, DELAY_SOUND = 0x4B, FLICKER_LIST = 0xBE8B, RECORD_Y = 11,
    ANGLE_STEPS = 0xBED4, ANGLE_HEADINGS = 0xBED6, CHANNEL_LIST = 0xBEFF, CHANNEL_FIRST_FRAME = 0x6B,
    CHANNEL_BASE = 0x88, CHANNEL = 0x05,
    ABOVE_STEPS = 0xCEEA, BURST_LIST = 0xCF0D, BURST_FLOOR = 0xC0,
    UP_SPEEDS = 0xBFD5, UP_LIST = 0xC00A,
    WALK_NEAR = 0x70
};

/* A speed pair of four bytes: vx high and low, then vy high and low. */
static void put_speeds(uint8_t slot, uint16_t table, uint8_t index)
{
    uint8_t value;

    value = table_byte((uint16_t)(table + 1), index);
    WR8(OBJ->vx_hi[slot], value);
    value = table_byte(table, index);
    WR8(OBJ->vx_lo[slot], value);
    value = table_byte((uint16_t)(table + 3), index);
    WR8(OBJ->vy_hi[slot], value);
    value = table_byte((uint16_t)(table + 2), index);
    WR8(OBJ->vy_lo[slot], value);
}

/* The Y speed grows by step. */
static void fall_by(uint8_t slot, uint8_t step)
{
    Sum low, high;

    low = add_bytes(RD8(OBJ->vy_lo[slot]), step, false);
    WR8(OBJ->vy_lo[slot], low.value);
    high = add_bytes(RD8(OBJ->vy_hi[slot]), 0x00, low.carry);
    WR8(OBJ->vy_hi[slot], high.value);
}

static void negate_if_facing_left(uint8_t slot, uint16_t ret)
{
    if (RD8(OBJ->facing_left[slot]) != 0) {
        jsr_push(ret);                                       /* a JSR before the RTS */
        (void)NegateVelocityX(slot);
        jsr_pop();
    }
}

/* Leaps up, then at a speed by how far the player is, toward the player. */
static void leap_by_distance(uint8_t slot, uint16_t speeds, uint8_t rise_hi, uint16_t ret_up, uint16_t ret_distance,
                             uint16_t ret_side, uint16_t ret_negate)
{
    uint8_t index, value;

    WR8(OBJ->vy_hi[slot], 0xF0);
    move_y(slot, ret_up);
    index = (uint8_t)((distance_x(slot, ret_distance).distance >> 5) << 1);
    value = table_byte((uint16_t)(speeds + 1), index);
    WR8(OBJ->vx_hi[slot], value);
    value = table_byte(speeds, index);
    WR8(OBJ->vx_lo[slot], value);
    WR8(OBJ->vy_hi[slot], rise_hi);
    WR8(OBJ->vy_lo[slot], 0x80);
    if ((side_of_player(slot, ret_side) & 0x01) != 0) {
        jsr_push(ret_negate);                                /* a JSR before the RTS */
        (void)NegateVelocityX(slot);
        jsr_pop();
    }
}

/* A list, then a fall that goes on by the velocity. */
static void list_fall_move(uint8_t slot, uint16_t list, uint8_t step, uint16_t ret)
{
    uint8_t y = 0;

    (void)step_list_high_first(slot, list, &y, ret);
    fall_by(slot, step);
    (void)ApplyVelocity(slot);                               /* a tail jump */
}

static void fall_unlimited_then_clear(uint8_t slot, uint16_t ret)
{
    uint8_t high = RD8(OBJ->y_hi[slot]);

    if (high != 0 && (high & 0x80) == 0) {
        ClearObject(slot);
        return;
    }
    jsr_push(ret);
    (void)ApplyGravityUnlimited(slot);
    jsr_pop();
    (void)ApplyVelocity(slot);                               /* a tail jump */
}

static void rest_then_state4(uint8_t slot, uint8_t wait)
{
    if (RD8(OBJ->work_f[slot]) == 0) {
        WR8(OBJ->work_f[slot], wait);
        WR8(OBJ->state[slot], 0x04);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    DEC8(OBJ->work_f[slot]);
}

/* The facing kept for the walk; every fourth count the player faced, and far enough: state 2 (true). */
static bool check_near(uint8_t slot, uint16_t ret_side, uint16_t ret_distance)
{
    uint8_t facing;

    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->work_e[slot], (uint8_t)(facing ^ 0x01));
    if ((RD8(OBJ->work_d[slot]) & 0x03) != 0) {
        return false;
    }
    facing = (uint8_t)(side_of_player(slot, ret_side) & 0x01);
    WR8(OBJ->facing_left[slot], facing);
    if (distance_x(slot, ret_distance).distance < WALK_NEAR) {
        return false;
    }
    WR8(OBJ->state[slot], 0x02);
    return true;
}

/* LandOnRowThenDebris117C (calls_b3.c): its carry, and Y as it leaves it. */
static bool land_on_row_shim(uint8_t slot, uint8_t *y)
{
    bool carry;

    cpu.y = *y;
    jsr_push(0xC1D1);
    carry = LandOnRowThenDebris117C(slot, *y);
    jsr_pop();
    *y = cpu.y;
    return carry;
}

/* WalkByStateList12DD (calls_b23.c) takes X from the registers. */
static void walk_by_state_list_shim(uint8_t slot)
{
    cpu.x = slot;
    jsr_push(0xC50E);
    WalkByStateList12DD(slot);
    jsr_pop();
}

/*
 * @routine 18DC:64B LoadSoundByArg18DC
 * @run 70:BE4B
 * @stop BE6C
 * WHAT IT DOES: Loads with sound $4B and a delay by argument, then HoldThenFlicker18DC.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadSoundByArg18DC(uint8_t slot)
{
    uint8_t delay;

    if (RD8(OBJ->state[slot]) != 0) {
        HoldThenFlicker18DC(slot);
        return;
    }
    load_record(slot, 0xBE53);
    sound(DELAY_SOUND, slot, RECORD_Y, 0xBE58);              /* Y as the record load leaves it */
    WR8(OBJ->frame[slot], 0x41);
    WR8(OBJ->sprite_attr[slot], 0x10);
    delay = table_byte(SOUND_DELAYS, RD8(OBJ->start_arg[slot]));
    WR8(OBJ->work_d[slot], delay);
}

void abi_LoadSoundByArg18DC(void)
{
    LoadSoundByArg18DC(cpu.x);
}

/*
 * @routine 18DC:66E HoldThenFlicker18DC
 * @run 70:BE6E
 * @stop BE8B
 * WHAT IT DOES: Waits OBJ_WORK_D, then plays the list at $BE8B and is cleared.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void HoldThenFlicker18DC(uint8_t slot)
{
    uint8_t y = 0;

    if (RD8(OBJ->work_d[slot]) != 0) {
        DEC8(OBJ->work_d[slot]);
        return;
    }
    WR8(OBJ->sprite_attr[slot], 0);
    if (step_list(slot, FLICKER_LIST, &y, 0xBE85) != FRAME_LIST_ENDED) {
        return;
    }
    ClearObject(slot);
}

void abi_HoldThenFlicker18DC(void)
{
    HoldThenFlicker18DC(cpu.x);
}

/*
 * @routine 10CC:631 LoadAimByFacing10CC
 * @run 70:BE31
 * @stop BE55
 * WHAT IT DOES: Loads and takes a speed by facing.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadAimByFacing10CC(uint8_t slot)
{
    uint8_t index, value;

    if (RD8(OBJ->state[slot]) != 0) {
        FallWhenSlot16Ready10CC(slot);
        return;
    }
    load_record(slot, 0xBE39);
    WR8(OBJ->frame[slot], 0x01);
    index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    value = table_byte(FACING_SPEEDS, index);
    WR8(OBJ->vx_lo[slot], value);
    value = table_byte(FACING_SPEEDS + 1, index);
    WR8(OBJ->vx_hi[slot], value);
    WR8(OBJ->vy_hi[slot], 0xFA);
}

void abi_LoadAimByFacing10CC(void)
{
    LoadAimByFacing10CC(cpu.x);
}

/*
 * @routine 10CC:659 FallWhenSlot16Ready10CC
 * @run 70:BE59
 * @stop BE6C
 * WHAT IT DOES: Once slot $10's substate is 3 or more: frame $12, falls and moves.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FallWhenSlot16Ready10CC(uint8_t slot)
{
    if (RD8(OBJ->substate[0x10]) < 0x03) {
        return;
    }
    WR8(OBJ->frame[slot], 0x12);
    gravity(slot, 0xBE68);
    move(slot, 0xBE6B);
}

void abi_FallWhenSlot16Ready10CC(void)
{
    FallWhenSlot16Ready10CC(cpu.x);
}

/*
 * @routine 161D:47B LoadBySlot161D
 * @run 71:C47B
 * @stop C4A0
 * WHAT IT DOES: Loads and takes a heading by slot and facing, then HomeUntilCount161D.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadBySlot161D(uint8_t slot)
{
    uint8_t heading, facing;

    if (RD8(OBJ->state[slot]) != 0) {
        HomeUntilCount161D(slot);
        return;
    }
    load_record(slot, 0xC483);
    heading = table_byte(SLOT_HEADINGS, (uint8_t)(slot - SLOT_FIRST));
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->work_d[slot], (uint8_t)(heading + table_byte(SLOT_TURNS, facing)));
    WR8(OBJ->work_e[slot], 0x02);
    WR8(OBJ->work_g[slot], 0xF0);
}

void abi_LoadBySlot161D(void)
{
    LoadBySlot161D(cpu.x);
}

/*
 * @routine 161D:4A5 HomeUntilCount161D
 * @run 71:C4A5
 * @stop C4FE
 * WHAT IT DOES: Flies on its heading, speeding up, turning to the player every other frame; becomes kind $9C after OBJ_WORK_G.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void HomeUntilCount161D(uint8_t slot)
{
    uint8_t y = 0, value, angle;
    Sum low, high;

    if (DEC8(OBJ->work_g[slot]) == 0) {
        WR8(OBJ->kind[slot], 0x9C);
        WR8(OBJ->state[slot], 0);
        return;
    }
    (void)step_list(slot, HOME_LIST, &y, 0xC4B5);
    value = RD8(OBJ->work_f[slot]);
    WR8(ZP->temp00, value);
    value = RD8(OBJ->work_e[slot]);
    WR8(ZP->temp01, value);
    velocity_from(RD8(OBJ->work_d[slot]), slot, 0xC4C5);
    move(slot, 0xC4C8);
    low = add_bytes(RD8(OBJ->work_f[slot]), 0x10, false);
    WR8(OBJ->work_f[slot], low.value);
    high = add_bytes(RD8(OBJ->work_e[slot]), 0x00, low.carry);
    WR8(OBJ->work_e[slot], high.value);
    if ((RD8(OBJ->work_g[slot]) & 0x01) != 0) {
        return;
    }
    angle = angle_to_player(slot, 0xC4E3);
    WR8(ZP->temp02, angle);
    WR8(ZP->temp00, 0x01);
    value = RD8(OBJ->work_d[slot]);
    WR8(ZP->temp01, value);
    angle = turn_toward(0xC4F1);
    WR8(OBJ->work_d[slot], angle);
}

void abi_HomeUntilCount161D(void)
{
    HomeUntilCount161D(cpu.x);
}

/*
 * @routine 12DD:50B WalkThenCheckNear12DD
 * @run 71:C50B
 * @stop C534
 * WHAT IT DOES: Walks; every fourth count faces the player and from 112 dots goes to state 2, else goes on into RestThenState4_12DD.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void WalkThenCheckNear12DD(uint8_t slot)
{
    walk_by_state_list_shim(slot);
    if (check_near(slot, 0xC520, 0xC528)) {
        return;
    }
    RestThenState4_12DD(slot);
}

void abi_WalkThenCheckNear12DD(void)
{
    WalkThenCheckNear12DD(cpu.x);
}

/*
 * @routine 12DD:4F4 RestThenState4_12DD
 * @run 71:C4F4
 * @stop C50B
 * WHAT IT DOES: With OBJ_WORK_F run out: reloads it with 112 and goes to state 4.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void RestThenState4_12DD(uint8_t slot)
{
    rest_then_state4(slot, 0x70);
}

void abi_RestThenState4_12DD(void)
{
    RestThenState4_12DD(cpu.x);
}

/*
 * @routine 12DE:3A9 WalkThenCheckNear12DE
 * @run 71:CBA9
 * @stop CBD2
 * WHAT IT DOES: Walks; every fourth count faces the player and from 112 dots goes to state 2, else goes on into RestThenState4_12DE.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void WalkThenCheckNear12DE(uint8_t slot)
{
    jsr_push(0xCBAC);
    WalkByTable12DE(slot, 0);                                /* Y is only the step's index */
    jsr_pop();
    if (check_near(slot, 0xCBBE, 0xCBC6)) {
        return;
    }
    RestThenState4_12DE(slot);
}

void abi_WalkThenCheckNear12DE(void)
{
    WalkThenCheckNear12DE(cpu.x);
}

/*
 * @routine 12DE:392 RestThenState4_12DE
 * @run 71:CB92
 * @stop CBA9
 * WHAT IT DOES: With OBJ_WORK_F run out: reloads it with 160 and goes to state 4.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void RestThenState4_12DE(uint8_t slot)
{
    rest_then_state4(slot, 0xA0);
}

void abi_RestThenState4_12DE(void)
{
    RestThenState4_12DE(cpu.x);
}

/*
 * @routine 09EC:27C LoadTwoSpeeds09EC
 * @run 70:BA7C
 * @stop BAB5
 * WHAT IT DOES: Loads, takes a first step by slot and then its speed.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadTwoSpeeds09EC(uint8_t slot)
{
    uint8_t index, value;

    if (RD8(OBJ->state[slot]) != 0) {
        ListFallThenClear09EC(slot);
        return;
    }
    load_record(slot, 0xBA84);
    index = (uint8_t)((uint8_t)(slot - TWO_FIRST_SLOT) << 1);
    value = table_byte(TWO_STEPS, index);
    WR8(OBJ->vx_hi[slot], value);
    value = table_byte(TWO_STEPS + 1, index);
    WR8(OBJ->vy_hi[slot], value);
    move(slot, 0xBA99);
    put_speeds(slot, TWO_SPEEDS, (uint8_t)(index << 1));
}

void abi_LoadTwoSpeeds09EC(void)
{
    LoadTwoSpeeds09EC(cpu.x);
}

/*
 * @routine 09EC:2E5 ListFallThenClear09EC
 * @run 70:BAE5
 * @stop BB0D
 * WHAT IT DOES: Plays the list at $BB0D, falls and is cleared below the screen.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ListFallThenClear09EC(uint8_t slot)
{
    uint8_t y = 0;

    (void)step_list_high_first(slot, TWO_LIST, &y, 0xBAF0);
    fall_by(slot, 0x18);
    move(slot, 0xBB04);
    if (RD8(OBJ->y_hi[slot]) == 0) {
        return;
    }
    ClearObject(slot);
}

void abi_ListFallThenClear09EC(void)
{
    ListFallThenClear09EC(cpu.x);
}

/*
 * @routine 161C:5F2 LoadHopScatter161C
 * @run 70:BDF2
 * @stop BE2C
 * WHAT IT DOES: Loads, steps up and out by facing, then a random X speed and a hop.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadHopScatter161C(uint8_t slot)
{
    uint8_t index, value;

    if (RD8(OBJ->state[slot]) != 0) {
        ListFallMove161C(slot);
        return;
    }
    load_record(slot, 0xBDFA);
    value = table_byte(HOP_STEPS, RD8(OBJ->facing_left[slot]));
    WR8(OBJ->vx_hi[slot], value);
    WR8(OBJ->vy_hi[slot], 0xF0);
    move(slot, 0xBE0B);
    index = (uint8_t)((random_byte(0xBE0E) & 0x07) << 1);
    value = table_byte(HOP_SPEEDS + 1, index);
    WR8(OBJ->vx_hi[slot], value);
    value = table_byte(HOP_SPEEDS, index);
    WR8(OBJ->vx_lo[slot], value);
    WR8(OBJ->vy_hi[slot], 0xFB);
    negate_if_facing_left(slot, 0xBE2B);
}

void abi_LoadHopScatter161C(void)
{
    LoadHopScatter161C(cpu.x);
}

/*
 * @routine 161C:63E ListFallMove161C
 * @run 70:BE3E
 * @stop BE5D
 * WHAT IT DOES: Plays the list at $BE5D, falls and moves.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ListFallMove161C(uint8_t slot)
{
    list_fall_move(slot, HOP_LIST, 0x1A, 0xBE49);
}

void abi_ListFallMove161C(void)
{
    ListFallMove161C(cpu.x);
}

/*
 * @routine 0EBE:5A4 LoadLeapByDistance0EBE
 * @run 71:CDA4
 * @stop CDDF
 * WHAT IT DOES: Loads, steps up and leaps with an X speed by the distance, towards the player.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadLeapByDistance0EBE(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) != 0) {
        ListFall24_0EBE(slot);
        return;
    }
    load_record(slot, 0xCDAC);
    leap_by_distance(slot, LEAP_SPEEDS_0EBE, 0xFC, 0xCDB4, 0xCDB7, 0xCDD7, 0xCDDE);
}

void abi_LoadLeapByDistance0EBE(void)
{
    LoadLeapByDistance0EBE(cpu.x);
}

/*
 * @routine 0EBE:5EF ListFall24_0EBE
 * @run 71:CDEF
 * @stop CE0E
 * WHAT IT DOES: Plays the list at $CBD1, falls and moves.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ListFall24_0EBE(uint8_t slot)
{
    list_fall_move(slot, LEAP_LIST_0EBE, 0x24, 0xCDFA);
}

void abi_ListFall24_0EBE(void)
{
    ListFall24_0EBE(cpu.x);
}

/*
 * @routine 161C:219 LoadLeapByDistance161C
 * @run 70:BA19
 * @stop BA54
 * WHAT IT DOES: Loads, steps up and leaps with an X speed by the distance, towards the player.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadLeapByDistance161C(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) != 0) {
        ListFall24_161C(slot);
        return;
    }
    load_record(slot, 0xBA21);
    leap_by_distance(slot, LEAP_SPEEDS_161C, 0xFB, 0xBA29, 0xBA2C, 0xBA4C, 0xBA53);
}

void abi_LoadLeapByDistance161C(void)
{
    LoadLeapByDistance161C(cpu.x);
}

/*
 * @routine 161C:264 ListFall24_161C
 * @run 70:BA64
 * @stop BA83
 * WHAT IT DOES: Plays the list at $B867, falls and moves.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ListFall24_161C(uint8_t slot)
{
    list_fall_move(slot, LEAP_LIST_161C, 0x24, 0xBA6F);
}

void abi_ListFall24_161C(void)
{
    ListFall24_161C(cpu.x);
}

/*
 * @routine 18DC:6A2 LoadAngleByArg18DC
 * @run 70:BEA2
 * @stop BED4
 * WHAT IT DOES: Loads, steps by facing and takes a heading by facing and argument.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadAngleByArg18DC(uint8_t slot)
{
    uint8_t value, index;

    if (RD8(OBJ->state[slot]) != 0) {
        ListMoveChannel18DC(slot);
        return;
    }
    load_record(slot, 0xBEAA);
    value = table_byte(ANGLE_STEPS, RD8(OBJ->facing_left[slot]));
    WR8(OBJ->vx_hi[slot], value);
    WR8(OBJ->vy_hi[slot], 0x04);
    move(slot, 0xBEBB);
    WR8(ZP->temp00, 0x00);
    WR8(ZP->temp01, 0x07);
    index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 2);
    index = (uint8_t)(index + RD8(OBJ->start_arg[slot]));
    velocity_from(table_byte(ANGLE_HEADINGS, index), slot, 0xBED3);
}

void abi_LoadAngleByArg18DC(void)
{
    LoadAngleByArg18DC(cpu.x);
}

/*
 * @routine 18DC:6DE ListMoveChannel18DC
 * @run 70:BEDE
 * @stop BEFF
 * WHAT IT DOES: Plays the list at $BEFF, moves and starts list channel 5 by its frame.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ListMoveChannel18DC(uint8_t slot)
{
    uint8_t y = 0, list;

    (void)step_list(slot, CHANNEL_LIST, &y, 0xBEE9);
    move(slot, 0xBEEC);
    list = (uint8_t)(((uint8_t)(RD8(OBJ->frame[slot]) - CHANNEL_FIRST_FRAME) >> 2) + CHANNEL_BASE);
    push8(slot);
    jsr_push(0xBEFD);
    (void)StartListChannelKind2(list, CHANNEL);
    jsr_pop();
    (void)pull8();                                           /* X, which nothing reads after */
}

void abi_ListMoveChannel18DC(void)
{
    ListMoveChannel18DC(cpu.x);
}

/*
 * @routine 12DE:6B6 LoadAimFromAbove12DE
 * @run 71:CEB6
 * @stop CEEA
 * WHAT IT DOES: Loads, steps by slot $10's facing and aims 20 above the player.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void LoadAimFromAbove12DE(uint8_t slot, uint8_t y)
{
    uint8_t value, angle;
    AngleExit aim;

    if (RD8(OBJ->state[slot]) != 0) {
        FallThenBurst12DE(slot, y);
        return;
    }
    load_record(slot, 0xCEBE);
    value = table_byte(ABOVE_STEPS, RD8(OBJ->facing_left[0x10]));
    WR8(OBJ->vx_hi[slot], value);
    WR8(OBJ->vy_hi[slot], 0xE0);
    move(slot, 0xCECF);
    WR8(ZP->temp08, 0);
    WR8(ZP->temp09, 0);
    WR8(ZP->temp0a, 0x14);
    WR8(ZP->temp0b, 0);
    jsr_push(0xCEDC);
    aim = AngleToPlayerOffset(slot);
    jsr_pop();
    push8(aim.a);
    WR8(ZP->temp00, 0x00);
    WR8(ZP->temp01, 0x06);
    angle = pull8();
    velocity_from(angle, slot, 0xCEE9);
}

void abi_LoadAimFromAbove12DE(void)
{
    LoadAimFromAbove12DE(cpu.x, cpu.y);
}

/*
 * @routine 12DE:6EC FallThenBurst12DE
 * @run 71:CEEC
 * @stop CF0D
 * WHAT IT DOES: Plays the list at $CF0D and moves; from Y $C0 starts the eight and is cleared.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void FallThenBurst12DE(uint8_t slot, uint8_t y)
{
    (void)step_list(slot, BURST_LIST, &y, 0xCEF7);
    move(slot, 0xCEFA);
    if (RD8(OBJ->y_hi[slot]) != 0) {
        return;
    }
    if (RD8(OBJ->y_lo[slot]) < BURST_FLOOR) {
        return;
    }
    jsr_push(0xCF09);
    StartEightAtBE_12DE(slot, y);
    jsr_pop();
    jsr_push(0xCF0C);
    ClearObject(slot);
    jsr_pop();
}

void abi_FallThenBurst12DE(void)
{
    FallThenBurst12DE(cpu.x, cpu.y);
}

/*
 * @routine 18DC:794 LoadRandomUp18DC
 * @run 70:BF94
 * @stop BFD3
 * WHAT IT DOES: Loads, steps at random, then a random X speed by facing, falling fast.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadRandomUp18DC(uint8_t slot)
{
    uint8_t value, index;

    if (RD8(OBJ->state[slot]) != 0) {
        ListMoveSlowing18DC(slot);
        return;
    }
    load_record(slot, 0xBF9C);
    value = (uint8_t)((random_byte(0xBF9F) & 0x3F) - 0x20);
    WR8(OBJ->vx_hi[slot], value);
    WR8(OBJ->vy_hi[slot], 0xE0);
    move(slot, 0xBFAF);
    value = (uint8_t)(RD8(OBJ->facing_left[slot]) << 3);
    WR8(ZP->temp00, value);
    index = (uint8_t)((random_byte(0xBFBA) & 0x03) << 1);
    index = (uint8_t)(index + RD8(ZP->temp00));
    value = table_byte(UP_SPEEDS, index);
    WR8(OBJ->vx_lo[slot], value);
    value = table_byte(UP_SPEEDS + 1, index);
    WR8(OBJ->vx_hi[slot], value);
    WR8(OBJ->vy_hi[slot], 0x0C);
}

void abi_LoadRandomUp18DC(void)
{
    LoadRandomUp18DC(cpu.x);
}

/*
 * @routine 18DC:7E5 ListMoveSlowing18DC
 * @run 70:BFE5
 * @stop C00A
 * WHAT IT DOES: Plays the list at $C00A and is cleared at its end; moves, losing 1 of the Y speed a frame.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ListMoveSlowing18DC(uint8_t slot)
{
    uint8_t y = 0;
    Sum low, high;

    if (step_list(slot, UP_LIST, &y, 0xBFF0) == FRAME_LIST_ENDED) {
        ClearObject(slot);
        return;
    }
    move(slot, 0xBFF8);
    low = sub_bytes(RD8(OBJ->vy_lo[slot]), 0x00, true);
    WR8(OBJ->vy_lo[slot], low.value);
    high = sub_bytes(RD8(OBJ->vy_hi[slot]), 0x01, low.carry);
    WR8(OBJ->vy_hi[slot], high.value);
}

void abi_ListMoveSlowing18DC(void)
{
    ListMoveSlowing18DC(cpu.x);
}

/*
 * @routine 101B:208 LoadByArgSpeeds101B
 * @run 70:B208
 * @stop B249
 * WHAT IT DOES: Loads, frame and speed by argument, mirrored by facing.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadByArgSpeeds101B(uint8_t slot)
{
    uint8_t attr, arg;

    if (RD8(OBJ->state[slot]) != 0) {
        BeatFallMove101B(slot);
        return;
    }
    load_record(slot, 0xB210);
    attr = RD8(OBJ->sprite_attr[slot]);
    WR8(OBJ->sprite_attr[slot], (uint8_t)(attr | 0x10));
    arg = RD8(OBJ->start_arg[slot]);
    WR8(OBJ->frame[slot], (uint8_t)(arg + RD8(OBJ->work_e[slot])));
    put_speeds(slot, BEAT_SPEEDS, (uint8_t)(RD8(OBJ->start_arg[slot]) << 2));
    negate_if_facing_left(slot, 0xB248);
}

void abi_LoadByArgSpeeds101B(void)
{
    LoadByArgSpeeds101B(cpu.x);
}

/*
 * @routine 101B:269 BeatFallMove101B
 * @run 70:B269
 * @stop B281
 * WHAT IT DOES: Starts the beat's pieces, falls and moves.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void BeatFallMove101B(uint8_t slot)
{
    jsr_push(0xB26C);
    StartKind9BOnBeat101B(slot);
    jsr_pop();
    fall_by(slot, 0x26);
    move(slot, 0xB280);
}

void abi_BeatFallMove101B(void)
{
    BeatFallMove101B(cpu.x);
}

/*
 * @routine 0EBF:3F1 AimAwayThenDelay0EBF
 * @run 71:D3F1
 * @stop D422
 * WHAT IT DOES: Takes a speed by the player's side and a random delay.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void AimAwayThenDelay0EBF(uint8_t slot)
{
    uint8_t index, value;

    if (RD8(OBJ->substate[slot]) != 0) {
        FlyUntilCount0EBF(slot);
        return;
    }
    index = (uint8_t)((side_of_player(slot, 0xD3F9) & 0x01) << 1);
    value = table_byte(AWAY_SPEEDS, index);
    WR8(OBJ->vx_hi[slot], value);
    value = table_byte(AWAY_SPEEDS + 1, index);
    WR8(OBJ->vx_lo[slot], value);
    value = table_byte(AWAY_DELAYS, (uint8_t)(random_byte(0xD40C) & 0x07));
    WR8(OBJ->work_d[slot], value);
    restart_animation(slot);
    INC8(OBJ->work_e[slot]);
    INC8(OBJ->substate[slot]);
}

void abi_AimAwayThenDelay0EBF(void)
{
    AimAwayThenDelay0EBF(cpu.x);
}

/*
 * @routine 0EBF:42E FlyUntilCount0EBF
 * @run 71:D42E
 * @stop D444
 * WHAT IT DOES: Animates and moves along X until OBJ_WORK_D runs out, then state 5.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FlyUntilCount0EBF(uint8_t slot)
{
    uint8_t y = 0x02;

    jsr_push(0xD433);
    (void)FaceAndAnimate0EBF(slot, &y);
    jsr_pop();
    if (DEC8(OBJ->work_d[slot]) != 0) {
        (void)ApplyVelocityX(slot);                          /* a tail jump */
        return;
    }
    WR8(OBJ->state[slot], 0x05);
    WR8(OBJ->substate[slot], 0);
}

void abi_FlyUntilCount0EBF(void)
{
    FlyUntilCount0EBF(cpu.x);
}

/*
 * @routine 117D:19C LaunchAtPlayerSide117D
 * @run 71:C19C
 * @stop C1CA
 * WHAT IT DOES: Leaps by the player's side, frame $38, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void LaunchAtPlayerSide117D(uint8_t slot, uint8_t y)
{
    uint8_t index, value;

    if (RD8(OBJ->substate[slot]) != 0) {
        LandThenState3_117D(slot, y);
        return;
    }
    index = (uint8_t)((side_of_player(slot, 0xC1A4) & 0x01) << 1);
    value = table_byte(LAUNCH_SPEEDS + 1, index);
    WR8(OBJ->vx_hi[slot], value);
    value = table_byte(LAUNCH_SPEEDS, index);
    WR8(OBJ->vx_lo[slot], value);
    WR8(OBJ->vy_hi[slot], 0xFD);
    WR8(OBJ->vy_lo[slot], 0x80);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->frame[slot], 0x38);
    INC8(OBJ->substate[slot]);
}

void abi_LaunchAtPlayerSide117D(void)
{
    LaunchAtPlayerSide117D(cpu.x, cpu.y);
}

/*
 * @routine 117D:1CE LandThenState3_117D
 * @run 71:C1CE
 * @stop C1E4
 * WHAT IT DOES: On landing, state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void LandThenState3_117D(uint8_t slot, uint8_t y)
{
    bool carry;
    Mover mover;

    carry = land_on_row_shim(slot, &y);
    jsr_push(0xC1D6);
    mover = StopOnLandingFrontColumn(FRONT_HEIGHT, slot, y, carry);
    mover_exit_shim(mover, 0x01);
    jsr_pop();
    if ((mover.hits & 0x01) == 0) {
        return;
    }
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x03);
}

void abi_LandThenState3_117D(void)
{
    LandThenState3_117D(cpu.x, cpu.y);
}

/*
 * @routine 161B:741 LoadRandomPiece161B
 * @run 70:B741
 * @stop B773
 * WHAT IT DOES: Loads a piece with its frame and a speed from the table.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadRandomPiece161B(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) != 0) {
        FallUnlimitedThenClear161B(slot);
        return;
    }
    load_record(slot, 0xB749);
    WR8(OBJ->frame[slot], (uint8_t)((random_byte(0xB74C) & 0x03) + 0x13));
    put_speeds(slot, PIECE_SPEEDS, (uint8_t)(RD8(OBJ->start_arg[slot]) << 2));
}

void abi_LoadRandomPiece161B(void)
{
    LoadRandomPiece161B(cpu.x);
}

/*
 * @routine 161B:793 FallUnlimitedThenClear161B
 * @run 70:B793
 * @stop B7A3
 * WHAT IT DOES: Cleared once below the screen; else falls without limit and moves.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FallUnlimitedThenClear161B(uint8_t slot)
{
    fall_unlimited_then_clear(slot, 0xB7A0);
}

void abi_FallUnlimitedThenClear161B(void)
{
    FallUnlimitedThenClear161B(cpu.x);
}

/*
 * @routine 12DB:0A4 LoadPieceByWork12DB
 * @run 70:B0A4
 * @stop B0D0
 * WHAT IT DOES: Loads a piece with its frame and a speed from the table.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadPieceByWork12DB(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) != 0) {
        FallUnlimitedThenClear12DB(slot);
        return;
    }
    load_record(slot, 0xB0AC);
    WR8(OBJ->frame[slot], 0x17);
    put_speeds(slot, WORK_SPEEDS, (uint8_t)(RD8(OBJ->work_d[slot]) << 2));
}

void abi_LoadPieceByWork12DB(void)
{
    LoadPieceByWork12DB(cpu.x);
}

/*
 * @routine 12DB:110 FallUnlimitedThenClear12DB
 * @run 70:B110
 * @stop B120
 * WHAT IT DOES: Cleared once below the screen; else falls without limit and moves.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FallUnlimitedThenClear12DB(uint8_t slot)
{
    fall_unlimited_then_clear(slot, 0xB11D);
}

void abi_FallUnlimitedThenClear12DB(void)
{
    FallUnlimitedThenClear12DB(cpu.x);
}

/*
 * @routine 05CB:79B ThrowOnCounts05CB
 * @run 70:B79B
 * @stop B7D7
 * WHAT IT DOES: When the count's low bits are one of a table's values, throws a kind $9E piece with that entry's speeds, sound $18.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: X the object; Y and C, which the caller takes on.
 */
ThrowEnd ThrowOnCounts05CB(uint8_t slot)
{
    uint8_t count, entry;
    ThrowEnd end = { 0 };

    count = (uint8_t)(RD8(OBJ->work_d[slot]) & 0x3F);
    for (entry = 0; entry < 0x08; entry++) {
        if (count == table_byte(THROW_05CB_COUNTS, entry)) {
            return throw_piece(FindFreeSlotFrom20, slot, entry, 0x9E, THROW_05CB_SPEEDS, 0x18,
                               0xB7B3, 0xB7BA, 0xB7BF, 0xB7D3);
        }
    }
    end.slot = slot;
    end.y = 0x08;
    end.carry = true;
    return end;
}

void abi_ThrowOnCounts05CB(void)
{
    throw_exit_shim(ThrowOnCounts05CB(cpu.x));
}

/*
 * @routine 09EB:4AB ThrowOnCounts09EB
 * @run 70:B4AB
 * @stop B4E7
 * WHAT IT DOES: When the count's low bits are one of a table's values, throws a kind $9E piece with that entry's speeds, sound $18.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: X the object; Y and C, which the caller takes on.
 */
ThrowEnd ThrowOnCounts09EB(uint8_t slot)
{
    uint8_t count, entry;
    ThrowEnd end = { 0 };

    for (entry = 0; entry < 0x08; entry++) {
        count = (uint8_t)(RD8(OBJ->work_g[slot]) & 0x1F);     /* read again each time round */
        if (count == table_byte(THROW_09EB_COUNTS, entry)) {
            return throw_piece(FindFreeSlotFrom30, slot, entry, 0x9E, THROW_09EB_SPEEDS, 0x18,
                               0xB4C3, 0xB4CA, 0xB4CF, 0xB4E3);
        }
    }
    end.slot = slot;
    end.y = 0x08;
    end.carry = true;
    return end;
}

void abi_ThrowOnCounts09EB(void)
{
    throw_exit_shim(ThrowOnCounts09EB(cpu.x));
}
