/*
 * Maria's objects (her overlay, bank $6E): kind 2, an object that walks the terrain. It starts where she is
 * (MariaKind2Start), walks the way it faces with the terrain read under and ahead of it (states 1 and 6), turns or
 * leaps at a wall (states 3 and 4 in the air), lands, climbs a step (state 5), and is cleared when it leaves the
 * screen's middle or falls past the bottom.
 *
 * Each state's routine reloads the slot from zRichterObject, as the assembly's LDX does, and leaves X the slot:
 * that is all MariaRunObjects reads after a handler. The routines reached by a branch take the slot.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "maria.h"
#include "maria_objects.h"

enum {
    K2_HALF_H = 5, K2_HALF_W = 0x0C, K2_FALL = 0x24, K2_WORK_N = 0x0C, K2_TURNS = 3, K2_START_FRAME = 0x0B,
    K2_TURN_FRAME = 0x0C, K2_STATE_LEAP = 3, K2_STATE_TURNED = 4, K2_STATE_WALK = 1, K2_STATE_LANDED = 2,
    K2_STATE_CLIMB = 5, K2_STATE_FALL_WALK = 6, K2_BELOW_SCREEN = 1, K2_ABOVE = 0xFF, K2_BIT5 = 0x20, K2_BIT3 = 0x08,
    K2_BIT4 = 0x10, K2_BIT7 = 0x80, K2_ROWS = 8, K2_EDGE_RIGHT = 0xF0, K2_EDGE_LEFT = 0x10, K2_CAMERA_SPECIAL = 0x17,
    K2_SCREEN_LAST = 0x0E, K2_SPECIAL_X = 0x58,
    K2_START = 0xC95F, K2_WALK = 0xC9A4, K2_STATE2 = 0xCA6F, K2_AIR = 0xCB07, K2_STATE5 = 0xCB89
};

#define MariaKind2States_TBL MariaKind2States
#define MariaKind2WallAhead_TBL MariaKind2WallAhead
#define MariaKind2DropAhead_TBL MariaKind2DropAhead
#define MariaKind2FloorAhead_TBL MariaKind2FloorAhead
#define MariaKind2StepAhead_TBL MariaKind2StepAhead

static void turn_into(uint8_t slot, uint8_t state);

/* Off the first screen with its X from $10 to $EF: the test MariaKind2State2 and MariaKind2State5 clear it by. */
static bool off_in_middle(uint8_t slot)
{
    uint8_t x;

    if (RD8(OBJ->x_hi[slot]) == 0) {
        return false;
    }
    x = RD8(OBJ->x_lo[slot]);
    return x < K2_EDGE_RIGHT && x >= K2_EDGE_LEFT;
}


/*
 * @routine 01E2:14B MariaKind2
 * @run 6E:C94B
 * WHAT IT DOES: The handler of kind 2: its state's routine from MariaKind2States (start, walk, the edge of the
 * screen, in the air twice, the step, walk again).
 * HOW: MariaStateDoubled, then the JMP (table,X).
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X (the result) as the state's routine leaves it, the slot; MariaRunObjects
 * reads nothing else.
 */
uint8_t MariaKind2(void)
{
    uint8_t index;
    uint8_t lo;
    uint16_t target;

    jsr_push(0xC94E);
    index = MariaStateDoubled().first;
    jsr_pop();
    lo = TBL8(MariaKind2States, index);
    target = (uint16_t)(lo | (TBL8(MariaKind2States, index + 1) << 8));
    switch (target) {
    case K2_START:
        return MariaKind2Start();
    case K2_WALK:
        return MariaKind2Walk();
    case K2_STATE2:
        return MariaKind2State2();
    case K2_AIR:
        return MariaKind2Air();
    case K2_STATE5:
        return MariaKind2State5();
    default:
        cpu.x = index;                                   /* a word that is none of these: its code, at the JMP */
        run_routine(target);
        return cpu.x;
    }
}

void abi_MariaKind2(void)
{
    cpu.x = MariaKind2();
}


/*
 * @routine 01E2:15F MariaKind2Start
 * @run 6E:C95F
 * WHAT IT DOES: State 0 of kind 2: from her (facing and flip), 2 across and 2 up from her, a hitbox 12 wide and 5
 * high, live; X speed entry 1 the way it faces; a fall of $0024 a frame (OBJ_FALL_LO and HI), OBJ_WORK_N $0C, three
 * OBJ_WALL_TURNS; animation 0 and its next state; frame $0B.
 * HOW: MariaObjectFromPlayer, MariaObjectAtPlayer, MariaSetVelocityXFromTable, MariaObjectFacingVelocity,
 * MariaObjectStartAnimation.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
 */
