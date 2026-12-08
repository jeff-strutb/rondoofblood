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
#include "calls_b6.h"
#include "calls_b29.h"
#include "calls_lift_c.h"
#include "calls_b.h"
#include "calls_b2.h"
#include "calls_b6.h"
#include "common_objects.h"
#include "stage_enemies_l8.h"

enum {
    SHIELD_BOXES = 0xBAC0, SHIELD_LEADER = 0x10, SHIELD_LEADER_KIND = 0xA4,
    DISSOLVE_LIST = 0xBCD9,
    DEBRIS_ROW = 0xD0, LAND_HEIGHT = 0x0A, LAND_FRAME = 0x66, RISE_LIST = 0xD7A4,
    CHASE_FAR = 0x60, LEAP_ROW = 0x9A,
    GATE_SCREEN = 0x04, GATE_SOUND = 0x57,
    INTRO_SOUND = 0x99, INTRO_LIST = 0xAC31, INTRO_LIST_AFTER = 0xACAE,
    ARM_BOXES = 0xD8DA, ARM_LEADER_KIND = 0x34, ARM_LAST_ROW = 0x22
};

/* A hit box of four bytes from a table. */
static void put_box(uint8_t slot, uint16_t table, uint8_t index, bool size_first)
{
    uint8_t value;

    value = table_byte(table, index);
    if (size_first) {
        WR8(OBJ->hitbox_half_w[slot], value);
        value = table_byte((uint16_t)(table + 1), index);
        WR8(OBJ->hitbox_half_h[slot], value);
        value = table_byte((uint16_t)(table + 2), index);
        WR8(OBJ->hitbox_dx[slot], value);
        value = table_byte((uint16_t)(table + 3), index);
        WR8(OBJ->hitbox_dy[slot], value);
        return;
    }
    WR8(OBJ->hitbox_dx[slot], value);
    value = table_byte((uint16_t)(table + 1), index);
    WR8(OBJ->hitbox_dy[slot], value);
    value = table_byte((uint16_t)(table + 2), index);
    WR8(OBJ->hitbox_half_w[slot], value);
    value = table_byte((uint16_t)(table + 3), index);
    WR8(OBJ->hitbox_half_h[slot], value);
}

static void copy_place(uint8_t from, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)CopyObjectPlaceBack(from, slot);
    jsr_pop();
}

/* The sound and debris (calls_b.c), which ends in a jump: Y and C as it leaves them. */
static void debris_shim(uint8_t slot, uint8_t *y, bool *carry)
{
    jsr_push(0xD77F);
    Sound23ThenDebris0EBF(slot, *y);
    jsr_pop();
    *y = cpu.y;
    *carry = (cpu.p & P_C) != 0;
}

/*
 * @routine 18DC:27D ShieldOfLeader18DC
 * @run 70:BA7D
 * WHAT IT DOES: Rides the kind $A4 object in slot $10 with the box its start argument picks; gone without it.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ShieldOfLeader18DC(uint8_t slot)
{
    uint8_t value;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xBA85);
        value = (uint8_t)(RD8(OBJ->start_arg[slot]) << 2);
        put_box(slot, SHIELD_BOXES, value, true);
        return;
    }
    if (RD8(OBJ->kind[SHIELD_LEADER]) != SHIELD_LEADER_KIND) {
        ClearObject(slot);
        return;
    }
    copy_place(SHIELD_LEADER, slot, 0xBAB3);
    value = RD8(OBJ->facing_left[SHIELD_LEADER]);
    WR8(OBJ->facing_left[slot], value);
    value = RD8(OBJ->hitbox_on[SHIELD_LEADER]);
    WR8(OBJ->hitbox_on[slot], value);
}

void abi_ShieldOfLeader18DC(void)
{
    ShieldOfLeader18DC(cpu.x);
}

/*
 * @routine 072C:495 DissolveFall072C
 * @run 70:BC95
 * WHAT IT DOES: Every fourth count a dissolve step and falling; below the second screen becomes kind $22.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void DissolveFall072C(uint8_t slot)
{
    uint8_t y = 0, angle;

    (void)step_list(slot, DISSOLVE_LIST, &y, 0xBCA0);
    if ((RD8(OBJ->work_d[slot]) & 0x03) != 0) {
        return;
    }
    angle = (uint8_t)((uint8_t)(RD8(OBJ->work_o[slot]) + 0x13) & 0x3F);
    WR8(OBJ->work_o[slot], angle);
    cpu.a = angle;                                        /* $BCF5, run first, takes the angle in A */
    jsr_push(0xBCB5);
    EachOfPatterns072C_4E6(slot);
    jsr_pop();
    FallThenBecome22_072C(slot, RD8(OBJ->vy_lo[slot]), false);   /* a tail jump */
}

