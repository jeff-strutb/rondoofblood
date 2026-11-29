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
#include "calls_b22.h"
#include "calls_b23.h"
#include "calls_b31.h"
#include "calls_lift_c.h"
#include "calls_b7.h"
#include "calls_b11.h"
#include "calls_b21.h"
#include "calls_b22.h"
#include "calls_b23.h"
#include "calls_b25.h"
#include "common_objects.h"
#include "stage0b_objects_c.h"

enum {
    DRIFT_PLACES = 0xD9D2, DRIFT_KIND = 0xB1, DRIFT_Y = 0x80, DRIFT_AFTER = 0x07, DRIFT_FIRST_PLACE = 0x0E,
    SPIT_LIST = 0xBD9E, SPIT_SOUND = 0x11, SPIT_KIND = 0x49,
    PACE_FAR = 0xFF, PACE_NEAR = 0x60,
    ORBIT_TURNS = 0xCD51, ORBIT_LAND_STEP = 0x0E, ORBIT_SOUND = 0x19, ORBIT_PROBE = 0x03,
    STOP_LIST = 0xBC47,
    CARRY_STEP_A = 0xDD30, CARRY_STEP_B = 0xDC93, CARRY_LINE = 0xBC,
    SHAFT_SOUND = 0xFE
};

/* DriftingBackground1020 (calls_b23.c, still on the registers), jumped to: X the object, Y as the loop left it. */
static void drifting_background_shim(uint8_t slot, uint8_t y)
{
    cpu.x = slot;
    cpu.y = y;
    abi_DriftingBackground1020();
}

/* The two routines of the overlay StepThenCarry0EC0 calls first: X the object, the second with A. */
static void carry_steps_shim(uint8_t slot)
{
    cpu.x = slot;
    call_routine(0xDC39, CARRY_STEP_A);
    cpu.a = CARRY_LINE;
    abi_nz(CARRY_LINE);
    call_routine(0xDC3E, CARRY_STEP_B);
}

/* StepOffThenWake0EC0 (calls_b25.c) and PlatformCarry0EC0 (calls_b22.c), still on the registers: X the object. */
static void step_off_shim(uint8_t slot)
{
    cpu.x = slot;
    jsr_push(0xDC41);
    abi_StepOffThenWake0EC0();
    jsr_pop();
}

static void platform_carry_shim(uint8_t slot)
{
    cpu.x = slot;
    abi_PlatformCarry0EC0();                                 /* branched to */
}