uint8_t MariaKind2Start(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    JSR_AT(0xC964, (void)MariaObjectFromPlayer(slot));
    WR8(ZP->temp04, 2);
    WR8(ZP->temp06, 0xFE);
    JSR_AT(0xC96F, (void)MariaObjectAtPlayer(slot));
    WR8(OBJ->hitbox_half_h[slot], K2_HALF_H);
    WR8(OBJ->hitbox_half_w[slot], K2_HALF_W);
    WR8(OBJ->hitbox_on[slot], 1);
    JSR_AT(0xC983, (void)MariaSetVelocityXFromTable(slot, 1));
    JSR_AT(0xC986, (void)MariaObjectFacingVelocity(slot));
    WR8(OBJ->fall_lo[slot], K2_FALL);
    WR8(OBJ->fall_hi[slot], 0);
    WR8(OBJ->work_n[slot], K2_WORK_N);
    WR8(OBJ->wall_turns[slot], K2_TURNS);
    JSR_AT(0xC99E, MariaObjectStartAnimation(slot, 0));
    WR8(OBJ->frame[slot], K2_START_FRAME);
    return slot;
}

void abi_MariaKind2Start(void)
{
    cpu.x = MariaKind2Start();
}


/*
 * @routine 01E2:1A4 MariaKind2Walk
 * @run 6E:C9A4
 * WHAT IT DOES: States 1 and 6 of kind 2, walking: hit, it turns (MariaKind2Turn); it moves and falls, animates while
 * it has an animation; below the screen it is cleared. On the way down, a mark of bit 5 under it leaps it
 * (MariaKind2Leap) and solid ground lands it (MariaKind2Land); then a bit-5 mark at its feet leaps it, bit 3 a step
 * ahead climbs it (MariaKind2Step); with nothing of bit 1 ahead it goes to the edge check (MariaKind2Edge); else a
 * wall: its turns counted down, a turn (state 3) while some are left, else state 4.
 * HOW: MariaObjectHitByChecked's carry; MariaObjectMove, MariaObjectFallCapped, MariaObjectAnimationTick; the probes
 * below and at offsets (MariaObjectProbeBelowAny, MariaObjectProbeBelow, MariaObjectProbeAt, MariaObjectProbeAtBit1).
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
 */
uint8_t MariaKind2Walk(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t answer, y_hi;
    bool hit;

    JSR_AT(0xC9A9, hit = MariaObjectHitByChecked(slot));
    if (hit) {
        MariaKind2Turn(slot);
        return slot;
    }
    JSR_AT(0xC9AE, (void)MariaObjectMove(slot));
    JSR_AT(0xC9B1, (void)MariaObjectFallCapped(slot));
    if (RD8(OBJ->work_a[slot]) != 0) {
        JSR_AT(0xC9B9, (void)MariaObjectAnimationTick(slot));
    }
    y_hi = RD8(OBJ->y_hi[slot]);
    if (y_hi == K2_BELOW_SCREEN) {
        MariaKind2Clear(slot);
        return slot;
    }
    if (y_hi != K2_ABOVE && !(RD8(OBJ->vy_hi[slot]) & 0x80)) {
        JSR_AT(0xC9D1, answer = MariaObjectProbeBelowAny(slot, K2_ROWS));
        if (answer != 0) {
            if (answer & K2_BIT5) {
                MariaKind2Leap(slot);
                return slot;
            }
            JSR_AT(0xC9DF, answer = MariaObjectProbeBelow(slot, 0));
            if (answer == 0) {
                MariaKind2Land(slot);
                return slot;
            }
        }
    }
    JSR_AT(0xC9E6, answer = MariaObjectProbeBelowAny(slot, 0));
    if (answer & K2_BIT5) {
        MariaKind2Leap(slot);
        return slot;
    }
    JSR_AT(0xC9F4, answer = MariaObjectProbeAt(slot, 0, K2_ROWS));
    if (answer & K2_BIT3) {
        MariaKind2Step(slot);
        return slot;
    }
    JSR_AT(0xCA05, answer = MariaObjectProbeAtBit1(slot, TBL8(MariaKind2WallAhead, RD8(OBJ->facing_left[slot])), 0));
    if (answer == 0) {
        MariaKind2Edge(slot);
        return slot;
    }
    if (DEC8(OBJ->wall_turns[slot]) != 0) {
        MariaKind2Turn(slot);
        return slot;
    }
    turn_into(slot, K2_STATE_TURNED);
    return slot;
}

