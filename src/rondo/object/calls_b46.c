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
#include "calls_b46.h"
#include "calls_lift_c.h"
#include "leaf_b.h"
#include "leaf_b3.h"
#include "leaf_b4.h"
#include "calls_b6.h"
#include "calls_b9.h"
#include "calls_b14.h"
#include "calls_b35.h"
#include "calls_b37.h"
#include "calls_b49.h"
#include "stage_loose_s_c.h"
#include "common_objects.h"

enum {
    STAGE4_SETUP = 0x9277,
    BELL_LIST = 0xB42C, ROPE_SLOT = 0x11,
    SLOPES = 0xB61B, PATH = 0xB6CF, PATH_END = 0x13, PATH_LOOP_A = 0x3DBD, PATH_LOOP_B = 0x3DBE,
    BOBS = 0xB94F, ON_RAFT_FOLLOW = 0xB96F, ON_ROLL_BEYOND = 0xB995,
    CHAIN_LIST = 0xC14B, CHAIN_END_LIST = 0xC150, CHAIN_SWING_LIST = 0xC16A,
    RAFT_PIECE_SLOT = 0x14
};

/* JSR to the resident set-up of stage 4's bank, with A 4 and X the object. */
static void stage4_set_up_shim(uint8_t slot)
{
    cpu.a = 0x04;
    abi_nz(cpu.a);
    cpu.x = slot;
    call_routine(0xB3AD, STAGE4_SETUP);
}

/* The JMP on to RollOnBeyond0EBB, which reads X (A the player's speed bytes). */
static void roll_on_beyond_shim(uint8_t slot, uint8_t moving)
{
    cpu.x = slot;
    cpu.a = moving;
    abi_nz(moving);
    run_routine(ON_ROLL_BEYOND);
}

/* The JMP on to RaftFollow0EBC, which reads X. */
static void raft_follow_shim(uint8_t slot)
{
    cpu.x = slot;
    run_routine(ON_RAFT_FOLLOW);
}

/* CallWhenLowAndDue0EBC's resident fall takes Y: JSR to it with Y. */
static void call_when_low_shim(uint8_t slot, uint8_t y, uint16_t ret)
{
    cpu.y = y;
    jsr_push(ret);
    CallWhenLowAndDue0EBC(slot);
    jsr_pop();
}

/* JSR to a push test: true when the push applies. y: Y at the call, left as the contact test leaves it. */
static bool push_test_shim(bool (*test)(uint8_t), uint8_t slot, uint8_t *y, uint16_t ret)
{
    bool pushed;

    cpu.y = *y;
    jsr_push(ret);
    pushed = test(slot);
    jsr_pop();
    *y = cpu.y;
    return pushed;
}

static void zero_pushes(void)
{
    wr8(zPushXLo, 0);
    wr8(zPushXHi, 0);
    wr8(zPushYLo, 0);
    wr8(zPushYHi, 0);
}

/* The negation of a scroll position into a push: 0 less the fraction, 0 less the low byte and the borrow. */
static void push_to_limit(uint16_t push_low, uint16_t push_high, uint16_t fraction, uint16_t low_byte)
{
    Sum low, high;

    low = sub_bytes(0, rd8(fraction), true);
    wr8(push_low, low.value);
    high = sub_bytes(0, rd8(low_byte), low.carry);
    wr8(push_high, high.value);
}

/* True when a push of zPushXLo-Hi or zPushYLo-Hi would take the scroll to its limit's screen. */
static bool push_reaches(uint16_t push_low, uint16_t push_high, uint16_t fraction, uint16_t low_byte,
                         uint16_t screen, uint16_t limit)
{
    uint8_t value;
    Sum low, high, top;

    value = rd8(push_low);
    low = add_bytes(value, rd8(fraction), false);
    WR8(ZP->temp00, low.value);
    value = rd8(push_high);
    high = add_bytes(value, rd8(low_byte), low.carry);
    WR8(ZP->temp01, high.value);
    top = add_bytes(0, rd8(screen), high.carry);
    return top.value == rd8(limit);
}

/* StartDebrisBurst: A 0, X the object, Y kept. */
static void debris_burst_shim(uint8_t slot, uint8_t y)
{
    cpu.a = 0;
    cpu.x = slot;
    cpu.y = y;
    call_routine(0xB4A8, 0xA90B);
}

/* BellEndAfter0EBB from its scroll test on: the player near the bell's end of the stage. */
static bool bell_end_test(void)
{
    if (rd8(ScrollXLo) >= 0x10) {
        return false;
    }
    if (rd8(zGameSubMode) == 0x04) {
        return true;
    }
    if ((uint8_t)(RD8(OBJ->y_lo[0]) - 1) == 0) {
        return true;
    }
    return RD8(OBJ->y_hi[0]) != 0;
}

/* DebrisBelow0EBB's end: the Y speed, substate and OBJ_WORK_K cleared. */
static void end_debris(uint8_t slot)
{
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->substate[slot], 0);
    WR8(OBJ->work_k[slot], 0);
}

/* DebrisBelow0EBB from its read of the Y low on (JMP DebrisBelow0EBB+5). y reaches the sound and the burst. */
static void debris_from_here(uint8_t slot, uint8_t y)
{
    uint8_t height;

    height = RD8(OBJ->y_lo[slot]);
    push8(height);
    WR8(OBJ->y_lo[slot], (uint8_t)(height + 0x08));
    sound(0x23, slot, y, 0xB4A4);
    debris_burst_shim(slot, y);
    height = pull8();
    WR8(OBJ->y_lo[slot], height);
    end_debris(slot);
}

/* The plank's index on, once the path's word for it is passed: by the object's place on screen. */
static void spawn_and_set_up(uint8_t slot, uint16_t ret_spawn, uint16_t ret_path)
{
    if (RD8(OBJ->substate[slot]) == 0) {
        jsr_push(ret_spawn);
        (void)SpawnScattered0EBB(slot);
        jsr_pop();
    }
    jsr_push(ret_path);
    PathSetUp0EBB(slot);
    jsr_pop();
}

/* JSR SpawnScattered0EBB while the bell has not dropped. */
static uint8_t spawn_scattered(uint8_t slot, uint16_t ret)
{
    uint8_t y;

    jsr_push(ret);
    y = SpawnScattered0EBB(slot);
    jsr_pop();
    return y;
}

static void bell_step(uint8_t slot, uint16_t ret_list, uint16_t ret_hang)
{
    uint8_t y = 0;

    (void)step_list(slot, BELL_LIST, &y, ret_list);
    jsr_push(ret_hang);
    HangByRope0EBC(slot);                               /* leaves Y $11 */
    jsr_pop();
}

static void note_and_place(uint8_t slot, uint16_t ret_note, uint16_t ret_place)
{
    bool carry;

    jsr_push(ret_note);
    carry = NotePlaceAbovePrevious0EBC(slot);
    jsr_pop();
    jsr_push(ret_place);
    PlaceByOffsets0EBC(slot, carry);
    jsr_pop();
}