/*
 * @routine 1020:190 StartSixDrifting1020
 * @run 71:D990
 * WHAT IT DOES: Starts eight kind $B1 pieces in the eight slots from this one, placed by a table and the scroll, then runs the first.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void StartSixDrifting1020(uint8_t slot)
{
    uint8_t arg, piece, index, value;

    arg = RD8(OBJ->start_arg[slot]);
    WR8(ZP->temp00, arg);
    index = DRIFT_FIRST_PLACE;
    piece = (uint8_t)(slot + DRIFT_AFTER);
    do {
        jsr_push(0xD99F);
        ClearObject(piece);
        jsr_pop();
        WR8(OBJ->kind[piece], DRIFT_KIND);
        WR8(OBJ->y_lo[piece], DRIFT_Y);
        value = table_byte(DRIFT_PLACES, index);
        WR8(OBJ->x_lo[piece], value);
        value = table_byte(DRIFT_PLACES + 1, index);
        WR8(OBJ->x_hi[piece], value);
        value = RD8(ZP->temp00);
        WR8(OBJ->start_arg[piece], value);
        value = (uint8_t)(((rd8(ScrollXLo) & 0x0F) ^ 0xFF) + 1);
        value = (uint8_t)(value + RD8(OBJ->x_lo[piece]));
        WR8(OBJ->x_lo[piece], value);
        piece--;
        index = (uint8_t)(index - 2);
    } while ((index & 0x80) == 0);
    piece++;
    drifting_background_shim(piece, index);
}

void abi_StartSixDrifting1020(void)
{
    StartSixDrifting1020(cpu.x);
}

/*
 * @routine 161C:55B SpitNumbered161C
 * @run 70:BD5B
 * WHAT IT DOES: While the list runs, every fourth count spits a numbered kind $49 object; at its end state 5.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void SpitNumbered161C(uint8_t slot)
{
    uint8_t y = 0, to, value;

    if (step_list(slot, SPIT_LIST, &y, 0xBD66) == FRAME_LIST_ENDED) {
        WR8(OBJ->work_d[slot], 0x20);
        WR8(OBJ->state[slot], 0x05);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    if ((RD8(OBJ->work_h[slot]) & 0x03) != 0) {
        return;
    }
    if (!find_slot(FindFreeSlotFrom30, &to, 0xBD72)) {
        return;
    }
    sound(SPIT_SOUND, slot, to, 0xBD79);
    start_at_place(SPIT_KIND, slot, to, 0xBD7E);
    value = (uint8_t)(RD8(OBJ->work_i[slot]) & 0x07);
    WR8(OBJ->work_d[to], value);
    INC8(OBJ->work_i[slot]);
    value = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[to], value);
}

void abi_SpitNumbered161C(void)
{
    SpitNumbered161C(cpu.x);
}

/*
 * @routine 13FB:4D9 PaceTowardUnlessLeader13FB
 * @run 70:B4D9
 * WHAT IT DOES: Nearer than $60 (or at the far limit, turned round) walks; unless slot $11 is in state 3, after $40 counts state 4.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void PaceTowardUnlessLeader13FB(uint8_t slot)
{
    uint8_t value, distance;
    bool walk = false;

    WR8(OBJ->work_l[slot], 0x01);
    value = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->work_j[slot], value);
    distance = distance_x(slot, 0xB4E7).distance;
    if (distance >= PACE_FAR) {
        value = RD8(OBJ->work_j[slot]);
        WR8(OBJ->work_j[slot], (uint8_t)(value ^ 0x01));
        walk = true;
    } else if (distance < PACE_NEAR) {
        walk = true;
    }
    if (walk) {
        jsr_push(0xB4FC);
        WalkByTable13FB(slot, 0);                            /* Y only carries the animation step's index */
        jsr_pop();
    }
    value = (uint8_t)(side_of_player(slot, 0xB4FF) & 0x01);
    WR8(OBJ->facing_left[slot], value);
    if (RD8(OBJ->state[0x11]) == 0x03) {
        return;
    }
    if (RD8(OBJ->work_g[slot]) != 0) {
        DEC8(OBJ->work_g[slot]);
        return;
    }
    WR8(OBJ->work_l[slot], 0);
    WR8(OBJ->work_g[slot], 0x40);
    WR8(OBJ->state[slot], 0x04);
    WR8(OBJ->substate[slot], 0);
}

void abi_PaceTowardUnlessLeader13FB(void)
{
    PaceTowardUnlessLeader13FB(cpu.x);
}

/*
 * @routine 101E:4F5 OrbitUntilLanding101E
 * @run 71:CCF5
 * WHAT IT DOES: Turns toward slot $10's angle and flies round it, probing for ground at the bottom (sound $19); until $10 stops, then two states back.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void OrbitUntilLanding101E(uint8_t slot)
{
    uint8_t angle, leader, value, y;
    Probe probe;

    jsr_push(0xCCF8);
    FollowPreviousWithSlot16_101E(slot);
    jsr_pop();
    angle = (uint8_t)(RD8(OBJ->work_e[slot]) & 0xF8);
    leader = RD8(OBJ->work_d[0x10]);
    if (angle != leader) {
        value = RD8(OBJ->facing_left[0x10]);
        angle = RD8(OBJ->work_e[slot]);
        WR8(OBJ->work_e[slot], (uint8_t)(angle + table_byte(ORBIT_TURNS, value)));
    } else if (RD8(OBJ->work_d[slot]) == ORBIT_LAND_STEP) {
        if (RD8(OBJ->work_j[slot]) == 0) {
            INC8(OBJ->work_j[slot]);
            WR8(ZP->product.mid, 0x00);
            y = (uint8_t)(slot - 1);                         /* as the follow's place copy left it */
            jsr_push(0xCD1A);
            probe = ProbeTerrain(ORBIT_PROBE, slot, y, true);    /* C from the step's compare */
            probe_exit_shim(probe);
            jsr_pop();
            if ((probe.answer & 0x03) != 0) {
                sound(ORBIT_SOUND, slot, probe.column, 0xCD23);
                jsr_push(0xCD26);
                StartSix9A_101E(slot, probe.column);
                jsr_pop();
            }
        }
    }
    WR8(ZP->temp00, 0);
    value = RD8(OBJ->work_i[slot]);
    WR8(ZP->temp01, value);
    value = RD8(OBJ->work_e[slot]);
    jsr_push(0xCD42);
    (void)SetVelocityFromAngle(value, slot);
    jsr_pop();
    move(slot, 0xCD45);
    if (RD8(OBJ->work_m[0x10]) != 0) {
        return;
    }
    DEC8(OBJ->state[slot]);
    DEC8(OBJ->state[slot]);
}

