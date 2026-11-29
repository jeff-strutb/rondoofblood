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
#include "calls_b28.h"
#include "calls_lift_c.h"
#include "calls_b4.h"
#include "calls_b22.h"

enum {
    LUNGE_LIST = 0xB463, LUNGE_FRAME = 0x17, LUNGE_SOUND = 0xCD, STOMP_SOUND = 0x1F, LUNGE_SPEEDS = 0xB470,
    WALK_LISTS = 0xB2DA, WALK_TURNS = 0xB2FC, WALK_SPEEDS = 0xB2FE, WALK_FIRST_STATE = 0x04,
    SPIT_LIST = 0xBDA4, SPIT_FRAME = 0x25, SPIT_SOUND = 0x2E, SPIT_SLOT = 0x50, SPIT_KIND = 0x2F,
    FLICKER_LIST = 0xB4A3, FLICKER_MASKS = 0xB49B,
    SPARK_LIST = 0xC0A3,
    BURST_LIST = 0xBCD6, BURST_FIRST = 0x13, BURST_END = 0x19, BURST_KIND = 0x2E, BURST_SOUND = 0xE5,
    STOMP_LISTS = 0xCC9F, STOMP_WAITS = 0xCC9B, STOMP_FRAME_A = 0x26, STOMP_FRAME_B = 0x2D
};

/* WalkTurnOrStop0E0B (calls_b22.c, still on the registers): X the object, Y as the caller holds it; true when it
 * turned. */
static bool walk_turn_shim(uint8_t slot, uint8_t y)
{
    cpu.x = slot;
    cpu.y = y;
    abi_WalkTurnOrStop0E0B();
    return (cpu.p & P_C) != 0;
}

/* SteerAndBob12DC (calls_b22.c, still on the registers): X the object. */
static void steer_and_bob_shim(uint8_t slot)
{
    cpu.x = slot;
    jsr_push(0xBD6C);
    abi_SteerAndBob12DC();
    jsr_pop();
}

/*
 * @routine 0E0B:42E LungeFromList0E0B
 * @run 70:B42E
 * WHAT IT DOES: At frame $17 lunges (sounds $CD, $1F); at the list's end state 5.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LungeFromList0E0B(uint8_t slot)
{
    uint8_t y = 0, facing, speed;
    FrameStep step;

    step = step_list(slot, LUNGE_LIST, &y, 0xB439);
    if (step == FRAME_LIST_ENDED) {
        WR8(OBJ->state[slot], 0x05);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->frame[slot]) != LUNGE_FRAME) {
        return;
    }
    sound(LUNGE_SOUND, slot, y, 0xB449);
    sound(STOMP_SOUND, slot, y, 0xB44E);
    facing = RD8(OBJ->facing_left[slot]);
    speed = table_byte(LUNGE_SPEEDS, facing);
    WR8(OBJ->vx_hi[slot], speed);
    (void)walk_turn_shim(slot, facing);                      /* a tail jump */
}

void abi_LungeFromList0E0B(void)
{
    LungeFromList0E0B(cpu.x);
}