static bool sum_x(uint8_t slot, uint16_t ret)
{
    bool carry;

    jsr_push(ret);
    carry = SumXVelocity0EBC(slot);
    jsr_pop();
    return carry;
}

/* The list at $C14B and OBJ_WORK_N 16 (the end of StartChainAfter0EBC, from +$13). */
static void list_then_16(uint8_t slot)
{
    uint8_t y = 0;

    (void)step_list(slot, CHAIN_LIST, &y, 0xBE6D);
    WR8(OBJ->work_n[slot], 0x10);
}

/* State 3 to the left (ChainWait0EBC from +$22). */
static void chain_go(uint8_t slot)
{
    WR8(OBJ->state[slot], 0x03);
    WR8(OBJ->vx_lo[slot], 0x80);
    WR8(OBJ->vx_hi[slot], 0x00);
    restart_animation(slot);
}

/*
 * @routine 0EBB:783 AboveAll0EBB
 * @run 70:B783
 * @stop B788
 * WHAT IT DOES: zTemp11 $FF.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: nothing. Exit: no caller reads a register after it.
 */
void AboveAll0EBB(void)
{
    WR8(ZP->temp11, 0xFF);
}

void abi_AboveAll0EBB(void)
{
    AboveAll0EBB();
}

/*
 * @routine 0EBC:011 HalveAbove0EBB
 * @run 70:B811
 * @stop B824
 * WHAT IT DOES: zTemp11 $FF; unless the step after entry Y is 4, halves the word with a 1 above.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Y the path index. Exit: Y 2 on.
 */
uint8_t HalveAbove0EBB(uint8_t y)
{
    bool carry;

    WR8(ZP->temp11, 0xFF);
    y = (uint8_t)(y + 2);
    if (table_byte(SLOPES + 1, y) == 0x04) {
        return y;
    }
    carry = ROR8(ZP->temp11, true);
    (void)ROR8(ZP->temp10, carry);
    return y;
}

void abi_HalveAbove0EBB(void)
{
    cpu.y = HalveAbove0EBB(cpu.y);
}

/*
 * @routine 0EBB:788 PlankHeight0EBB
 * @run 70:B788
 * @stop B811
 * WHAT IT DOES: The height in zTemp10-zTemp11 of the bell rope under A's place, by slot $11's plank and the level's path.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: A the offset. Exit: no caller reads a register after it.
 */
void PlankHeight0EBB(uint8_t offset)
{
    uint8_t value, index;
    Sum low, high;
    bool carry;

    WR8(ZP->temp10, offset);
    low = add_bytes(offset, rd8(ScrollXLo), false);
    WR8(ZP->temp00, low.value);
    high = add_bytes(0xFF, rd8(ScrollXHiScreen), low.carry);
    WR8(ZP->temp01, high.value);
    value = RD8(OBJ->x_lo[ROPE_SLOT]);
    low = sub_bytes(value, 0x70, true);
    WR8(ZP->temp08, low.value);
    value = RD8(OBJ->x_hi[ROPE_SLOT]);
    high = sub_bytes(value, 0x00, low.carry);
    WR8(ZP->temp09, high.value);
    value = RD8(ZP->temp00);
    low = add_bytes(value, RD8(ZP->temp08), false);
    WR8(ZP->temp00, low.value);
    value = RD8(ZP->temp01);
    high = add_bytes(value, RD8(ZP->temp09), low.carry);
    WR8(ZP->temp01, high.value);
    if (rd8(ScrollXHiScreen) == 0x03 && rd8(ScrollXLo) < 0x80) {
        AboveAll0EBB();
        return;
    }
    index = (uint8_t)((uint8_t)(RD8(OBJ->work_i[ROPE_SLOT]) - 1) << 1);
    value = RD8(ZP->temp01);
    {
        uint8_t path = table_byte(PATH + 1, index);

        if (value >= path) {
            if (value != path) {
                (void)HalveAbove0EBB(index);            /* a branch there */
                return;
            }
            value = RD8(ZP->temp00);
            if (value >= table_byte(PATH, index)) {
                (void)HalveAbove0EBB(index);
                return;
            }
        }
    }
    value = table_byte(PATH, index);
    low = sub_bytes(value, RD8(ZP->temp00), true);
    WR8(ZP->temp02, low.value);
    value = table_byte(PATH + 1, index);
    high = sub_bytes(value, RD8(ZP->temp01), low.carry);
    WR8(ZP->temp03, high.value);
    carry = LSR8(ZP->temp03);
    (void)ROR8(ZP->temp02, carry);
    jsr_push(0xB7EE);
    index = HalveAbove0EBB(index);
    jsr_pop();
    if (table_byte(SLOPES + 1, index) != 0x04) {
        value = RD8(ZP->temp10);
        low = sub_bytes(value, RD8(ZP->temp02), true);
        WR8(ZP->temp10, low.value);
        value = RD8(ZP->temp11);
        high = sub_bytes(value, RD8(ZP->temp03), low.carry);
        WR8(ZP->temp11, high.value);
        return;
    }
    value = RD8(ZP->temp10);
    low = add_bytes(value, RD8(ZP->temp02), false);
    WR8(ZP->temp10, low.value);
    value = RD8(ZP->temp11);
    high = add_bytes(value, RD8(ZP->temp03), low.carry);
    WR8(ZP->temp11, high.value);
}

void abi_PlankHeight0EBB(void)
{
    PlankHeight0EBB(cpu.a);
}

/*
 * @routine 0EBB:56A BellEndBelow0EBB
 * @run 70:B56A
 * @stop B574
 * WHAT IT DOES: Carry set where the bell may end, unless it or the object two slots before is busy.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: C at the end.
 */
bool BellEndBelow0EBB(uint8_t slot)
{
    uint8_t value;

    value = RD8(OBJ->substate[slot]);
    value |= RD8_IDX((uint16_t)(COL(OBJ->substate) - 2), slot);
    if (value != 0) {
        return false;
    }
    return bell_end_test();
}

void abi_BellEndBelow0EBB(void)
{
    abi_flag(P_C, BellEndBelow0EBB(cpu.x));
}

/*
 * @routine 0EBB:574 BellEndAfter0EBB
 * @run 70:B574
 * @stop B598
 * WHAT IT DOES: Carry set when the screen is at the bell's end (scroll under $10, in sub-mode 4 or the player at Y 1), unless it or the object two after is busy.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: C at the end.
 */
bool BellEndAfter0EBB(uint8_t slot)
{
    uint8_t value;

    value = RD8(OBJ->substate[slot]);
    value |= RD8_IDX((uint16_t)(COL(OBJ->substate) + 2), slot);
    if (value != 0) {
        return false;
    }
    return bell_end_test();
}

void abi_BellEndAfter0EBB(void)
{
    abi_flag(P_C, BellEndAfter0EBB(cpu.x));
}