void abi_MariaKind2Walk(void)
{
    cpu.x = MariaKind2Walk();
}

/* $CA17 on: the state, Y speed entry 3, X speed entry 2 the way it faces, frame $0C. */
static void turn_into(uint8_t slot, uint8_t state)
{
    WR8(OBJ->state[slot], state);
    JSR_AT(0xCA1F, (void)MariaSetVelocityYFromTable(slot, 3));
    JSR_AT(0xCA24, (void)MariaSetVelocityXFromTable(slot, 2));
    JSR_AT(0xCA27, (void)MariaObjectFacingVelocity(slot));
    WR8(OBJ->frame[slot], K2_TURN_FRAME);
}


/*
 * @routine 01E2:210 MariaKind2Turn
 * @run 6E:CA10
 * WHAT IT DOES: Turns kind 2 from a wall or a hit: state 3 while it has turns left in OBJ_WALL_TURNS, else state 4; Y
 * speed entry 3, X speed entry 2 the way it faces, frame $0C.
 * HOW: The velocity tables, MariaObjectFacingVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept.
 */
void MariaKind2Turn(uint8_t slot)
{
    turn_into(slot, RD8(OBJ->wall_turns[slot]) == 0 ? K2_STATE_TURNED : K2_STATE_LEAP);
}

void abi_MariaKind2Turn(void)
{
    MariaKind2Turn(cpu.x);
}


/*
 * @routine 01E2:22D MariaKind2Edge
 * @run 6E:CA2D
 * WHAT IT DOES: Kind 2 with nothing ahead of it: once its Y speed's high byte is $FF (rising), a mark of bit 5 under
 * it, 8 rows below or at its feet, leaps it.
 * HOW: MariaObjectProbeBelowAny twice; the JMP to MariaKind2Leap.
 * WAITS: no.
 * Entry: X the object. Exit: X kept.
 */
void MariaKind2Edge(uint8_t slot)
{
    uint8_t answer;

    if (RD8(OBJ->vy_hi[slot]) != K2_ABOVE) {
        return;
    }
    JSR_AT(0xCA3A, answer = MariaObjectProbeBelowAny(slot, K2_ROWS));
    if (answer & K2_BIT5) {
        MariaKind2Leap(slot);
        return;
    }
    JSR_AT(0xCA46, answer = MariaObjectProbeBelowAny(slot, 0));
    if (answer & K2_BIT5) {
        MariaKind2Leap(slot);
    }
}

void abi_MariaKind2Edge(void)
{
    MariaKind2Edge(cpu.x);
}


/*
 * @routine 01E2:24E MariaKind2Land
 * @run 6E:CA4E
 * WHAT IT DOES: Lands kind 2 on the ground 8 rows below it: its Y up by the row the probe left in zTemp02, no Y speed
 * or fraction, animation 4, state 2.
 * HOW: MariaObjectProbeBelowAny, the subtract, MariaObjectStopY, MariaObjectStartAnimation.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers read nothing else.
 */
void MariaKind2Land(uint8_t slot)
{
    uint8_t y_lo;

    JSR_AT(0xCA53, (void)MariaObjectProbeBelowAny(slot, K2_ROWS));
    y_lo = RD8(OBJ->y_lo[slot]);
    WR8(OBJ->y_lo[slot], (uint8_t)(y_lo - RD8(ZP->temp02)));
    JSR_AT(0xCA5F, MariaObjectStopY(slot));
    WR8(OBJ->y_frac[slot], 0);
    JSR_AT(0xCA67, MariaObjectStartAnimation(slot, 4));
    WR8(OBJ->state[slot], K2_STATE_LANDED);
}

void abi_MariaKind2Land(void)
{
    MariaKind2Land(cpu.x);
}


/*
 * @routine 01E2:26F MariaKind2State2
 * @run 6E:CA6F
 * WHAT IT DOES: State 2 of kind 2: on a screen past the first (OBJ_X_HI not zero) with its X from $10 to $EF there,
 * it is cleared; else it walks on (MariaKind2Walk2).
 * HOW: OBJ_X_HI and OBJ_X_LO; on into MariaKind2Clear, or a branch to MariaKind2Walk2.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
 */