void abi_OrbitUntilLanding101E(void)
{
    OrbitUntilLanding101E(cpu.x);
}

/*
 * @routine 117C:3EB StopOffscreenThenTurn117C
 * @run 70:BBEB
 * WHAT IT DOES: Stops (gone if far off screen), then after $20 counts faces the player and goes on; then $BC50.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void StopOffscreenThenTurn117C(uint8_t slot)
{
    uint8_t y = 0, high, facing;
    FrameStep step;
    SideResult side;
    bool carry;

    if (RD8(OBJ->substate[slot]) == 0) {
        restart_animation(slot);
        WR8(OBJ->vx_hi[slot], 0);
        WR8(OBJ->vx_lo[slot], 0);
        WR8(OBJ->work_e[slot], 0x20);
        INC8(OBJ->substate[slot]);
        high = RD8(OBJ->x_hi[slot]);
        if (high == 0) {
            return;
        }
        if ((high & 0x80) == 0) {
            if (RD8(OBJ->x_lo[slot]) >= 0x40) {
                ClearObject(slot);
            }
            return;
        }
        if (RD8(OBJ->x_lo[slot]) < 0xC0) {
            ClearObject(slot);
        }
        return;
    }
    step = step_list(slot, STOP_LIST, &y, 0xBC2C);
    carry = step == FRAME_CHANGED;
    if (DEC8(OBJ->work_e[slot]) == 0) {
        jsr_push(0xBC34);
        side = SideOfPlayer(slot);
        jsr_pop();
        if (side.carry_set) {
            carry = side.carry;
        }
        facing = (uint8_t)(side.sides & 0x01);
        WR8(OBJ->facing_left[slot], facing);
        WR8(OBJ->work_e[slot], 0x40);
        INC8(OBJ->state[slot]);
        WR8(OBJ->substate[slot], 0);
    }
    ToState3WhenOffFloor117C(slot, y, carry);                /* a tail jump */
}

void abi_StopOffscreenThenTurn117C(void)
{
    StopOffscreenThenTurn117C(cpu.x);
}

/*
 * @routine 0EC0:436 StepThenCarry0EC0
 * @run 71:DC36
 * WHAT IT DOES: Runs the platform's steps; unless OBJ_WORK_E counts, then carries the player (PlatformCarry0EC0).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void StepThenCarry0EC0(uint8_t slot)
{
    carry_steps_shim(slot);
    step_off_shim(slot);
    if (RD8(OBJ->work_e[slot]) != 0) {
        DEC8(OBJ->work_e[slot]);
        return;
    }
    platform_carry_shim(slot);
}

void abi_StepThenCarry0EC0(void)
{
    StepThenCarry0EC0(cpu.x);
}

/*
 * @routine 10CD:358 OpenVerticalShaft10CD
 * @run 71:C358
 * WHAT IT DOES: Pushes the player up until the scroll reaches the top; then the level turns horizontal with its object stream at $B229.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void OpenVerticalShaft10CD(uint8_t slot, uint8_t y)
{
    uint8_t stored, event, byte;

    if (rd8(ScrollYLo) != 0) {
        wr8(zPushYHi, 0xFF);
        wr8(zPlayerPush, 0x09);
        return;
    }
    wr8(ScrollYFrac, 0);
    WR8(OBJ->work_e[0], 0x01);
    wr8(CameraMode, 0x0C);
    wr8(zRasterEffect, 0x1C);
    wr8(ScrollXMinHi, 0x01);
    wr8(ScrollXMaxHi, 0x06);
    wr8(LevelAxis, 0x00);
    wr8(LevelStreamLo, 0x29);
    wr8(LevelStreamHi, 0xB2);
    RMW8(ZP->field8e, old, old | 0x10);
    sound(SHAFT_SOUND, slot, y, 0xC397);
    jsr_push(0xC39A);
    (void)RecordObjectEvent(slot, &stored, &event, &byte);
    jsr_pop();
    ClearObject(slot);
}

void abi_OpenVerticalShaft10CD(void)
{
    OpenVerticalShaft10CD(cpu.x, cpu.y);
}