/*
 * @routine 0EBB:4B9 CarryPlayerY0EBB
 * @run 70:B4B9
 * @stop B4D3
 * WHAT IT DOES: While bit 0 of OBJ_WORK_D, moves the player down with the object.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void CarryPlayerY0EBB(uint8_t slot)
{
    uint8_t value;
    Sum low, high;

    if ((RD8(OBJ->work_d[slot]) & 0x01) == 0) {
        return;
    }
    value = RD8(OBJ->vy_lo[slot]);
    low = add_bytes(value, RD8(OBJ->y_frac[0]), false);
    WR8(OBJ->y_frac[0], low.value);
    value = RD8(OBJ->vy_hi[slot]);
    high = add_bytes(value, RD8(OBJ->y_lo[0]), low.carry);
    WR8(OBJ->y_lo[0], high.value);
}

void abi_CarryPlayerY0EBB(void)
{
    CarryPlayerY0EBB(cpu.x);
}

/*
 * @routine 0EBB:4D3 BounceUp0EBB
 * @run 70:B4D3
 * @stop B4E3
 * WHAT IT DOES: Substate 1 with Y speed -3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void BounceUp0EBB(uint8_t slot)
{
    WR8(OBJ->substate[slot], 0x01);
    WR8(OBJ->vy_lo[slot], 0x00);
    WR8(OBJ->vy_hi[slot], 0xFD);
}

void abi_BounceUp0EBB(void)
{
    BounceUp0EBB(cpu.x);
}

/*
 * @routine 0EBB:4E3 UnpushThenMoveX0EBB
 * @run 70:B4E3
 * @stop B4EE
 * WHAT IT DOES: Clears the player's pushes and moves along X.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void UnpushThenMoveX0EBB(uint8_t slot)
{
    zero_pushes();
    (void)ApplyVelocityX(slot);
}

void abi_UnpushThenMoveX0EBB(void)
{
    UnpushThenMoveX0EBB(cpu.x);
}

/*
 * @routine 0EBB:4EE StopPush0EBB
 * @run 70:B4EE
 * @stop B4FB
 * WHAT IT DOES: Stops the object and the push; bit 4 of zPlayerPush off.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void StopPush0EBB(uint8_t slot)
{
    RMW8(ZP->player_push, v, v & 0xEF);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    wr8(zPushXLo, 0);
    wr8(zPushXHi, 0);
}

void abi_StopPush0EBB(void)
{
    StopPush0EBB(cpu.x);
}

/*
 * @routine 0EBB:4FB RollTowardEnd0EBB
 * @run 70:B4FB
 * @stop B533
 * WHAT IT DOES: Rolls on with the player's push; stops at the end.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void RollTowardEnd0EBB(uint8_t slot)
{
    uint8_t moving;
    bool at_end;

    if (rd8(ScrollXHiScreen) == rd8(ScrollXMaxHi)) {
        StopPush0EBB(slot);
        return;
    }
    WR8(OBJ->vx_lo[slot], 0x00);
    WR8(OBJ->vx_hi[slot], 0x04);
    jsr_push(0xB510);
    at_end = BellEndAfter0EBB(slot);
    jsr_pop();
    if (at_end) {
        UnpushThenMoveX0EBB(slot);
        return;
    }
    if (RD8(OBJ->x_lo[slot]) >= 0x70) {
        PushBackAtEnd0EBB(slot);
        return;
    }
    WR8(OBJ->vx_lo[slot], 0xE0);
    WR8(OBJ->vx_hi[slot], 0x00);
    moving = RD8(OBJ->vx_lo[0]);
    moving |= RD8(OBJ->vx_hi[0]);
    if (moving != 0) {
        roll_on_beyond_shim(slot, moving);
        return;
    }
    RMW8(ZP->player_push, v, v | 0x10);
    move_x(slot, 0xB533);
    PushBySpeed0EBB(slot);                              /* it falls into it */
}

void abi_RollTowardEnd0EBB(void)
{
    RollTowardEnd0EBB(cpu.x);
}