uint8_t MariaKind2State2(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    if (off_in_middle(slot)) {
        MariaKind2Clear(slot);
        return slot;
    }
    MariaKind2Walk2(slot);
    return slot;
}

void abi_MariaKind2State2(void)
{
    cpu.x = MariaKind2State2();
}


/*
 * @routine 01E2:281 MariaKind2Clear
 * @run 6E:CA81
 * WHAT IT DOES: Clears kind 2's object.
 * HOW: The tail JMP to ClearObject through the kernel's vector.
 * WAITS: no.
 * Entry: X the object. Exit: X kept.
 */
void MariaKind2Clear(uint8_t slot)
{
    ClearObject(slot);
}

void abi_MariaKind2Clear(void)
{
    MariaKind2Clear(cpu.x);
}


/*
 * @routine 01E2:284 MariaKind2Walk2
 * @run 6E:CA84
 * @stop CAD4
 * WHAT IT DOES: Kind 2 walking in state 2: hit, it turns; it animates and moves; 8 rows below it, bit 7 of the answer
 * lifts it by the row in zTemp02. Otherwise with nothing solid ahead and below, or something of bit 1 ahead, it drops
 * (MariaKind2Drop); under bit 4 straight below, Y speed entry $0E.
 * HOW: MariaObjectHitByChecked, MariaObjectAnimationTick, MariaObjectMove; MariaObjectProbe, MariaObjectProbeAtSolid,
 * MariaObjectProbeAtBit1; MariaKind2FloorAhead and MariaKind2DropAhead by the facing.
 * WAITS: no.
 * Entry: X the object. Exit: X kept.
 */
void MariaKind2Walk2(uint8_t slot)
{
    uint8_t answer, y_lo;
    bool hit;

    JSR_AT(0xCA87, hit = MariaObjectHitByChecked(slot));
    if (hit) {
        MariaKind2Turn(slot);
        return;
    }
    JSR_AT(0xCA8C, (void)MariaObjectAnimationTick(slot));
    JSR_AT(0xCA8F, (void)MariaObjectMove(slot));
    WR8(ZP->temp06, K2_ROWS);
    WR8(ZP->temp07, 0);
    WR8(ZP->temp04, 0);
    WR8(ZP->temp05, 0);
    JSR_AT(0xCA9C, answer = MariaObjectProbe(slot));
    if (answer & K2_BIT7) {
        y_lo = RD8(OBJ->y_lo[slot]);
        WR8(OBJ->y_lo[slot], (uint8_t)(y_lo - RD8(ZP->temp02)));
        return;
    }
    JSR_AT(0xCAAB, answer = MariaObjectProbeAtSolid(slot, TBL8(MariaKind2FloorAhead, RD8(OBJ->facing_left[slot])),
                                                 K2_ROWS));
    if (answer == 0) {
        MariaKind2Drop(slot);
        return;
    }
    JSR_AT(0xCAB8, answer = MariaObjectProbeAtBit1(slot, TBL8(MariaKind2DropAhead, RD8(OBJ->facing_left[slot])), 2));
    if (answer != 0) {
        MariaKind2Drop(slot);
        return;
    }
    JSR_AT(0xCAC0, answer = MariaObjectProbeAtSolid(slot, 0, K2_ROWS));
    if (answer & K2_BIT4) {
        JSR_AT(0xCAC9, (void)MariaSetVelocityYFromTable(slot, 0x0E));
    }
}

void abi_MariaKind2Walk2(void)
{
    MariaKind2Walk2(cpu.x);
}


/*
 * @routine 01E2:2D8 MariaKind2Leap
 * @run 6E:CAD8
 * WHAT IT DOES: Kind 2 leaps: Y speed entry 3, X speed entry $0A the way it faces; animation 4 unless it is in state 6
 * already; state 6.
 * HOW: The velocity tables, MariaObjectFacingVelocity, MariaObjectStartAnimation.
 * WAITS: no.
 * Entry: X the object. Exit: X kept.
 */
