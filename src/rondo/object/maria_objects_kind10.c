/*
 * Maria's objects (her overlay, bank $6E): kind 12, the extra object of item 4 that follows her and is held above
 * her, and kind 10, the object of her sequence (state $11).
 *
 * A handler and its state routines read the slot from zRichterObject, as the assembly's LDX does, and return the X
 * they leave, which is all MariaRunObjects reads.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "maria.h"
#include "maria_objects.h"

enum {
    OBJECT_PLAYER = 0, STATE_ITEM4 = 0x10, STATE_SEQUENCE = 0x11, BELOW_SCREEN = 1, ITEM4_STEP_THROWN = 1,
    PLAYER_FRAME_HELD = 0x42, SEQ_WORK_N = 0x0D, SEQ_HALF_H = 6, SEQ_HALF_W = 0x0F, SEQ_DY = 3, SEQ_DX = 0x0F,
    SEQ_START_FRAME = 0x11, SEQ_STOP_FRAME = 0x47, SEQ_FLY_FRAME = 0x46, SEQ_TIMER = 0x20, SEQ_FALL_LO = 0x24,
    SEQ_LAST_FRAME = 0x12,
    K12_START = 0xCDBC, K12_FOLLOW = 0xCDDF, K12_HELD = 0xCE41,
    K10_START = 0xCE7F, K10_RISE = 0xCEB7, K10_TURN = 0xCEEA, K10_FALL = 0xCF22
};

#define MariaItem4ExtraStates_TBL MariaItem4ExtraStates
#define MariaSequenceObjectStates_TBL MariaSequenceObjectStates

/* The word at a state table's entry, lo then hi. */
static uint16_t item4_extra_state(uint8_t index)
{
    uint8_t lo = TBL8(MariaItem4ExtraStates, index);

    return (uint16_t)(lo | (TBL8(MariaItem4ExtraStates, index + 1) << 8));
}

static uint16_t sequence_state(uint8_t index)
{
    uint8_t lo = TBL8(MariaSequenceObjectStates, index);

    return (uint16_t)(lo | (TBL8(MariaSequenceObjectStates, index + 1) << 8));
}


/*
 * @routine 01E2:5B0 MariaItem4Extra
 * @run 6E:CDB0
 * WHAT IT DOES: The handler of kind 12, item 4's second object: its state's routine from MariaItem4ExtraStates.
 * HOW: MariaStateDoubled, then the JMP (table,X).
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X (the result) as the state's routine leaves it, the slot; MariaRunObjects
 * reads nothing else.
 */
uint8_t MariaItem4Extra(void)
{
    uint8_t index;
    uint16_t target;

    JSR_AT(0xCDB3, index = MariaStateDoubled().first);
    target = item4_extra_state(index);
    switch (target) {
    case K12_START:
        return MariaItem4ExtraStart();
    case K12_FOLLOW:
        return MariaItem4ExtraFollow();
    case K12_HELD:
        return MariaItem4ExtraHeld();
    default:
        cpu.x = index;                                   /* a word that is none of these: its code, at the JMP */
        run_routine(target);
        return cpu.x;
    }
}

void abi_MariaItem4Extra(void)
{
    cpu.x = MariaItem4Extra();
}