void abi_DissolveFall072C(void)
{
    DissolveFall072C(cpu.x);
}

/*
 * @routine 0EBF:760 LandAnimateByRise0EBF
 * @run 71:D760
 * WHAT IT DOES: Fades by OBJ_WORK_H, falls and lands (state on), showing frame $66 falling or the list rising.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void LandAnimateByRise0EBF(uint8_t slot, uint8_t y)
{
    uint8_t wait, row;
    bool carry;
    Mover mover;

    wait = RD8(OBJ->work_h[slot]);
    if (wait != 0) {
        y = (uint8_t)(wait >> 4);
        WR8(OBJ->sprite_attr[slot], (uint8_t)(y + 0x8C));
        DEC8(OBJ->work_h[slot]);
    }
    row = (uint8_t)(RD8(OBJ->y_lo[slot]) & 0xF0);
    carry = row >= DEBRIS_ROW;
    if (row == DEBRIS_ROW) {
        debris_shim(slot, &y, &carry);
    }
    WR8(ZP->product.mid, LAND_HEIGHT);
    jsr_push(0xD786);
    mover = StopOnLanding(LAND_HEIGHT, slot, y, carry);
    mover_exit_shim(mover, 0x01);
    jsr_pop();
    y = mover.wall.column;
    if ((mover.hits & 0x01) != 0) {
        WR8(OBJ->substate[slot], 0);
        INC8(OBJ->state[slot]);
    }
    if ((RD8(OBJ->vy_hi[slot]) & 0x80) == 0) {
        WR8(OBJ->frame[slot], LAND_FRAME);
        return;
    }
    WR8(ZP->temp10, (uint8_t)RISE_LIST);
    WR8(ZP->temp11, (uint8_t)(RISE_LIST >> 8));
    (void)StepObjectFrames(slot, &y);                        /* a tail jump */
}

void abi_LandAnimateByRise0EBF(void)
{
    LandAnimateByRise0EBF(cpu.x, cpu.y);
}

/*
 * @routine 0F6C:4FA ChaseOrLeap0F6C
 * @run 70:BCFA
 * WHAT IT DOES: Runs toward the player; turned away or at an edge, turns or goes to state 5.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ChaseOrLeap0F6C(uint8_t slot)
{
    uint8_t side;
    L8LeapYesArm leap;
    L8HurtOnceArm hurt;

    jsr_push(0xBCFD);
    leap = StartLeapWhenHurtAnswerYes(slot, 0);              /* Y is not read */
    jsr_pop();
    if (leap.yes) {
        return;
    }
    jsr_push(0xBD03);
    hurt = HurtOnceThenAnswerYes(slot, 0);
    jsr_pop();
    if (hurt.yes) {
        return;
    }
    jsr_push(0xBD09);
    (void)StepListByNumberTableC585(slot, 0);
    jsr_pop();
    move_x(slot, 0xBD0C);
    if (distance_x(slot, 0xBD0F).distance >= CHASE_FAR) {
        side = (uint8_t)(side_of_player(slot, 0xBD16) & 0x01);
        if ((uint8_t)(side ^ RD8(OBJ->facing_left[slot])) != 0) {
            goto leap_now;
        }
    }
    if (!side_bit1_shim(&slot, 0xBD20)) {
        return;
    }
    if (RD8(OBJ->y_lo[0]) != LEAP_ROW) {
        jsr_push(0xBD2C);
        (void)ToggleFacing(slot);
        jsr_pop();
        (void)NegateVelocityX(slot);                         /* a tail jump */
        return;
    }
leap_now:
    WR8(OBJ->work_d[slot], 0x0C);
    jsr_push(0xBD38);
    (void)ClearAnimationThenStepListC585(slot, 0);
    jsr_pop();
    WR8(OBJ->state[slot], 0x05);
}

void abi_ChaseOrLeap0F6C(void)
{
    ChaseOrLeap0F6C(cpu.x);
}