/*
 * @routine 0EBB:540 PushBackAtEnd0EBB
 * @run 70:B540
 * @stop B56A
 * WHAT IT DOES: Pushes with the object's speed but never past the level's end.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void PushBackAtEnd0EBB(uint8_t slot)
{
    RMW8(ZP->player_push, v, v & 0xEF);
    jsr_push(0xB544);
    PushBySpeed0EBB(slot);
    jsr_pop();
    if (!push_reaches(zPushXLo, zPushXHi, ScrollXFrac, ScrollXLo, ScrollXHiScreen, ScrollXMaxHi)) {
        return;
    }
    push_to_limit(zPushXLo, zPushXHi, ScrollXFrac, ScrollXLo);
}

void abi_PushBackAtEnd0EBB(void)
{
    PushBackAtEnd0EBB(cpu.x);
}

/*
 * @routine 0EBB:598 SlopeStep0EBB
 * @run 70:B598
 * @stop B5C0
 * WHAT IT DOES: Moves the object down the plank's slope with no push.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void SlopeStep0EBB(uint8_t slot)
{
    uint8_t index, step;
    Sum low, middle, high;

    index = (uint8_t)(RD8(OBJ->work_i[slot]) << 1);
    step = table_byte(SLOPES, index);
    low = add_bytes(step, RD8(OBJ->y_frac[slot]), false);
    WR8(OBJ->y_frac[slot], low.value);
    step = table_byte(SLOPES + 1, index);
    middle = add_bytes(step, RD8(OBJ->y_lo[slot]), low.carry);
    WR8(OBJ->y_lo[slot], middle.value);
    high = add_bytes(0, RD8(OBJ->y_hi[slot]), middle.carry);
    WR8(OBJ->y_hi[slot], high.value);
    zero_pushes();
}

void abi_SlopeStep0EBB(void)
{
    SlopeStep0EBB(cpu.x);
}

/*
 * @routine 0EBB:5C0 FollowSlope0EBB
 * @run 70:B5C0
 * @stop B61B
 * WHAT IT DOES: Pushes the screen down the plank's slope, never past its end; at the last plank the object falls.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FollowSlope0EBB(uint8_t slot)
{
    uint8_t index, value;
    bool at_end;

    if ((rd8(zPlayerPush) & 0x04) != 0) {
        return;
    }
    if (rd8(ScrollYHiScreen) != rd8(ScrollYMaxHi) && RD8(OBJ->work_i[slot]) != PATH_END) {
        jsr_push(0xB5D7);
        at_end = BellEndAfter0EBB(slot);
        jsr_pop();
        if (at_end) {
            SlopeStep0EBB(slot);
            return;
        }
        index = (uint8_t)(RD8(OBJ->work_i[slot]) << 1);
        value = table_byte(SLOPES, index);
        wr8(zPushYLo, value);
        value = table_byte(SLOPES + 1, index);
        wr8(zPushYHi, value);
        if (!push_reaches(zPushYLo, zPushYHi, ScrollYFrac, ScrollYLo, ScrollYHiScreen, ScrollYMaxHi)) {
            return;
        }
        push_to_limit(zPushYLo, zPushYHi, ScrollYFrac, ScrollYLo);
        return;
    }
    WR8(OBJ->vy_lo[slot], 0x80);
    WR8(OBJ->vy_hi[slot], 0x03);
    (void)ApplyVelocityY(slot);
}

void abi_FollowSlope0EBB(void)
{
    FollowSlope0EBB(cpu.x);
}

/*
 * @routine 0EBB:643 NextPlankOnScreen0EBB
 * @run 70:B643
 * @stop B68F
 * WHAT IT DOES: Steps to the next plank by the object's level place.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void NextPlankOnScreen0EBB(uint8_t slot)
{
    uint8_t value, index, path;
    Sum low, high;

    if (RD8(OBJ->work_i[slot]) == 0) {
        if (RD8(OBJ->x_lo[slot]) >= 0x70) {
            INC8(OBJ->work_i[slot]);
        }
        return;
    }
    if (RD8(OBJ->work_i[slot]) == PATH_END) {
        return;
    }
    spawn_and_set_up(slot, 0xB662, 0xB665);
    value = (uint8_t)(RD8(OBJ->x_lo[slot]) - 0x70);
    low = add_bytes(value, rd8(ScrollXLo), false);
    WR8(ZP->temp00, low.value);
    high = add_bytes(rd8(ScrollXHiScreen), 0x00, low.carry);
    WR8(ZP->temp01, high.value);
    index = (uint8_t)(RD8(OBJ->work_i[slot]) << 1);
    path = table_byte(PATH + 1, index);
    if (path != RD8(ZP->temp01)) {
        return;
    }
    value = RD8(ZP->temp00);
    if (value >= table_byte(PATH, index)) {
        INC8(OBJ->work_i[slot]);
    }
}

void abi_NextPlankOnScreen0EBB(void)
{
    NextPlankOnScreen0EBB(cpu.x);
}

/*
 * @routine 0EBB:68F NextPlankByScroll0EBB
 * @run 70:B68F
 * @stop B6CF
 * WHAT IT DOES: Steps to the next plank as the scroll passes the path's places.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void NextPlankByScroll0EBB(uint8_t slot)
{
    uint8_t index, value;
    bool at_end;

    jsr_push(0xB692);
    at_end = BellEndAfter0EBB(slot);
    jsr_pop();
    if (at_end) {
        NextPlankOnScreen0EBB(slot);
        return;
    }
    if (RD8(OBJ->work_i[slot]) == 0) {
        if (RD8(OBJ->x_lo[slot]) >= 0x70) {
            INC8(OBJ->work_i[slot]);
        }
        return;
    }
    if (RD8(OBJ->work_i[slot]) == PATH_END) {
        return;
    }
    spawn_and_set_up(slot, 0xB6B3, 0xB6B6);
    index = (uint8_t)(RD8(OBJ->work_i[slot]) << 1);
    value = table_byte(PATH + 1, index);
    if (value != rd8(ScrollXHiScreen)) {
        return;
    }
    value = rd8(ScrollXLo);
    if (value >= table_byte(PATH, index)) {
        INC8(OBJ->work_i[slot]);
    }
}

void abi_NextPlankByScroll0EBB(void)
{
    NextPlankByScroll0EBB(cpu.x);
}

/*
 * @routine 0EBB:6F7 PathSetUp0EBB
 * @run 70:B6F7
 * @stop B728
 * WHAT IT DOES: At screen 13 loops the path back to screen 3, twice; after that sets $3DBD-$3DBE.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void PathSetUp0EBB(uint8_t slot)
{
    if (RD8(OBJ->work_j[slot]) >= 0x02) {
        wr8(PATH_LOOP_A, 0x23);
        wr8(PATH_LOOP_B, 0x24);
        return;
    }
    if (rd8(ScrollXHiScreen) != 0x0D) {
        return;
    }
    wr8(ScrollXHiScreen, 0x03);
    wr8(ScrollYHiScreen, 0x03);
    wr8(LevelStreamLo, 0x9E);
    wr8(LevelStreamHi, 0xBB);
    INC8(OBJ->work_j[slot]);
}

void abi_PathSetUp0EBB(void)
{
    PathSetUp0EBB(cpu.x);
}

/*
 * @routine 0EBB:172 StruckDoor0EBB
 * @run 70:B172
 * @stop B19D
 * WHAT IT DOES: A struck door, when not held and the player is ready: the route in zField8C, sub-step 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void StruckDoor0EBB(uint8_t slot)
{
    uint8_t open, hit, value;

    open = (uint8_t)(rd8(StageDoorHeld) ^ 0x01);
    if ((open & rd8(PlayerDoorReady)) == 0) {
        return;
    }
    hit = RD8(OBJ->hit_taken[slot]);
    if (hit == 0 || hit >= 0x03) {
        return;
    }
    value = (uint8_t)(RD8(OBJ->start_arg[slot]) & 0x0F);
    WR8(ZP->field8c, (uint8_t)(value + 1));
    WR8(ZP->sub_step, 0x03);
    INC8(OBJ->state[slot]);
    WR8(OBJ->work_e[slot], 0);
    WR8(OBJ->work_d[slot], 0x04);
}

void abi_StruckDoor0EBB(void)
{
    StruckDoor0EBB(cpu.x);
}

/*
 * @routine 0EBB:1C6 RouteAfterDoor0EBB
 * @run 70:B1C6
 * @stop B1EA
 * WHAT IT DOES: Once the route is not set: counts, and for a character with bit 2 of ProgressCharacter takes the other route.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void RouteAfterDoor0EBB(uint8_t slot)
{
    uint8_t value;

    if ((RD8(ZP->field8c) & 0x80) != 0) {
        return;
    }
    INC8(OBJ->state[slot]);
    WR8(OBJ->work_d[slot], 0x04);
    if ((rd8(ProgressCharacter) & 0x04) != 0) {
        value = RD8(OBJ->start_arg[slot]);
        WR8(OBJ->start_arg[slot], (uint8_t)((value & 0x0F) | 0xA0));
    }
    value = RD8(OBJ->start_arg[slot]);
    WR8(ZP->field8c, (uint8_t)(value + 1));
}

void abi_RouteAfterDoor0EBB(void)
{
    RouteAfterDoor0EBB(cpu.x);
}

/*
 * @routine 0EBB:3A2 LoadWithStage4Setup0EBB
 * @run 70:B3A2
 * @stop B3CD
 * WHAT IT DOES: Runs $9277 as in stage 4's number, loads; without bit 1 of $D5 cleared, else drops with the player facing by bit 0.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadWithStage4Setup0EBB(uint8_t slot)
{
    uint8_t value;

    push8(slot);                                        /* PHX, then field82 around the bank's set-up */
    value = RD8(ZP->field82);
    push8(value);
    WR8(ZP->field82, 0x04);
    stage4_set_up_shim(slot);
    value = pull8();
    WR8(ZP->field82, value);
    slot = pull8();
    load_record(slot, 0xB3B4);
    if ((rd8(zRaftRider) & 0x02) == 0) {
        ClearObject(slot);
        return;
    }
    value = (uint8_t)(rd8(zRaftRider) & 0x01);
    WR8(OBJ->facing_left[0], value);
    WR8(OBJ->vy_hi[slot], 0x03);
    WR8(OBJ->vy_hi[0], 0x03);
}