/*
 * @routine 01E2:5BC MariaItem4ExtraStart
 * @run 6E:CDBC
 * WHAT IT DOES: State 0 of kind 12: while she is in item 4's state on the screen, it waits for her step 1, then takes
 * her X and starts falling ($0038 a frame) with animation 7. Out of that state, or with her below the screen, it is
 * cleared.
 * HOW: Her OBJ_STATE, OBJ_Y_HI and OBJ_SUBSTATE; the JMP to MariaObjectFallStart7, or to ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaItem4ExtraStart(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t value;

    if (RD8(OBJ->state[OBJECT_PLAYER]) != STATE_ITEM4 || (uint8_t)(RD8(OBJ->y_hi[OBJECT_PLAYER]) - 1) == 0) {
        ClearObject(slot);
        return slot;
    }
    if (RD8(OBJ->substate[OBJECT_PLAYER]) != ITEM4_STEP_THROWN) {
        return slot;
    }
    value = RD8(OBJ->x_lo[OBJECT_PLAYER]);
    WR8(OBJ->x_lo[slot], value);
    MariaObjectFallStart7(slot);
    return slot;
}

void abi_MariaItem4ExtraStart(void)
{
    cpu.x = MariaItem4ExtraStart();
}


/*
 * @routine 01E2:5DF MariaItem4ExtraFollow
 * @run 6E:CDDF
 * WHAT IT DOES: State 1 of kind 12: from her (facing and flip), animates, moves, takes her X and falls; below the
 * screen it is cleared. While she is in item 4's state and it is near her, it goes above her, keeps her X less its own
 * in OBJ_HELD_X_OFFSET, and goes to its next state.
 * HOW: MariaObjectFromPlayer, MariaObjectAnimationTick, MariaObjectMove, MariaObjectFallCapped, MariaObjectNearPlayer's
 * carry, a BSR to MariaObjectAbovePlayer, the tail JMP to MariaObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaItem4ExtraFollow(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t value;
    Ended near;

    JSR_AT(0xCDE4, (void)MariaObjectFromPlayer(slot));
    JSR_AT(0xCDE7, (void)MariaObjectAnimationTick(slot));
    JSR_AT(0xCDEA, (void)MariaObjectMove(slot));
    value = RD8(OBJ->x_lo[OBJECT_PLAYER]);
    WR8(OBJ->x_lo[slot], value);
    JSR_AT(0xCDF3, (void)MariaObjectFallCapped(slot));
    if (RD8(OBJ->y_hi[slot]) == BELOW_SCREEN) {
        ClearObject(slot);
        return slot;
    }
    if (RD8(OBJ->state[OBJECT_PLAYER]) != STATE_ITEM4) {
        return slot;
    }
    JSR_AT(0xCE04, near = MariaObjectNearPlayer(slot));
    if (!near.c) {
        return slot;
    }
    JSR_AT(0xCE08, MariaObjectAbovePlayer(slot));
    value = RD8(OBJ->x_lo[OBJECT_PLAYER]);
    WR8(OBJ->held_x_offset[slot], (uint8_t)(value - RD8(OBJ->x_lo[slot])));
    (void)MariaObjectNextState(slot);
    return slot;
}

void abi_MariaItem4ExtraFollow(void)
{
    cpu.x = MariaItem4ExtraFollow();
}


/*
 * @routine 01E2:641 MariaItem4ExtraHeld
 * @run 6E:CE41
 * WHAT IT DOES: State 2 of kind 12, held above her: from her; it animates unless her frame is $42; it stays above
 * her at her X less OBJ_HELD_X_OFFSET; when she leaves item 4's state, or is below the screen, it is cleared.
 * HOW: MariaObjectFromPlayer, MariaObjectAnimationTick, MariaObjectAbovePlayer; the tail JMPs to ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaItem4ExtraHeld(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t value;

    JSR_AT(0xCE46, (void)MariaObjectFromPlayer(slot));
    if (RD8(OBJ->frame[OBJECT_PLAYER]) != PLAYER_FRAME_HELD) {
        JSR_AT(0xCE50, (void)MariaObjectAnimationTick(slot));
    }
    JSR_AT(0xCE53, MariaObjectAbovePlayer(slot));
    value = RD8(OBJ->x_lo[OBJECT_PLAYER]);
    WR8(OBJ->x_lo[slot], (uint8_t)(value - RD8(OBJ->held_x_offset[slot])));
    if (RD8(OBJ->state[OBJECT_PLAYER]) != STATE_ITEM4) {
        ClearObject(slot);
        return slot;
    }
    if ((uint8_t)(RD8(OBJ->y_hi[OBJECT_PLAYER]) - 1) == 0) {
        ClearObject(slot);
    }
    return slot;
}

void abi_MariaItem4ExtraHeld(void)
{
    cpu.x = MariaItem4ExtraHeld();
}


/*
 * @routine 01E2:671 MariaSequenceObject
 * @run 6E:CE71
 * WHAT IT DOES: The handler of kind 10, the object of her pad sequence's move: its state's routine from
 * MariaSequenceObjectStates (start, rise, turn, fall).
 * HOW: MariaStateDoubled, then the JMP (table,X).
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X (the result) as the state's routine leaves it, the slot; MariaRunObjects
 * reads nothing else.
 */