void MariaKind2Leap(uint8_t slot)
{
    JSR_AT(0xCADD, (void)MariaSetVelocityYFromTable(slot, 3));
    JSR_AT(0xCAE2, (void)MariaSetVelocityXFromTable(slot, 0x0A));
    JSR_AT(0xCAE5, (void)MariaObjectFacingVelocity(slot));
    if (RD8(OBJ->state[slot]) != K2_STATE_FALL_WALK) {
        JSR_AT(0xCAF1, MariaObjectStartAnimation(slot, 4));
    }
    WR8(OBJ->state[slot], K2_STATE_FALL_WALK);
}

void abi_MariaKind2Leap(void)
{
    MariaKind2Leap(cpu.x);
}


/*
 * @routine 01E2:2F7 MariaKind2Drop
 * @run 6E:CAF7
 * WHAT IT DOES: Kind 2 drops: Y speed entry 3, animation 5, state 1.
 * HOW: MariaSetVelocityYFromTable, MariaObjectStartAnimation.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers read nothing else.
 */
void MariaKind2Drop(uint8_t slot)
{
    JSR_AT(0xCAFC, (void)MariaSetVelocityYFromTable(slot, 3));
    JSR_AT(0xCB01, MariaObjectStartAnimation(slot, 5));
    WR8(OBJ->state[slot], K2_STATE_WALK);
}

void abi_MariaKind2Drop(void)
{
    MariaKind2Drop(cpu.x);
}


/*
 * @routine 01E2:307 MariaKind2Air
 * @run 6E:CB07
 * WHAT IT DOES: States 3 and 4 of kind 2, in the air: it moves and falls; below the screen it is cleared. In state 3
 * on the way down, a bit-5 mark under it leaps it and solid ground lands it (then walks, state 2, live); with nothing
 * below, bit 3 at its feet climbs it; otherwise the edge check.
 * HOW: MariaObjectMove, MariaObjectFallCapped; MariaObjectProbeBelowAny, MariaObjectProbeBelow, MariaObjectProbeAt;
 * MariaKind2Land, the velocity table, MariaObjectFacingVelocity.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
 */
uint8_t MariaKind2Air(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t answer, y_hi;

    JSR_AT(0xCB0C, (void)MariaObjectMove(slot));
    JSR_AT(0xCB0F, (void)MariaObjectFallCapped(slot));
    y_hi = RD8(OBJ->y_hi[slot]);
    if (y_hi == K2_BELOW_SCREEN) {
        MariaKind2Clear(slot);
        return slot;
    }
    if (y_hi == K2_ABOVE || RD8(OBJ->state[slot]) == K2_STATE_TURNED || (RD8(OBJ->vy_hi[slot]) & 0x80)) {
        MariaKind2Edge(slot);
        return slot;
    }
    JSR_AT(0xCB2E, answer = MariaObjectProbeBelowAny(slot, K2_ROWS));
    if (answer == 0) {
        JSR_AT(0xCB5E, answer = MariaObjectProbeAt(slot, 0, K2_ROWS));
        if (answer & K2_BIT3) {
            MariaKind2Step(slot);
            return slot;
        }
        MariaKind2Edge(slot);
        return slot;
    }
    if (answer & K2_BIT5) {
        MariaKind2Leap(slot);
        return slot;
    }
    JSR_AT(0xCB3C, answer = MariaObjectProbeBelow(slot, 0));
    if (answer != 0) {
        MariaKind2Edge(slot);
        return slot;
    }
    JSR_AT(0xCB44, MariaKind2Land(slot));
    JSR_AT(0xCB49, (void)MariaSetVelocityXFromTable(slot, 1));
    JSR_AT(0xCB4C, (void)MariaObjectFacingVelocity(slot));
    WR8(OBJ->state[slot], K2_STATE_LANDED);
    WR8(OBJ->hitbox_on[slot], 1);
    return slot;
}

void abi_MariaKind2Air(void)
{
    cpu.x = MariaKind2Air();
}


/*
 * @routine 01E2:362 MariaKind2Step
 * @run 6E:CB62
 * WHAT IT DOES: Kind 2 climbs a step: its Y up by the row in zTemp02 and down 6, no Y speed, X speed entry 6 the way
 * it faces, state 5, animation $0A.
 * HOW: The subtract and add, MariaObjectStopY, the velocity table, MariaObjectFacingVelocity, the tail JMP to
 * MariaObjectSetAnimation.
 * WAITS: no.
 * Entry: X the object. Exit: X kept.
 */