/*
 * @routine 101D:09D GateOnScreen4_101D
 * @run 71:C09D
 * WHAT IT DOES: On screen 4 shuts the way behind (sound $57); $20 counts on, hit-tested and the state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void GateOnScreen4_101D(uint8_t slot, uint8_t y)
{
    uint8_t attr;

    if (RD8(OBJ->substate[slot]) == 0) {
        if (rd8(ScrollXHiScreen) != GATE_SCREEN) {
            return;
        }
        sound(GATE_SOUND, slot, y, 0xC0AE);
        wr8(ScrollXMinHi, GATE_SCREEN);
        WR8(OBJ->frame[slot], (uint8_t)(RD8(OBJ->start_arg[slot]) + 0x9C));
        attr = RD8(OBJ->sprite_attr[slot]);
        WR8(OBJ->sprite_attr[slot], (uint8_t)(attr | 0x10));
        WR8(OBJ->work_j[slot], 0x20);
        INC8(OBJ->substate[slot]);
        return;
    }
    if (DEC8(OBJ->work_j[slot]) != 0) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0x02);
    WR8(OBJ->sprite_attr[slot], 0);
    INC8(OBJ->state[slot]);
    WR8(OBJ->substate[slot], 0);
}

void abi_GateOnScreen4_101D(void)
{
    GateOnScreen4_101D(cpu.x, cpu.y);
}

/*
 * @routine 088A:3B8 IntroList088A
 * @run 70:ABB8
 * WHAT IT DOES: The entrance: roars (sound $99) after a delay, its list (shorter once seen), then the music and a leap.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void IntroList088A(uint8_t slot, uint8_t y)
{
    uint8_t value;
    FrameStep step;

    value = (uint8_t)(rd8(zWaveCounter) & 0x01);
    value = (uint8_t)(value | RD8(OBJ->work_e[slot]));
    if (value == 0) {
        if (DEC8(OBJ->work_d[slot]) == 0) {
            WR8(OBJ->work_e[slot], 0x01);
            sound(INTRO_SOUND, slot, y, 0xABD0);
        }
    }
    WR8(ZP->temp10, (uint8_t)INTRO_LIST);
    WR8(ZP->temp11, (uint8_t)(INTRO_LIST >> 8));
    if (rd8(zField92) != 0) {
        WR8(ZP->temp10, (uint8_t)INTRO_LIST_AFTER);
        WR8(ZP->temp11, (uint8_t)(INTRO_LIST_AFTER >> 8));
    }
    jsr_push(0xABE7);
    step = StepObjectFrames(slot, &y);
    jsr_pop();
    if (step != FRAME_LIST_ENDED) {
        return;
    }
    RMW8(ZP->field8e, old, old & 0xF7);
    RMW8(ZP->field8e, old, old & 0xEF);
    jsr_push(0xABF0);
    play_track_exit_shim(CdPlayAgain(slot, y));
    jsr_pop();
    wr8(zField92, 0x01);
    jsr_push(0xABF7);
    (void)StartThreeNumberedObjects(slot);
    jsr_pop();
    WR8(OBJ->vy_hi[slot], 0xFC);
    INC8(OBJ->state[slot]);
}

void abi_IntroList088A(void)
{
    IntroList088A(cpu.x, cpu.y);
}

/*
 * @routine 1180:05A ArmByLeader1180
 * @run 71:D85A
 * WHAT IT DOES: A limb of the kind $34 object before it: its place, facing, hit test and the box for its frame.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ArmByLeader1180(uint8_t slot)
{
    uint8_t row, value, nz;
    bool carry;

    if (RD8(OBJ->state[slot]) == 0) {
        (void)LoadObjectRecord(slot, &nz, &carry);           /* a tail jump */
        return;
    }
    if (RD8_IDX((uint16_t)(COL(OBJ->kind) - 1), slot) != ARM_LEADER_KIND) {
        ClearObject(slot);
        return;
    }
    copy_place((uint8_t)(slot - 1), slot, 0xD872);
    row = (uint8_t)(RD8_IDX((uint16_t)(COL(OBJ->frame) - 1), slot) - 0x02);
    if (row >= ARM_LAST_ROW) {
        row = ARM_LAST_ROW;
    }
    put_box(slot, ARM_BOXES, (uint8_t)(row << 2), false);
    value = RD8_IDX((uint16_t)(COL(OBJ->facing_left) - 1), slot);
    WR8(OBJ->facing_left[slot], value);
    value = RD8_IDX((uint16_t)(COL(OBJ->hitbox_on) - 1), slot);
    WR8(OBJ->hitbox_on[slot], value);
}

void abi_ArmByLeader1180(void)
{
    ArmByLeader1180(cpu.x);
}