uint8_t MariaSequenceObject(void)
{
    uint8_t index;
    uint16_t target;

    JSR_AT(0xCE74, index = MariaStateDoubled().first);
    target = sequence_state(index);
    switch (target) {
    case K10_START:
        return MariaSequenceObjectStart();
    case K10_RISE:
        return MariaSequenceObjectRise();
    case K10_TURN:
        return MariaSequenceObjectTurn();
    case K10_FALL:
        return MariaSequenceObjectFall();
    default:
        cpu.x = index;                                   /* a word that is none of these: its code, at the JMP */
        run_routine(target);
        return cpu.x;
    }
}

void abi_MariaSequenceObject(void)
{
    cpu.x = MariaSequenceObject();
}


/*
 * @routine 01E2:67F MariaSequenceObjectStart
 * @run 6E:CE7F
 * WHAT IT DOES: State 0 of kind 10: from her (facing and flip) at her place, X speed entry 3 the way it faces,
 * OBJ_WORK_N $0D, a hitbox $1E by $0C at 15 across and 3 down, live; animation 0 and its next state; frame $11.
 * HOW: MariaObjectFromPlayer, MariaObjectAtPlayerPlace, MariaSetVelocityXFromTable, MariaObjectFacingVelocity,
 * MariaObjectStartAnimation.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaSequenceObjectStart(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    JSR_AT(0xCE84, (void)MariaObjectFromPlayer(slot));
    JSR_AT(0xCE87, MariaObjectAtPlayerPlace(slot));
    JSR_AT(0xCE8C, (void)MariaSetVelocityXFromTable(slot, 3));
    JSR_AT(0xCE8F, (void)MariaObjectFacingVelocity(slot));
    WR8(OBJ->work_n[slot], SEQ_WORK_N);
    WR8(OBJ->hitbox_half_h[slot], SEQ_HALF_H);
    WR8(OBJ->hitbox_half_w[slot], SEQ_HALF_W);
    WR8(OBJ->hitbox_dy[slot], SEQ_DY);
    WR8(OBJ->hitbox_dx[slot], SEQ_DX);
    WR8(OBJ->hitbox_on[slot], 1);
    JSR_AT(0xCEB1, MariaObjectStartAnimation(slot, 0));
    WR8(OBJ->frame[slot], SEQ_START_FRAME);
    return slot;
}

void abi_MariaSequenceObjectStart(void)
{
    cpu.x = MariaSequenceObjectStart();
}


/*
 * @routine 01E2:6B7 MariaSequenceObjectRise
 * @run 6E:CEB7
 * WHAT IT DOES: State 1 of kind 10: while she is in the sequence's state it moves; at her frame $47 it stops along X
 * and goes to its next state; either way its frame follows hers (MariaObjectFrameFromPlayer). Out of that state it is
 * cleared.
 * HOW: Her OBJ_STATE and OBJ_FRAME; MariaObjectMove, MariaObjectStopX, MariaObjectNextState, on into
 * MariaObjectFrameFromPlayer; the branch to MariaSequenceObjectClear.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaSequenceObjectRise(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    if (RD8(OBJ->state[OBJECT_PLAYER]) != STATE_SEQUENCE) {
        MariaSequenceObjectClear(slot);
        return slot;
    }
    JSR_AT(0xCEC3, (void)MariaObjectMove(slot));
    if (RD8(OBJ->frame[OBJECT_PLAYER]) == SEQ_STOP_FRAME) {
        JSR_AT(0xCECD, MariaObjectStopX(slot));
        JSR_AT(0xCED0, (void)MariaObjectNextState(slot));
    }
    MariaObjectFrameFromPlayer(slot);                     /* by the branch, or on into it */
    return slot;
}