void MariaKind2Step(uint8_t slot)
{
    uint8_t y_lo;

    y_lo = RD8(OBJ->y_lo[slot]);
    WR8(OBJ->y_lo[slot], (uint8_t)(y_lo - RD8(ZP->temp02)));
    y_lo = RD8(OBJ->y_lo[slot]);
    WR8(OBJ->y_lo[slot], (uint8_t)(6 + y_lo));
    JSR_AT(0xCB77, MariaObjectStopY(slot));
    JSR_AT(0xCB7C, (void)MariaSetVelocityXFromTable(slot, 6));
    JSR_AT(0xCB7F, (void)MariaObjectFacingVelocity(slot));
    WR8(OBJ->state[slot], K2_STATE_CLIMB);
    (void)MariaObjectSetAnimation(slot, 0x0A);
}

void abi_MariaKind2Step(void)
{
    MariaKind2Step(cpu.x);
}


/*
 * @routine 01E2:389 MariaKind2State5
 * @run 6E:CB89
 * WHAT IT DOES: State 5 of kind 2, on the step: on a screen past the first with its X from $10 to $EF it is cleared; hit, it turns; it
 * animates; in camera mode $17 its speed follows the scroll (MariaKind2Special); it moves; with something of bit 1
 * ahead it goes up 6 rows and drops on with X speed entry 7 and Y speed entry 0.
 * HOW: OBJ_X_HI and OBJ_X_LO, the tail JMP to ClearObject; MariaObjectHitByChecked, MariaObjectAnimationTick,
 * MariaObjectMove, MariaObjectProbeAtBit1 with MariaKind2StepAhead by the facing; MariaKind2Drop and the velocity tables.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
 */
uint8_t MariaKind2State5(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t answer, y_lo;
    bool hit;

    if (off_in_middle(slot)) {
        ClearObject(slot);
        return slot;
    }
    JSR_AT(0xCBA1, hit = MariaObjectHitByChecked(slot));
    if (hit) {
        MariaKind2Turn(slot);
        return slot;
    }
    JSR_AT(0xCBA9, (void)MariaObjectAnimationTick(slot));
    if (RD8(SCROLLLIM->camera_mode) == K2_CAMERA_SPECIAL) {
        JSR_AT(0xCBB3, MariaKind2Special(slot));
    }
    JSR_AT(0xCBB6, (void)MariaObjectMove(slot));
    JSR_AT(0xCBC1, answer = MariaObjectProbeAtBit1(slot, TBL8(MariaKind2StepAhead, RD8(OBJ->facing_left[slot])), 2));
    if (answer == 0) {
        return slot;
    }
    y_lo = RD8(OBJ->y_lo[slot]);
    WR8(OBJ->y_lo[slot], (uint8_t)(0xFA + y_lo));
    JSR_AT(0xCBCF, MariaKind2Drop(slot));
    JSR_AT(0xCBD4, (void)MariaSetVelocityXFromTable(slot, 7));
    JSR_AT(0xCBD7, (void)MariaObjectFacingVelocity(slot));
    JSR_AT(0xCBDC, (void)MariaSetVelocityYFromTable(slot, 0));
    return slot;
}

void abi_MariaKind2State5(void)
{
    cpu.x = MariaKind2State5();
}


/*
 * @routine 01E2:3DF MariaKind2Special
 * @run 6E:CBDF
 * WHAT IT DOES: Kind 2 in camera mode $17: off screen 0 its Y speed is $0080 and it moves against the scroll
 * (MariaObjectAgainstScroll); on the last screen ($0E) from X $58 on, Y speed $0480 and nothing more.
 * HOW: ScrollXHiScreen (read twice); the stores; MariaObjectAgainstScroll.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its caller reads nothing else.
 */
void MariaKind2Special(uint8_t slot)
{
    if (RD8(SCROLLE->x_hi_screen[0]) == 0) {
        return;
    }
    if (RD8(SCROLLE->x_hi_screen[0]) == K2_SCREEN_LAST && RD8(OBJ->x_lo[slot]) >= K2_SPECIAL_X) {
        WR8(OBJ->vy_lo[slot], 0x80);
        WR8(OBJ->vy_hi[slot], 4);
        return;
    }
    WR8(OBJ->vy_lo[slot], 0x80);
    WR8(OBJ->vy_hi[slot], 0);
    JSR_AT(0xCBF8, (void)MariaObjectAgainstScroll(slot));
}

void abi_MariaKind2Special(void)
{
    MariaKind2Special(cpu.x);
}