void abi_LoadWithStage4Setup0EBB(void)
{
    LoadWithStage4Setup0EBB(cpu.x);
}

/*
 * @routine 0EBB:3FC RunBell0EBB
 * @run 70:B3FC
 * @stop B42C
 * WHAT IT DOES: While on screen: barrels, the rope list, the push, the ride, the roll, the planks and the slope.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y (it reaches the debris sound). Exit: no caller reads a register after it.
 */
void RunBell0EBB(uint8_t slot, uint8_t y)
{
    bool pushed;

    if (RD8(OBJ->y_hi[slot]) != 0 && RD8(OBJ->y_lo[slot]) >= 0x40) {
        return;
    }
    jsr_push(0xB40B);
    y = ThrowBarrels0EBC(slot, y);
    jsr_pop();
    (void)step_list(slot, BELL_LIST, &y, 0xB416);
    pushed = push_test_shim(PushOnWhenHit0EBC, slot, &y, 0xB419);
    (void)ROL8(OBJ->work_d[slot], pushed);
    jsr_push(0xB41F);
    RideBell0EBB(slot, y);
    jsr_pop();
    jsr_push(0xB422);
    LoopFlagBit00EBC_18C(slot);
    jsr_pop();
    jsr_push(0xB425);
    RollTowardEnd0EBB(slot);
    jsr_pop();
    jsr_push(0xB428);
    NextPlankByScroll0EBB(slot);
    jsr_pop();
    jsr_push(0xB42B);
    FollowSlope0EBB(slot);
    jsr_pop();
}

void abi_RunBell0EBB(void)
{
    RunBell0EBB(cpu.x, cpu.y);
}

/*
 * @routine 0EBB:433 RideBell0EBB
 * @run 70:B433
 * @stop B490
 * WHAT IT DOES: On the planks: nudges or bounces; falling, lands with debris on the rope's height.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y (it reaches the debris sound). Exit: no caller reads a register after it.
 */
void RideBell0EBB(uint8_t slot, uint8_t y)
{
    uint8_t place, across, height;
    Sum low, high;
    bool carry;

    if (RD8(OBJ->substate[slot]) == 0) {
        if (rd8(ScrollYHiScreen) == rd8(ScrollYMaxHi)) {
            return;
        }
        if (RD8(OBJ->work_i[slot]) == PATH_END) {
            return;
        }
        if (RD8(OBJ->work_k[slot]) != 0) {
            BounceUp0EBB(slot);
            return;
        }
        jsr_push(0xB452);
        (void)NudgeByWave0EBC(slot, y);
        jsr_pop();
        return;
    }
    WR8(OBJ->frame[slot], 0x04);
    move_y(slot, 0xB45B);
    gravity(slot, 0xB45E);
    if ((RD8(OBJ->vy_hi[slot]) & 0x80) == 0) {
        WR8(ZP->temp00, 0x9A);
        place = RD8(OBJ->x_lo[slot]);
        WR8(ZP->temp01, (uint8_t)(place - 0x70));
        across = RD8(OBJ->x_hi[slot]);                  /* kept in A from here */
        WR8(ZP->temp02, across);
        carry = LSR8(ZP->temp02);
        (void)ROR8(ZP->temp01, carry);
        low = add_bytes(across, RD8(ZP->temp00), false);
        WR8(ZP->temp01, low.value);
        high = add_bytes(0, RD8(ZP->temp02), low.carry);
        if (high.value != 0) {
            DebrisBelow0EBB(slot, y);
            return;
        }
        height = RD8(OBJ->y_lo[slot]);
        if (height >= RD8(ZP->temp01)) {
            DebrisBelow0EBB(slot, y);
            return;
        }
    }
    jsr_push(0xB48F);
    CarryPlayerY0EBB(slot);
    jsr_pop();
}

void abi_RideBell0EBB(void)
{
    RideBell0EBB(cpu.x, cpu.y);
}

/*
 * @routine 0EBC:12C NudgeByWave0EBC
 * @run 70:B92C
 * @stop B94F
 * WHAT IT DOES: Every eighth frame bobs by the next of sixteen steps.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y. Exit: Y the step index when it moved, else kept.
 */
uint8_t NudgeByWave0EBC(uint8_t slot, uint8_t y)
{
    uint8_t index, value;
    Sum low, high;

    if ((RD8(ZP->wave_counter) & 0x07) != 0) {
        return y;
    }
    index = (uint8_t)((RD8(OBJ->work_h[slot]) & 0x0F) << 1);
    value = table_byte(BOBS, index);
    low = add_bytes(value, RD8(OBJ->y_lo[slot]), false);
    WR8(OBJ->y_lo[slot], low.value);
    value = table_byte(BOBS + 1, index);
    high = add_bytes(value, RD8(OBJ->y_hi[slot]), low.carry);
    WR8(OBJ->y_hi[slot], high.value);
    INC8(OBJ->work_h[slot]);
    return index;
}

void abi_NudgeByWave0EBC(void)
{
    cpu.y = NudgeByWave0EBC(cpu.x, cpu.y);
}

/*
 * @routine 0EBC:691 PlaceByOffsets0EBC
 * @run 70:BE91
 * @stop BEB7
 * WHAT IT DOES: The place from its anchor (OBJ_WORK_D-G) and offsets (OBJ_WORK_I-J, L-M).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, C (added into the first byte). Exit: no caller reads a register after it.
 */
void PlaceByOffsets0EBC(uint8_t slot, bool carry)
{
    uint8_t value;
    Sum low, high;

    value = RD8(OBJ->work_d[slot]);
    low = add_bytes(value, RD8(OBJ->work_i[slot]), carry);
    WR8(OBJ->y_lo[slot], low.value);
    value = RD8(OBJ->work_e[slot]);
    high = add_bytes(value, RD8(OBJ->work_j[slot]), low.carry);
    WR8(OBJ->y_hi[slot], high.value);
    value = RD8(OBJ->work_f[slot]);
    low = add_bytes(value, RD8(OBJ->work_l[slot]), false);
    WR8(OBJ->x_lo[slot], low.value);
    value = RD8(OBJ->work_g[slot]);
    high = add_bytes(value, RD8(OBJ->work_m[slot]), low.carry);
    WR8(OBJ->x_hi[slot], high.value);
}