/*
 * @routine 0E0B:29F WalkByStateTurning0E0B
 * @run 70:B29F
 * WHAT IT DOES: Walks the state's list at OBJ_WORK_E's speed; on turning at a wall takes the next state from a table.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void WalkByStateTurning0E0B(uint8_t slot)
{
    uint8_t index, value, y;
    FrameStep step;
    bool turned;

    index = (uint8_t)((uint8_t)(RD8(OBJ->state[slot]) - WALK_FIRST_STATE) << 1);
    value = table_byte(WALK_LISTS, index);
    WR8(ZP->temp10, value);
    value = table_byte(WALK_LISTS + 1, index);
    WR8(ZP->temp11, value);
    y = index;
    jsr_push(0xB2B4);
    step = StepObjectFrames(slot, &y);
    jsr_pop();
    if (step != FRAME_CHANGED) {
        return;
    }
    index = (uint8_t)(RD8(OBJ->work_e[slot]) << 1);
    value = table_byte(WALK_SPEEDS + 1, index);
    WR8(OBJ->vx_hi[slot], value);
    value = table_byte(WALK_SPEEDS, index);
    WR8(OBJ->vx_lo[slot], value);
    jsr_push(0xB2CA);
    turned = walk_turn_shim(slot, index);
    jsr_pop();
    if (!turned) {
        return;
    }
    index = (uint8_t)(RD8(OBJ->state[slot]) - WALK_FIRST_STATE);
    value = table_byte(WALK_TURNS, index);
    WR8(OBJ->state[slot], value);
}

void abi_WalkByStateTurning0E0B(void)
{
    WalkByStateTurning0E0B(cpu.x);
}

/*
 * @routine 12DC:569 SpitWhileList12DC
 * @run 70:BD69
 * WHAT IT DOES: Steers and runs the list, spitting kind $2F at frame $25; at its end state 2.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void SpitWhileList12DC(uint8_t slot)
{
    uint8_t y = 0, facing;
    FrameStep step;

    steer_and_bob_shim(slot);
    jsr_push(0xBD6F);
    cpu.y = SpawnWhileEarly12DC(slot, cpu.y);
    jsr_pop();
    step = step_list(slot, SPIT_LIST, &y, 0xBD7A);
    if (step == FRAME_LIST_ENDED) {
        WR8(OBJ->state[slot], 0x02);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->frame[slot]) != SPIT_FRAME) {
        return;
    }
    sound(SPIT_SOUND, slot, y, 0xBD8A);
    clear_slot(SPIT_SLOT, 0xBD8F);
    start_at_place(SPIT_KIND, slot, SPIT_SLOT, 0xBD94);
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[SPIT_SLOT], facing);
}

void abi_SpitWhileList12DC(void)
{
    SpitWhileList12DC(cpu.x);
}

/*
 * @routine 12DB:45F FlickerIn12DB
 * @run 70:B45F
 * WHAT IT DOES: Flickers in, showing more often as OBJ_WORK_E runs down; then hit-tested.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FlickerIn12DB(uint8_t slot)
{
    uint8_t y = 0, frame, sixteenth, shown;

    (void)step_list(slot, FLICKER_LIST, &y, 0xB46A);
    frame = RD8(OBJ->frame[slot]);
    if (frame != 0) {
        WR8(OBJ->work_g[slot], frame);
    }
    WR8(OBJ->frame[slot], 0);
    sixteenth = (uint8_t)(RD8(OBJ->work_e[slot]) >> 4);
    shown = (uint8_t)(RD8(OBJ->work_f[slot]) & 0x07);
    shown = (uint8_t)(shown & table_byte(FLICKER_MASKS, sixteenth));
    if (shown != 0) {
        frame = RD8(OBJ->work_g[slot]);
        WR8(OBJ->frame[slot], frame);
    }
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0x02);
    INC8(OBJ->state[slot]);
}

void abi_FlickerIn12DB(void)
{
    FlickerIn12DB(cpu.x);
}

/*
 * @routine 0CAD:066 SparkPop0CAD
 * @run 71:C066
 * WHAT IT DOES: A spark thrown at random, rising until its list ends.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void SparkPop0CAD(uint8_t slot)
{
    uint8_t y = 0, speed;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xC06E);
        speed = (uint8_t)((random_byte(0xC071) & 0x1F) - 0x10);
        WR8(OBJ->vx_hi[slot], speed);
        speed = (uint8_t)((random_byte(0xC07C) & 0x1F) - 0x10);
        WR8(OBJ->vy_hi[slot], speed);
        move(slot, 0xC087);
        WR8(OBJ->vy_hi[slot], 0xFE);
        WR8(OBJ->vy_lo[slot], 0);
        return;
    }
    if (step_list(slot, SPARK_LIST, &y, 0xC09B) == FRAME_LIST_ENDED) {
        ClearObject(slot);
        return;
    }
    (void)ApplyVelocityY(slot);                              /* a tail jump */
}

void abi_SparkPop0CAD(void)
{
    SparkPop0CAD(cpu.x);
}

/*
 * @routine 10CC:499 BurstRow10CC
 * @run 70:BC99
 * WHAT IT DOES: At step 2 shakes (raster stage 3) and starts six kind $2E objects; at the list's end substate 1.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void BurstRow10CC(uint8_t slot)
{
    uint8_t y = 0, part, facing;
    FrameStep step;

    step = step_list(slot, BURST_LIST, &y, 0xBCA4);
    if (step == FRAME_LIST_ENDED) {
        wr8(zRasterStage, 0);
        WR8(OBJ->substate[slot], 0x01);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->anim_step[slot]) != 0x02) {
        return;
    }
    wr8(zRasterStage, 0x03);
    for (part = BURST_FIRST; part < BURST_END; part++) {
        clear_slot(part, 0xBCB8);
        start_at_place(BURST_KIND, slot, part, 0xBCBD);
        facing = RD8(OBJ->facing_left[slot]);
        WR8(OBJ->facing_left[part], facing);
        sound(BURST_SOUND, slot, part, 0xBCC8);
    }
}

void abi_BurstRow10CC(void)
{
    BurstRow10CC(cpu.x);
}

/*
 * @routine 117E:45E ListByWorkIStomp117E
 * @run 71:CC5E
 * WHAT IT DOES: Runs the list OBJ_WORK_I picks, stomping (sound $1F) at two frames; at its end state 7 with a random wait.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ListByWorkIStomp117E(uint8_t slot)
{
    uint8_t index, value, frame, y;
    FrameStep step;
    Sum sum;

    index = (uint8_t)(RD8(OBJ->work_i[slot]) << 1);
    value = table_byte(STOMP_LISTS, index);
    WR8(ZP->temp10, value);
    value = table_byte(STOMP_LISTS + 1, index);
    WR8(ZP->temp11, value);
    y = index;
    jsr_push(0xCC70);
    step = StepObjectFrames(slot, &y);
    jsr_pop();
    if (step != FRAME_LIST_ENDED) {
        if (step != FRAME_CHANGED) {
            return;
        }
        frame = RD8(OBJ->frame[slot]);
        if (frame != STOMP_FRAME_A && frame != STOMP_FRAME_B) {
            return;
        }
        (void)SoundCommand(STOMP_SOUND, slot, y);            /* a tail jump */
        return;
    }
    if (RD8(OBJ->start_arg[slot]) != 0) {
        return;
    }
    WR8(OBJ->state[slot], 0x07);
    jsr_push(0xCC91);
    sum = PlayerDistanceSum(slot, false);                    /* C 0, from the list's end */
    jsr_pop();
    value = table_byte(STOMP_WAITS, (uint8_t)(sum.value & 0x03));
    WR8(OBJ->work_f[slot], value);
}

void abi_ListByWorkIStomp117E(void)
{
    ListByWorkIStomp117E(cpu.x);
}