void abi_MariaSequenceObjectRise(void)
{
    cpu.x = MariaSequenceObjectRise();
}


/*
 * @routine 01E2:6E7 MariaSequenceObjectClear
 * @run 6E:CEE7
 * WHAT IT DOES: Clears kind 10's object when she has left the sequence's state.
 * HOW: The tail JMP to ClearObject through the kernel's vector.
 * WAITS: no.
 * Entry: X the object. Exit: X kept.
 */
void MariaSequenceObjectClear(uint8_t slot)
{
    ClearObject(slot);
}

void abi_MariaSequenceObjectClear(void)
{
    MariaSequenceObjectClear(cpu.x);
}


/*
 * @routine 01E2:6EA MariaSequenceObjectTurn
 * @run 6E:CEEA
 * WHAT IT DOES: State 2 of kind 10: while she is in the sequence's state it moves with its frame following hers; at
 * her frame $46 it sets off: timer $20, X speed entry 5 the way it faces, Y speed entry 3, a fall of $0024 a frame, no
 * hitbox, and its next state. Out of that state it is cleared.
 * HOW: MariaObjectMove, a BSR to MariaObjectFrameFromPlayer; the velocity tables, MariaObjectFacingVelocity; the tail
 * JMP to MariaObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaSequenceObjectTurn(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    if (RD8(OBJ->state[OBJECT_PLAYER]) != STATE_SEQUENCE) {
        MariaSequenceObjectClear(slot);
        return slot;
    }
    JSR_AT(0xCEF6, (void)MariaObjectMove(slot));
    JSR_AT(0xCEF8, MariaObjectFrameFromPlayer(slot));
    if (RD8(OBJ->frame[OBJECT_PLAYER]) != SEQ_FLY_FRAME) {
        return slot;
    }
    WR8(OBJ->hurt_timer[slot], SEQ_TIMER);
    JSR_AT(0xCF0A, (void)MariaSetVelocityXFromTable(slot, 5));
    JSR_AT(0xCF0D, (void)MariaObjectFacingVelocity(slot));
    JSR_AT(0xCF12, (void)MariaSetVelocityYFromTable(slot, 3));
    WR8(OBJ->fall_lo[slot], SEQ_FALL_LO);
    WR8(OBJ->fall_hi[slot], 0);
    WR8(OBJ->hitbox_on[slot], 0);
    (void)MariaObjectNextState(slot);
    return slot;
}

void abi_MariaSequenceObjectTurn(void)
{
    cpu.x = MariaSequenceObjectTurn();
}


/*
 * @routine 01E2:722 MariaSequenceObjectFall
 * @run 6E:CF22
 * WHAT IT DOES: State 3 of kind 10: until its timer runs out it moves and falls, shows frame $12 and keeps its mark
 * on; then it is cleared.
 * HOW: DEC of OBJ_HURT_TIMER; MariaObjectMove, MariaObjectFallCapped, MariaObjectMarkOn; the tail JMP to ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaSequenceObjectFall(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    if (DEC8(OBJ->hurt_timer[slot]) == 0) {
        ClearObject(slot);
        return slot;
    }
    JSR_AT(0xCF2C, (void)MariaObjectMove(slot));
    JSR_AT(0xCF2F, (void)MariaObjectFallCapped(slot));
    WR8(OBJ->frame[slot], SEQ_LAST_FRAME);
    JSR_AT(0xCF37, (void)MariaObjectMarkOn(slot));
    return slot;
}

void abi_MariaSequenceObjectFall(void)
{
    cpu.x = MariaSequenceObjectFall();
}