void abi_PlaceByOffsets0EBC(void)
{
    PlaceByOffsets0EBC(cpu.x, (cpu.p & P_C) != 0);
}

/*
 * @routine 0EBC:3BB StartBellAbove0EBC
 * @run 70:BBBB
 * @stop BBE2
 * WHAT IT DOES: Starts left of the screen with a kind $35 in slot $14, then HangByRope0EBC.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: Y $11.
 */
void StartBellAbove0EBC(uint8_t slot)
{
    uint8_t y = 0;

    load_record(slot, 0xBBBE);
    WR8(OBJ->sprite_set[slot], 0x06);
    (void)step_list(slot, BELL_LIST, &y, 0xBBCE);
    WR8(OBJ->x_hi[slot], 0xFF);
    WR8(OBJ->x_lo[slot], 0xF0);
    clear_slot(RAFT_PIECE_SLOT, 0xBBDD);
    start_at_place(0x35, slot, RAFT_PIECE_SLOT, 0xBBE2);
    HangByRope0EBC(slot);                               /* it falls into it */
}

void abi_StartBellAbove0EBC(void)
{
    StartBellAbove0EBC(cpu.x);
}

/*
 * @routine 0EBC:3E2 HangByRope0EBC
 * @run 70:BBE2
 * @stop BC41
 * WHAT IT DOES: Placed OBJ_WORK_D from slot $11 at the rope's height; short of the end it drops.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: Y $11.
 */
void HangByRope0EBC(uint8_t slot)
{
    uint8_t value, side;
    Sum low, high;
    bool below;

    value = RD8(OBJ->work_d[slot]);
    jsr_push(0xBBE8);
    PlankHeight0EBB(value);
    jsr_pop();
    jsr_push(0xBBED);
    below = BellEndBelow0EBB(slot);
    jsr_pop();
    if (!below) {
        if (RD8(OBJ->x_hi[slot]) == 0 && RD8(OBJ->x_lo[slot]) >= 0x68) {
            WR8(OBJ->vy_hi[slot], 0x04);
            (void)ApplyVelocityY(slot);
            return;
        }
        value = RD8(ZP->temp10);
        low = add_bytes(value, 0x9A, false);
    } else {
        value = RD8(ZP->temp10);
        low = add_bytes(value, RD8(OBJ->y_lo[ROPE_SLOT]), false);
    }
    WR8(OBJ->y_lo[slot], low.value);
    value = RD8(ZP->temp11);
    high = add_bytes(value, RD8(OBJ->y_hi[ROPE_SLOT]), low.carry);
    WR8(OBJ->y_hi[slot], high.value);
    WR8(ZP->temp00, 0);
    side = RD8(OBJ->work_d[slot]);
    if ((side & 0x80) != 0) {
        DEC8(ZP->temp00);
    }
    low = add_bytes(side, RD8(OBJ->x_lo[ROPE_SLOT]), false);
    WR8(OBJ->x_lo[slot], low.value);
    value = RD8(ZP->temp00);
    high = add_bytes(value, RD8(OBJ->x_hi[ROPE_SLOT]), low.carry);
    WR8(OBJ->x_hi[slot], high.value);
}

void abi_HangByRope0EBC(void)
{
    HangByRope0EBC(cpu.x);
}

/*
 * @routine 0EBC:441 BellRiseTo0EBC
 * @run 70:BC41
 * @stop BC6D
 * WHAT IT DOES: Moves OBJ_WORK_D to $C0 a dot every other frame, then the state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void BellRiseTo0EBC(uint8_t slot)
{
    bell_step(slot, 0xBC4C, 0xBC4E);
    jsr_push(0xBC51);
    DropOrNudge0EBC(slot, ROPE_SLOT);
    jsr_pop();
    if (RD8(OBJ->substate[slot]) == 0) {
        (void)spawn_scattered(slot, 0xBC59);
    }
    if (RD8(OBJ->work_d[slot]) != 0xC0) {
        if ((RD8(ZP->wave_counter) & 0x01) == 0) {
            INC8(OBJ->work_d[slot]);
        }
        return;
    }
    INC8(OBJ->state[slot]);
}

void abi_BellRiseTo0EBC(void)
{
    BellRiseTo0EBC(cpu.x);
}

/*
 * @routine 0EBC:46D SwingingBell0EBC
 * @run 70:BC6D
 * @stop BCD1
 * WHAT IT DOES: Swings as a platform, carrying the player, until slot $11 reaches the last plank.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void SwingingBell0EBC(uint8_t slot)
{
    uint8_t y, value, old;
    bool pushed;
    Sum sum;

    bell_step(slot, 0xBC78, 0xBC7B);
    jsr_push(0xBC7E);
    y = DropOrNudge0EBC(slot, ROPE_SLOT);
    jsr_pop();
    if (RD8(OBJ->substate[slot]) == 0) {
        y = spawn_scattered(slot, 0xBC86);
    }
    pushed = push_test_shim(PushOffWhenHit0EBC, slot, &y, 0xBC89);
    (void)ROL8(OBJ->work_o[slot], pushed);
    if (RD8(OBJ->work_i[ROPE_SLOT]) == PATH_END) {
        INC8(OBJ->state[slot]);
        return;
    }
    WR8(ZP->temp00, 0x00);
    WR8(ZP->temp01, 0x0C);
    scale_by(ScaleBySine, RD8(OBJ->work_e[slot]), 0xBCA3);
    old = RD8(OBJ->work_d[slot]);
    WR8(ZP->temp00, old);
    value = rd8(zProduct2);
    WR8(OBJ->work_d[slot], (uint8_t)(value + 0xC0));
    if ((RD8(OBJ->work_o[slot]) & 0x01) != 0) {
        value = RD8(OBJ->work_d[slot]);
        value = (uint8_t)(value - RD8(ZP->temp00));
        sum = add_bytes(value, RD8(OBJ->x_lo[0]), false);
        WR8(OBJ->x_lo[0], sum.value);
    }
    value = RD8(OBJ->work_e[slot]);
    WR8(OBJ->work_e[slot], (uint8_t)(value + 0x02));
}

void abi_SwingingBell0EBC(void)
{
    SwingingBell0EBC(cpu.x);
}

/*
 * @routine 0EBC:4D1 DropOrNudge0EBC
 * @run 70:BCD1
 * @stop BD41
 * WHAT IT DOES: Nudged, or on the planks bounced up and falling back onto its place (on to $B495).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y (it reaches the debris sound). Exit: Y the step index when it nudged, else kept.
 */
uint8_t DropOrNudge0EBC(uint8_t slot, uint8_t y)
{
    uint8_t value;
    Sum low, middle, high, unused;

    if (RD8(OBJ->substate[slot]) == 0) {
        if (RD8(OBJ->work_k[slot]) != 0) {
            WR8(OBJ->work_l[slot], 0);
            WR8(OBJ->work_m[slot], 0);
            WR8(OBJ->work_n[slot], 0);
            BounceUp0EBB(slot);
            return y;
        }
        return NudgeByWave0EBC(slot, y);
    }
    WR8(OBJ->frame[slot], 0x04);
    WR8(ZP->temp00, 0);
    if ((RD8(OBJ->vy_hi[slot]) & 0x80) != 0) {
        DEC8(ZP->temp00);
    }
    value = RD8(OBJ->work_l[slot]);
    low = add_bytes(value, RD8(OBJ->vy_lo[slot]), false);
    WR8(OBJ->work_l[slot], low.value);
    value = RD8(OBJ->work_m[slot]);
    middle = add_bytes(value, RD8(OBJ->vy_hi[slot]), low.carry);
    WR8(OBJ->work_m[slot], middle.value);
    value = RD8(OBJ->work_n[slot]);
    high = add_bytes(value, RD8(ZP->temp00), middle.carry);
    WR8(OBJ->work_n[slot], high.value);
    value = RD8(OBJ->work_l[slot]);
    unused = add_bytes(value, RD8(OBJ->y_frac[slot]), false);
    unused = add_bytes(unused.value, RD8(OBJ->y_frac[slot]), false);   /* only the carry is kept */
    value = RD8(OBJ->work_m[slot]);
    middle = add_bytes(value, RD8(OBJ->y_lo[slot]), unused.carry);
    WR8(OBJ->y_lo[slot], middle.value);
    value = RD8(OBJ->work_n[slot]);
    high = add_bytes(value, RD8(OBJ->y_hi[slot]), middle.carry);
    WR8(OBJ->y_hi[slot], high.value);
    gravity(slot, 0xBD27);
    if ((RD8(OBJ->vy_hi[slot]) & 0x80) != 0) {
        return y;
    }
    if ((RD8(OBJ->work_m[slot]) & 0x80) != 0) {
        return y;
    }
    debris_from_here(slot, y);
    return y;
}

void abi_DropOrNudge0EBC(void)
{
    cpu.y = DropOrNudge0EBC(cpu.x, cpu.y);
}

/*
 * @routine 0EBC:541 BellDownTo0EBC
 * @run 70:BD41
 * @stop BD8A
 * WHAT IT DOES: Moves OBJ_WORK_D up to $FC by 4, carrying the player along.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void BellDownTo0EBC(uint8_t slot)
{
    uint8_t y = ROPE_SLOT;
    bool pushed;

    bell_step(slot, 0xBD4C, 0xBD4F);
    jsr_push(0xBD52);
    y = NudgeByWave0EBC(slot, y);
    jsr_pop();
    jsr_push(0xBD55);
    y = SpawnScattered0EBB(slot);
    jsr_pop();
    pushed = push_test_shim(PushOffWhenHit0EBC, slot, &y, 0xBD58);
    (void)ROL8(OBJ->work_o[slot], pushed);
    if (RD8(OBJ->work_d[slot]) >= 0xFC) {
        return;
    }
    INC8(OBJ->work_d[slot]);
    INC8(OBJ->work_d[slot]);
    INC8(OBJ->work_d[slot]);
    INC8(OBJ->work_d[slot]);
    (void)RD8(OBJ->work_d[slot]);
    if ((RD8(OBJ->work_o[slot]) & 0x01) == 0) {
        return;
    }
    INC8(OBJ->x_lo[0]);
    INC8(OBJ->x_lo[0]);
    INC8(OBJ->x_lo[0]);
    INC8(OBJ->x_lo[0]);
    INC8(OBJ->y_lo[0]);
    INC8(OBJ->y_lo[0]);
}

void abi_BellDownTo0EBC(void)
{
    BellDownTo0EBC(cpu.x);
}

/*
 * @routine 0EBC:06D RideRaft0EBC
 * @run 70:B86D
 * @stop B8BE
 * WHAT IT DOES: A platform drifting right that carries the player; notes in $D5 whether he rides.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y (it reaches the resident fall). Exit: no caller reads a register after it.
 */
void RideRaft0EBC(uint8_t slot, uint8_t y)
{
    uint8_t value;
    bool pushed;

    jsr_push(0xB870);
    CountWord_FG_0EBC(slot);
    jsr_pop();
    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xB878);
        WR8(OBJ->vx_lo[slot], 0x00);
        WR8(OBJ->vx_hi[slot], 0x01);
        return;
    }
    pushed = push_test_shim(PushOnWhenHit0EBC, slot, &y, 0xB886);
    (void)ROL8(OBJ->work_d[slot], pushed);
    if (RD8(ZP->sub_step) == 0x02) {
        value = (uint8_t)(RD8(OBJ->facing_left[0]) & 0x01);
        value |= rd8(zRaftRider);
        wr8(zRaftRider, value);
        if ((RD8(OBJ->work_d[slot]) & 0x01) != 0) {
            value = (uint8_t)(0x02 | rd8(zRaftRider));
            wr8(zRaftRider, value);
        }
    }
    jsr_push(0xB8A7);
    y = NudgeByWave0EBC(slot, y);
    jsr_pop();
    jsr_push(0xB8AA);
    LoopFlagBit00EBC_18C(slot);
    jsr_pop();
    call_when_low_shim(slot, y, 0xB8AC);
    move_y(slot, 0xB8AF);
    jsr_push(0xB8B2);
    CarryPlayerY0EBB(slot);
    jsr_pop();
    if ((RD8(OBJ->work_d[slot]) & 0x01) != 0) {
        raft_follow_shim(slot);
        return;
    }
    (void)ApplyVelocityX(slot);
}

void abi_RideRaft0EBC(void)
{
    RideRaft0EBC(cpu.x, cpu.y);
}

/*
 * @routine 0EBC:19A SwingRaft0EBC
 * @run 70:B99A
 * @stop BA01
 * WHAT IT DOES: A swinging platform that bobs and dips when first stepped on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y (it reaches the contact test). Exit: no caller reads a register after it.
 */
void SwingRaft0EBC(uint8_t slot, uint8_t y)
{
    uint8_t value;
    Sum low, high;
    bool pushed;

    jsr_push(0xB99D);
    CountWord_FG_0EBC(slot);
    jsr_pop();
    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xB9A5);
        WR8(OBJ->frame[slot], 0x18);
        value = (uint8_t)(0x02 | RD8(OBJ->loop_flags[slot]));
        WR8(OBJ->loop_flags[slot], value);
        value = rd8(ScrollXLo);
        low = add_bytes(value, RD8(OBJ->x_lo[slot]), false);
        WR8(OBJ->work_n[slot], low.value);
        value = rd8(ScrollXHiScreen);
        high = add_bytes(value, RD8(OBJ->x_hi[slot]), low.carry);
        WR8(OBJ->work_m[slot], high.value);
        if (RD8(OBJ->start_arg[slot]) != 0) {
            WR8(OBJ->work_k[slot], 0x80);
            WR8(OBJ->work_l[slot], 0);
        }
        return;
    }
    pushed = push_test_shim(PushOnWhenHit0EBC, slot, &y, 0xB9D6);
    (void)ROL8(OBJ->work_d[slot], pushed);
    jsr_push(0xB9DC);
    SwingingPlatform0EBC(slot);
    jsr_pop();
    if ((RD8(OBJ->work_d[slot]) & 0x03) == 0x01) {
        if ((RD8(OBJ->work_e[slot]) & 0x80) == 0) {
            WR8(OBJ->work_e[slot], 0x80);
        }
    }
    jsr_push(0xB9F2);
    BobByTable0EBC(slot);
    jsr_pop();
    jsr_push(0xB9F5);
    LoopFlagBit00EBC_18C(slot);
    jsr_pop();
    if ((RD8(OBJ->work_d[slot]) & 0x01) != 0) {
        raft_follow_shim(slot);
        return;
    }
    (void)ApplyVelocityX(slot);
}

void abi_SwingRaft0EBC(void)
{
    SwingRaft0EBC(cpu.x, cpu.y);
}

/*
 * @routine 0EBC:64F StartChainAfter0EBC
 * @run 70:BE4F
 * @stop BE73
 * WHAT IT DOES: Loads, makes the next slot a kind $36, takes its anchor and starts.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void StartChainAfter0EBC(uint8_t slot)
{
    load_record(slot, 0xBE52);
    jsr_push(0xBE56);
    ClearObject((uint8_t)(slot + 1));
    jsr_pop();
    WR8(OBJ->kind[(uint8_t)(slot + 1)], 0x36);
    note_and_place(slot, 0xBE5F, 0xBE62);
    list_then_16(slot);
}

void abi_StartChainAfter0EBC(void)
{
    StartChainAfter0EBC(cpu.x);
}

/*
 * @routine 0EBC:6F6 ChainWait0EBC
 * @run 70:BEF6
 * @stop BF2E
 * WHAT IT DOES: Once on screen counts OBJ_WORK_N down, then sets off in state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ChainWait0EBC(uint8_t slot)
{
    uint8_t y = 0;

    note_and_place(slot, 0xBEF9, 0xBEFC);
    (void)step_list(slot, CHAIN_LIST, &y, 0xBF07);
    if (RD8(OBJ->x_hi[slot]) != 0) {
        return;
    }
    if (RD8(OBJ->x_lo[slot]) < 0x20) {
        return;
    }
    if (DEC8(OBJ->work_n[slot]) == 0) {
        chain_go(slot);
    }
}

void abi_ChainWait0EBC(void)
{
    ChainWait0EBC(cpu.x);
}

/*
 * @routine 0EBC:72E ChainFall0EBC
 * @run 70:BF2E
 * @stop BF87
 * WHAT IT DOES: Falls on its offsets; back at its anchor goes to state 1.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ChainFall0EBC(uint8_t slot)
{
    uint8_t value;
    Sum low, middle, high;
    GravityResult fall;
    bool carry;

    jsr_push(0xBF31);
    (void)NotePlaceAbovePrevious0EBC(slot);
    jsr_pop();
    WR8(OBJ->frame[slot], 0x0F);
    WR8(ZP->temp00, 0);
    if ((RD8(OBJ->vy_hi[slot]) & 0x80) != 0) {
        DEC8(ZP->temp00);
    }
    value = RD8(OBJ->vy_lo[slot]);
    low = add_bytes(value, RD8(OBJ->work_h[slot]), false);
    WR8(OBJ->work_h[slot], low.value);
    value = RD8(OBJ->vy_hi[slot]);
    middle = add_bytes(value, RD8(OBJ->work_i[slot]), low.carry);
    WR8(OBJ->work_i[slot], middle.value);
    value = RD8(ZP->temp00);
    high = add_bytes(value, RD8(OBJ->work_j[slot]), middle.carry);
    WR8(OBJ->work_j[slot], high.value);
    jsr_push(0xBF5D);
    fall = ApplyGravity(slot);
    jsr_pop();
    carry = !fall.gained || fall.carried;               /* the C the gravity leaves */
    if ((RD8(OBJ->vy_hi[slot]) & 0x80) == 0 && (RD8(OBJ->work_i[slot]) & 0x80) == 0) {
        WR8(OBJ->work_h[slot], 0);
        WR8(OBJ->work_i[slot], 0);
        WR8(OBJ->work_j[slot], 0);
        jsr_push(0xBF79);
        PlaceByOffsets0EBC(slot, carry);
        jsr_pop();
        WR8(OBJ->state[slot], 0x01);
        restart_animation(slot);
        list_then_16(slot);                             /* JMP StartChainAfter0EBC+$13 */
        return;
    }
    carry = sum_x(slot, 0xBF6A);
    PlaceByOffsets0EBC(slot, carry);
}

void abi_ChainFall0EBC(void)
{
    ChainFall0EBC(cpu.x);
}

/*
 * @routine 0EBC:787 ChainSwing0EBC
 * @run 70:BF87
 * @stop BFC6
 * WHAT IT DOES: Swings along its X speed until an end (or hops when button 2 is pressed); then state 4.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ChainSwing0EBC(uint8_t slot)
{
    uint8_t y = 0, chance;

    if ((rd8(zPadPressed) & 0x02) != 0) {
        ChainHop0EBC(slot);                             /* JMP ChainEnd0EBC+$1F */
        return;
    }
    if (RD8(OBJ->work_l[slot]) != 0x18) {
        chance = (uint8_t)(random_byte(0xBF9A) & 0x01);
        if (chance != 0 || RD8(OBJ->work_l[slot]) != 0xFE) {
            (void)sum_x(slot, 0xBFA8);
            note_and_place(slot, 0xBFAB, 0xBFAE);
            (void)step_list(slot, CHAIN_SWING_LIST, &y, 0xBFB9);
            return;
        }
    }
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x04);
}

void abi_ChainSwing0EBC(void)
{
    ChainSwing0EBC(cpu.x);
}

/*
 * @routine 0EBC:7C6 ChainEnd0EBC
 * @run 70:BFC6
 * @stop BFFF
 * WHAT IT DOES: At the list's end sets off again or hops by the offset's side.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ChainEnd0EBC(uint8_t slot)
{
    uint8_t y = 0;

    note_and_place(slot, 0xBFC9, 0xBFCC);
    if (step_list(slot, CHAIN_END_LIST, &y, 0xBFD7) != FRAME_LIST_ENDED) {
        return;
    }
    if ((RD8(OBJ->work_l[slot]) & 0x80) != 0) {
        chain_go(slot);                                 /* JMP ChainWait0EBC+$22 */
        return;
    }
    ChainHop0EBC(slot);
}

void abi_ChainEnd0EBC(void)
{
    ChainEnd0EBC(cpu.x);
}
