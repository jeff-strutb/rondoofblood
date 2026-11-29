/*
 * Maria's objects (her overlay, bank $6E): kind 16, kind 22 and kind 15. Kinds 15 and 16 fly along an angle
 * (OBJ_FLY_ANGLE) at a speed (OBJ_SWOOP_SPEED_LO and _HI), which MariaObjectFlyAlong turns into their velocity each
 * frame; both start at her frame $51 and are cleared when she is hit. Kind 15 starts in slot 5 with two more of its
 * kind in slots 6 to 8, rides, can be steered up and down by the pad, and rains pieces of kind 11.
 *
 * A handler and its state routines read the slot from zRichterObject, as the assembly's LDX does, and return the X
 * they leave, which is all MariaRunObjects reads. The routines reached by a branch or a JSR take the slot.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "maria.h"
#include "maria_objects.h"

enum {
    OBJECT_PLAYER = 0, STATE_HIT = 9, START_FRAME = 0x51, SLOT_FIRST = 5,
    K16_HALF = 0x40, K16_WORK_N = 0x0E, K16_Y_LO = 0xA3, K16_X_LO = 0xC4, K16_X_HI = 0xFF, K16_FRAME = 0x28,
    K16_SPEED_HI = 3, K16_ANGLE = 0x24, K16_TIMER = 0x44, K16_FLY_TIMER = 0x10, K16_VY_ENTRY = 0x0D,
    K16_VX_ENTRY = 0x0E, K16_WAIT_TIMER = 8, K16_NEXT_KIND = 0x16, K16_DRIFT_TIMER = 0xD0, RESET_SPEED_LO = 0x40,
    K16_CIRCLE_AT = 0x30, K16_CIRCLE_ANGLE = 0x38, K16_SCRIPT = 2, SCRIPT_EVERY = 0x1F,
    K22_HALF = 0x60, K22_WORK_N = 0x0D, K22_FRAME = 0x29, K22_SPEED_ADD = 0x18, K22_SOUND = 0x37,
    K15_KIND = 0x0F, K15_HALF = 0x20, K15_WORK_N = 0x0E, K15_FRAME = 0x26, K15_TIMER = 0x7F, K15_SCRIPT = 1,
    K15_SOUND = 0x46, K15_ANIM_TIMER = 0x40, K15_ANIMATION = 0x12, K15_HALF_H = 0x10, K15_HALF_W = 0x18,
    K15_SWOOP_VX_HI = 8, K15_SWOOP_FRAME = 0x27, K15_SWOOP_SOUND = 0x1E, K15_RIDE_WAIT = 4, K15_LIVE_HIT = 2,
    K15_RIDE_ADD = 0x80, K15_EDGE_RIGHT = 0x40, K15_EDGE_LEFT = 0xC0, K15_RAIN_TIMER = 0x80, K15_RAIN_EVERY = 7,
    K15_RAIN_FIRST = 6, K15_RAIN_END = 0x10, K15_PIECE_KIND = 0x0B, K15_RAIN_SOUND = 0x15,
    PAD_UP_DOWN = 0x50, PAD_UP = 0x10,
    K16_START = 0xD610, K16_FLY = 0xD666, K16_WAIT = 0xD682, K16_DRIFT = 0xD69E, K16_CIRCLE = 0xD6D9,
    K15_START = 0xD792, K15_FLY = 0xD817, K15_SWOOP = 0xD859, K15_RIDE = 0xD89B, K15_SPAWN = 0xD913, K15_RAIN = 0xD938
};

#define MariaKind15StartPlaces_TBL MariaKind15StartPlaces
#define MariaKind15StartPlacesLeft_TBL MariaKind15StartPlacesLeft
#define MariaKind15StartSpeedsX_TBL MariaKind15StartSpeedsX
#define MariaKind15StartSpeedsY_TBL MariaKind15StartSpeedsY
#define MariaKind15RideSpeedsHi_TBL MariaKind15RideSpeedsHi
#define MariaKind15RainPlaces_TBL MariaKind15RainPlaces
#define MariaKind16States_TBL MariaKind16States
#define MariaKind15States_TBL MariaKind15States

/* A state table's word, lo then hi. */
static uint16_t k16_state(uint8_t index)
{
    uint8_t lo = TBL8(MariaKind16States, index);

    return (uint16_t)(lo | (TBL8(MariaKind16States, index + 1) << 8));
}

static uint16_t k15_state(uint8_t index)
{
    uint8_t lo = TBL8(MariaKind15States, index);

    return (uint16_t)(lo | (TBL8(MariaKind15States, index + 1) << 8));
}


/*
 * @routine 01E3:5FD MariaKind16
 * @run 6E:D5FD
 * WHAT IT DOES: The handler of kind 16: its state's routine from MariaKind16States (start, fly, wait, drift, circle).
 * HOW: MariaStateDoubled, then the JMP (table,X).
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X (the result) as the state's routine leaves it, the slot; MariaRunObjects
 * reads nothing else.
 */
uint8_t MariaKind16(void)
{
    uint8_t index;
    uint16_t target;

    JSR_AT(0xD600, index = MariaStateDoubled().first);
    target = k16_state(index);
    switch (target) {
    case K16_START:
        return MariaKind16Start();
    case K16_FLY:
        return MariaKind16Fly();
    case K16_WAIT:
        return MariaKind16Wait();
    case K16_DRIFT:
        return MariaKind16Drift();
    case K16_CIRCLE:
        return MariaKind16Circle();
    default:
        cpu.x = index;                                   /* a word that is none of these: its code, at the JMP */
        run_routine(target);
        return cpu.x;
    }
}

void abi_MariaKind16(void)
{
    cpu.x = MariaKind16();
}


/*
 * @routine 01E3:60D MariaKind16Clear
 * @run 6E:D60D
 * WHAT IT DOES: Clears kind 16's object when she is hit before it starts.
 * HOW: The tail JMP to ClearObject through the kernel's vector.
 * WAITS: no.
 * Entry: X the object. Exit: X kept.
 */
void MariaKind16Clear(uint8_t slot)
{
    ClearObject(slot);
}

void abi_MariaKind16Clear(void)
{
    MariaKind16Clear(cpu.x);
}


/*
 * @routine 01E3:610 MariaKind16Start
 * @run 6E:D610
 * WHAT IT DOES: Kind 16's state 0: cleared when she is hit; at her frame $51 it takes a hitbox $80 square, live,
 * OBJ_WORK_N $0E, the place $FFC4, $A3 (left of the screen), sprite set 1, frame $28, its mark, speed $0300 at angle
 * $24, timer $44, and its next state.
 * HOW: Her OBJ_STATE and OBJ_FRAME; the stores, MariaObjectMarkOn; the tail JMP to MariaObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaKind16Start(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    if (RD8(OBJ->state[OBJECT_PLAYER]) == STATE_HIT) {
        MariaKind16Clear(slot);
        return slot;
    }
    if (RD8(OBJ->frame[OBJECT_PLAYER]) != START_FRAME) {
        return slot;
    }
    WR8(OBJ->hitbox_half_h[slot], K16_HALF);
    WR8(OBJ->hitbox_half_w[slot], K16_HALF);
    WR8(OBJ->hitbox_on[slot], 1);
    WR8(OBJ->work_n[slot], K16_WORK_N);
    WR8(OBJ->y_lo[slot], K16_Y_LO);
    WR8(OBJ->x_lo[slot], K16_X_LO);
    WR8(OBJ->x_hi[slot], K16_X_HI);
    WR8(OBJ->sprite_set[slot], 1);
    WR8(OBJ->frame[slot], K16_FRAME);
    JSR_AT(0xD64E, (void)MariaObjectMarkOn(slot));
    WR8(OBJ->swoop_speed_lo[slot], 0);
    WR8(OBJ->swoop_speed_hi[slot], K16_SPEED_HI);
    WR8(OBJ->fly_angle[slot], K16_ANGLE);
    WR8(OBJ->hurt_timer[slot], K16_TIMER);
    (void)MariaObjectNextState(slot);
    return slot;
}

void abi_MariaKind16Start(void)
{
    cpu.x = MariaKind16Start();
}


/*
 * @routine 01E3:666 MariaKind16Fly
 * @run 6E:D666
 * WHAT IT DOES: Kind 16's state 1: flies along its angle, turning by two a frame; when its timer runs out it stops,
 * the timer $10, and its next state.
 * HOW: MariaObjectFlyAlong, two DECs of OBJ_FLY_ANGLE, DEC of the timer; MariaObjectStop, MariaObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaKind16Fly(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    JSR_AT(0xD66B, MariaObjectFlyAlong(slot));
    DEC8(OBJ->fly_angle[slot]);
    DEC8(OBJ->fly_angle[slot]);
    if (DEC8(OBJ->hurt_timer[slot]) != 0) {
        return slot;
    }
    WR8(OBJ->hurt_timer[slot], K16_FLY_TIMER);
    JSR_AT(0xD67E, MariaObjectStop(slot));
    JSR_AT(0xD681, (void)MariaObjectNextState(slot));
    return slot;
}

void abi_MariaKind16Fly(void)
{
    cpu.x = MariaKind16Fly();
}


/*
 * @routine 01E3:682 MariaKind16Wait
 * @run 6E:D682
 * WHAT IT DOES: Kind 16's state 2: waits out its timer; then the Y and X speeds of entries $0D and $0E, turned the
 * way it faces, the timer 8, and its next state.
 * HOW: DEC of the timer; MariaSetVelocityYFromTable, MariaSetVelocityXFromTable, MariaObjectFacingVelocity; the tail
 * JMP to MariaObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaKind16Wait(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    if (DEC8(OBJ->hurt_timer[slot]) != 0) {
        return slot;
    }
    JSR_AT(0xD68E, (void)MariaSetVelocityYFromTable(slot, K16_VY_ENTRY));
    JSR_AT(0xD693, (void)MariaSetVelocityXFromTable(slot, K16_VX_ENTRY));
    JSR_AT(0xD696, (void)MariaObjectFacingVelocity(slot));
    WR8(OBJ->hurt_timer[slot], K16_WAIT_TIMER);
    (void)MariaObjectNextState(slot);
    return slot;
}

void abi_MariaKind16Wait(void)
{
    cpu.x = MariaKind16Wait();
}


/*
 * @routine 01E3:69E MariaKind16Drift
 * @run 6E:D69E
 * WHAT IT DOES: Kind 16's state 3: moves by its velocity; when its timer runs out, slot 6's kind becomes $16, its
 * timer $D0, and it flies again slowly (MariaObjectFlyReset).
 * HOW: MariaObjectApplyVelocity, DEC of the timer, the stores; on into MariaObjectFlyReset.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaKind16Drift(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    JSR_AT(0xD6A3, (void)MariaObjectApplyVelocity(slot));
    if (DEC8(OBJ->hurt_timer[slot]) != 0) {
        return slot;
    }
    WR8(OBJ->kind[SLOT_FIRST + 1], K16_NEXT_KIND);
    WR8(OBJ->hurt_timer[slot], K16_DRIFT_TIMER);
    MariaObjectFlyReset(slot);                            /* on into it */
    return slot;
}

void abi_MariaKind16Drift(void)
{
    cpu.x = MariaKind16Drift();
}


/*
 * @routine 01E3:6B3 MariaObjectFlyReset
 * @run 6E:D6B3
 * WHAT IT DOES: Stops an object and sets it flying slowly at angle 0 (speed $0040), then its next state.
 * HOW: MariaObjectStop, the stores, the tail JMP to MariaObjectNextState.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers read only X after it.
 */
void MariaObjectFlyReset(uint8_t slot)
{
    JSR_AT(0xD6B6, MariaObjectStop(slot));
    WR8(OBJ->swoop_speed_lo[slot], RESET_SPEED_LO);
    WR8(OBJ->swoop_speed_hi[slot], 0);
    WR8(OBJ->fly_angle[slot], 0);
    (void)MariaObjectNextState(slot);
}

void abi_MariaObjectFlyReset(void)
{
    MariaObjectFlyReset(cpu.x);
}


/*
 * @routine 01E3:6C6 MariaObjectFlyAlong
 * @run 6E:D6C6
 * WHAT IT DOES: Moves an object along its angle at its speed: OBJ_SWOOP_SPEED_LO and _HI to zTemp00-01, OBJ_FLY_ANGLE
 * to SetVelocityFromAngle, then its velocity applied.
 * HOW: The loads and stores; SetVelocityFromAngle through the kernel's vector at $4048; the tail JMP to
 * MariaObjectApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers read only X after it.
 */
void MariaObjectFlyAlong(uint8_t slot)
{
    uint8_t value;

    value = RD8(OBJ->swoop_speed_lo[slot]);
    WR8(ZP->temp00, value);
    value = RD8(OBJ->swoop_speed_hi[slot]);
    WR8(ZP->temp01, value);
    value = RD8(OBJ->fly_angle[slot]);
    JSR_AT(0xD6D6, (void)SetVelocityFromAngle(value, slot));
    (void)MariaObjectApplyVelocity(slot);
}

void abi_MariaObjectFlyAlong(void)
{
    MariaObjectFlyAlong(cpu.x);
}


/*
 * @routine 01E3:6D9 MariaKind16Circle
 * @run 6E:D6D9
 * WHAT IT DOES: Kind 16's state 4: flies along its angle, turning the other way by two a frame; at timer $30 its speed
 * becomes $0340 at angle $38; every $20 frames script 2; when the timer runs out the object and the next slot are
 * cleared.
 * HOW: MariaObjectFlyAlong, INCs of OBJ_FLY_ANGLE, DEC of the timer, MariaStartScriptSlot3; ClearObject (the second by
 * the tail JMP) through the kernel's vector.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaKind16Circle(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    JSR_AT(0xD6DE, MariaObjectFlyAlong(slot));
    if (RD8(OBJ->hurt_timer[slot]) == K16_CIRCLE_AT) {
        WR8(OBJ->swoop_speed_lo[slot], RESET_SPEED_LO);
        WR8(OBJ->swoop_speed_hi[slot], K16_SPEED_HI);
        WR8(OBJ->fly_angle[slot], K16_CIRCLE_ANGLE);
    }
    INC8(OBJ->fly_angle[slot]);
    INC8(OBJ->fly_angle[slot]);
    DEC8(OBJ->hurt_timer[slot]);
    if ((RD8(OBJ->hurt_timer[slot]) & SCRIPT_EVERY) == 1) {
        JSR_AT(0xD70B, MariaStartScriptSlot3(slot, K16_SCRIPT));
    }
    if (RD8(OBJ->hurt_timer[slot]) != 0) {
        return slot;
    }
    JSR_AT(0xD717, ClearObject((uint8_t)(slot + 1)));
    ClearObject(slot);
    return slot;
}

void abi_MariaKind16Circle(void)
{
    cpu.x = MariaKind16Circle();
}


/*
 * @routine 01E3:71B MariaKind22
 * @run 6E:D71B
 * WHAT IT DOES: The handler of kind 22. State 0: a hitbox $C0 square, live, OBJ_WORK_N $0D, sprite set 1, frame $29,
 * its mark, the Y and X speeds of entries $0D and $0E turned the way it faces, and its next state. After: it moves,
 * and its Y speed grows by $0018 a frame and is its X speed too; once off the screen sideways (X high not zero) sound
 * $37 and its X and Y high bytes cleared.
 * HOW: OBJ_STATE; the stores, MariaObjectMarkOn, the velocity tables, MariaObjectFacingVelocity, MariaObjectNextState;
 * MariaObjectApplyVelocity, the 16-bit add (CLA and ADC for the high byte), SoundCommand.
 * WAITS: no.
 * Entry: zRichterObject the slot (the Y its sound pushes is not game state). Exit: X the slot (the result);
 * MariaRunObjects reads nothing else.
 */
uint8_t MariaKind22(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t value;
    Sum s;

    if (RD8(OBJ->state[slot]) == 0) {
        slot = RD8(ZP->richter_object);                   /* the LDX again */
        WR8(OBJ->hitbox_half_h[slot], K22_HALF);
        WR8(OBJ->hitbox_half_w[slot], K22_HALF);
        WR8(OBJ->hitbox_on[slot], 1);
        WR8(OBJ->work_n[slot], K22_WORK_N);
        WR8(OBJ->sprite_set[slot], 1);
        WR8(OBJ->frame[slot], K22_FRAME);
        JSR_AT(0xD743, (void)MariaObjectMarkOn(slot));
        JSR_AT(0xD748, (void)MariaSetVelocityYFromTable(slot, K16_VY_ENTRY));
        JSR_AT(0xD74D, (void)MariaSetVelocityXFromTable(slot, K16_VX_ENTRY));
        JSR_AT(0xD750, (void)MariaObjectFacingVelocity(slot));
        (void)MariaObjectNextState(slot);
        return slot;
    }
    JSR_AT(0xD756, (void)MariaObjectApplyVelocity(slot));
    value = RD8(OBJ->vy_lo[slot]);
    s = add_bytes(K22_SPEED_ADD, value, false);
    WR8(OBJ->vy_lo[slot], s.value);
    WR8(OBJ->vx_lo[slot], s.value);
    value = RD8(OBJ->vy_hi[slot]);
    value = add_bytes(0, value, s.carry).value;
    WR8(OBJ->vy_hi[slot], value);
    WR8(OBJ->vx_hi[slot], value);
    if (RD8(OBJ->x_hi[slot]) == 0) {
        return slot;
    }
    /* SoundCommand and SoundDriverCommand only push Y and pull it back (and a paired effect's entry pushes it again
     * and drops it): nothing reads its value, so the Y given is not game state (PROCEDURE section 3). */
    JSR_AT(0xD776, (void)SoundCommand(K22_SOUND, slot, 0));
    WR8(OBJ->x_hi[slot], 0);
    WR8(OBJ->y_hi[slot], 0);
    return slot;
}

void abi_MariaKind22(void)
{
    cpu.x = MariaKind22();
}


/*
 * @routine 01E3:77D MariaKind15
 * @run 6E:D77D
 * WHAT IT DOES: The handler of kind 15: its state's routine from MariaKind15States (start, fly, swoop, ride, spawn,
 * rain).
 * HOW: MariaStateDoubled, then the JMP (table,X).
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X (the result) as the state's routine leaves it, the slot; MariaRunObjects
 * reads nothing else.
 */
uint8_t MariaKind15(void)
{
    uint8_t index;
    uint16_t target;

    JSR_AT(0xD780, index = MariaStateDoubled().first);
    target = k15_state(index);
    switch (target) {
    case K15_START:
        return MariaKind15Start();
    case K15_FLY:
        return MariaKind15Fly();
    case K15_SWOOP:
        return MariaKind15Swoop();
    case K15_RIDE:
        return MariaKind15Ride();
    case K15_SPAWN:
        return MariaKind15Spawn();
    case K15_RAIN:
        return MariaKind15Rain();
    default:
        cpu.x = index;                                   /* a word that is none of these: its code, at the JMP */
        run_routine(target);
        return cpu.x;
    }
}

void abi_MariaKind15(void)
{
    cpu.x = MariaKind15();
}


/*
 * @routine 01E3:78F MariaKind15Clear
 * @run 6E:D78F
 * WHAT IT DOES: Clears kind 15's object when she is hit before it starts.
 * HOW: The tail JMP to ClearObject through the kernel's vector.
 * WAITS: no.
 * Entry: X the object. Exit: X kept.
 */
void MariaKind15Clear(uint8_t slot)
{
    ClearObject(slot);
}

void abi_MariaKind15Clear(void)
{
    MariaKind15Clear(cpu.x);
}


/*
 * @routine 01E3:792 MariaKind15Start
 * @run 6E:D792
 * WHAT IT DOES: Kind 15's state 0: cleared when she is hit; at her frame $51, from slot 5 slots 6 to 8 become kind 15
 * too; each takes her facing, a hitbox $40 square, live, OBJ_WORK_N $0E, its place by slot (MariaKind15StartPlaces,
 * or ...Left when it faces left) and speeds (MariaKind15StartSpeedsX and Y) turned the way it faces, sprite set 1,
 * frame $26, timer $7F, and its next state.
 * HOW: Her OBJ_STATE and OBJ_FRAME; the stores; the tables by slot less 5 doubled; MariaObjectFacingVelocity; the
 * tail JMP to MariaObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaKind15Start(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t index, value;

    if (RD8(OBJ->state[OBJECT_PLAYER]) == STATE_HIT) {
        MariaKind15Clear(slot);
        return slot;
    }
    if (RD8(OBJ->frame[OBJECT_PLAYER]) != START_FRAME) {
        return slot;
    }
    if (slot == SLOT_FIRST) {
        WR8(OBJ->kind[SLOT_FIRST + 1], K15_KIND);
        WR8(OBJ->kind[SLOT_FIRST + 2], K15_KIND);
        WR8(OBJ->kind[SLOT_FIRST + 3], K15_KIND);
    }
    /* A JSR to MariaObjectFromPlayer's last two instructions ($C390): her facing to the object's. */
    jsr_push(0xD7B5);
    value = RD8(OBJ->facing_left[OBJECT_PLAYER]);
    WR8(OBJ->facing_left[slot], value);
    jsr_pop();
    WR8(OBJ->hitbox_half_h[slot], K15_HALF);
    WR8(OBJ->hitbox_half_w[slot], K15_HALF);
    WR8(OBJ->hitbox_on[slot], 1);
    WR8(OBJ->work_n[slot], K15_WORK_N);
    index = (uint8_t)((slot - SLOT_FIRST) << 1);
    WR8(OBJ->x_lo[slot], TBL8(MariaKind15StartPlaces, index));
    WR8(OBJ->y_lo[slot], TBL8(MariaKind15StartPlaces, index + 1));
    if (RD8(OBJ->facing_left[slot]) != 0) {
        WR8(OBJ->x_lo[slot], TBL8(MariaKind15StartPlacesLeft, index));
        WR8(OBJ->y_lo[slot], TBL8(MariaKind15StartPlacesLeft, index + 1));
    }
    WR8(OBJ->vx_lo[slot], TBL8(MariaKind15StartSpeedsX, index));
    WR8(OBJ->vx_hi[slot], TBL8(MariaKind15StartSpeedsX, index + 1));
    WR8(OBJ->vy_lo[slot], TBL8(MariaKind15StartSpeedsY, index));
    WR8(OBJ->vy_hi[slot], TBL8(MariaKind15StartSpeedsY, index + 1));
    JSR_AT(0xD805, (void)MariaObjectFacingVelocity(slot));
    WR8(OBJ->sprite_set[slot], 1);
    WR8(OBJ->frame[slot], K15_FRAME);
    WR8(OBJ->hurt_timer[slot], K15_TIMER);
    (void)MariaObjectNextState(slot);
    return slot;
}

void abi_MariaKind15Start(void)
{
    cpu.x = MariaKind15Start();
}


/*
 * @routine 01E4:017 MariaKind15Fly
 * @run 6E:D817
 * WHAT IT DOES: Kind 15's state 1: moves and keeps its mark; every $20 frames script 1 and sound $46; when its timer
 * runs out, its animation timer $40, animation $12, and it flies again slowly; outside slot 5 it then shows nothing and
 * its hitbox is off. Its hitbox is $20 high, $30 wide.
 * HOW: MariaObjectApplyVelocity, MariaObjectMarkOn, MariaStartScriptSlot3, SoundCommand; DEC of the timer;
 * MariaObjectSetAnimation, MariaObjectFlyReset.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaKind15Fly(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    JSR_AT(0xD81C, (void)MariaObjectApplyVelocity(slot));
    JSR_AT(0xD81F, (void)MariaObjectMarkOn(slot));
    if ((RD8(OBJ->hurt_timer[slot]) & SCRIPT_EVERY) == 1) {
        JSR_AT(0xD82D, MariaStartScriptSlot3(slot, K15_SCRIPT));
        JSR_AT(0xD832, (void)SoundCommand(K15_SOUND, slot, K15_SCRIPT));   /* Y the script, as the start left it */
    }
    if (DEC8(OBJ->hurt_timer[slot]) == 0) {
        WR8(OBJ->anim_timer[slot], K15_ANIM_TIMER);
        JSR_AT(0xD841, (void)MariaObjectSetAnimation(slot, K15_ANIMATION));
        JSR_AT(0xD844, MariaObjectFlyReset(slot));
        if (slot != SLOT_FIRST) {
            WR8(OBJ->frame[slot], 0);
            WR8(OBJ->hitbox_on[slot], 0);
        }
    }
    WR8(OBJ->hitbox_half_h[slot], K15_HALF_H);
    WR8(OBJ->hitbox_half_w[slot], K15_HALF_W);
    return slot;
}

void abi_MariaKind15Fly(void)
{
    cpu.x = MariaKind15Fly();
}


/*
 * @routine 01E4:059 MariaKind15Swoop
 * @run 6E:D859
 * WHAT IT DOES: Kind 15's state 2: slot 5 drops its mark and runs its animation; it flies along its angle, turning by
 * two a frame; when its animation timer runs out, that timer is set by slot (slot less 5), it stops, X speed $08xx the
 * way it faces, script 1, frame $27, no hitter, sound $1E, and its next state.
 * HOW: MariaObjectMarkOff, MariaObjectAnimationTick, MariaObjectFlyAlong, DECs; MariaObjectStop,
 * MariaObjectFacingVelocity, MariaStartScriptSlot3, SoundCommand, the tail JMP to MariaObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaKind15Swoop(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    if (slot == SLOT_FIRST) {
        JSR_AT(0xD862, MariaObjectMarkOff(slot));
        JSR_AT(0xD865, (void)MariaObjectAnimationTick(slot));
    }
    JSR_AT(0xD868, MariaObjectFlyAlong(slot));
    DEC8(OBJ->fly_angle[slot]);
    DEC8(OBJ->fly_angle[slot]);
    if (DEC8(OBJ->anim_timer[slot]) != 0) {
        return slot;
    }
    WR8(OBJ->anim_timer[slot], (uint8_t)(slot - SLOT_FIRST));
    JSR_AT(0xD87E, MariaObjectStop(slot));
    WR8(OBJ->vx_hi[slot], K15_SWOOP_VX_HI);
    JSR_AT(0xD886, (void)MariaObjectFacingVelocity(slot));
    JSR_AT(0xD88B, MariaStartScriptSlot3(slot, K15_SCRIPT));
    WR8(OBJ->frame[slot], K15_SWOOP_FRAME);
    WR8(OBJ->hit_by_slot[slot], 0);
    JSR_AT(0xD898, (void)SoundCommand(K15_SWOOP_SOUND, slot, K15_SCRIPT));   /* Y the script, as the start left it */
    (void)MariaObjectNextState(slot);
    return slot;
}

void abi_MariaKind15Swoop(void)
{
    cpu.x = MariaKind15Swoop();
}

/* $D8BB on: a wait in OBJ_ANIM_TIMER, then the ride (MariaKind15Spawn's JMP comes in at $D8C4, ride_on). */
static void ride_on(uint8_t slot)
{
    uint8_t value, facing;
    Sum s;

    JSR_AT(0xD8C7, (void)MariaObjectMove(slot));
    facing = RD8(OBJ->facing_left[slot]);
    value = RD8(OBJ->vx_lo[slot]);
    s = add_bytes(K15_RIDE_ADD, value, false);
    WR8(OBJ->vx_lo[slot], s.value);
    value = TBL8(MariaKind15RideSpeedsHi, facing);
    WR8(OBJ->vx_hi[slot], add_bytes(value, RD8(OBJ->vx_hi[slot]), s.carry).value);
    JSR_AT(0xD8DF, MariaObjectSteerByPad(slot));
    if (RD8(OBJ->x_hi[slot]) == 0) {
        return;
    }
    if (RD8(OBJ->vx_hi[slot]) & 0x80) {
        if (RD8(OBJ->x_lo[slot]) < K15_EDGE_LEFT) {
            ClearObject(slot);
        }
        return;
    }
    if (RD8(OBJ->x_lo[slot]) >= K15_EDGE_RIGHT) {
        ClearObject(slot);
    }
}


/*
 * @routine 01E4:09B MariaKind15Ride
 * @run 6E:D89B
 * WHAT IT DOES: Kind 15's state 3: slot 5, once the object its hit found has a live hitbox (2 or more) and health not
 * negative, waits 4 frames, stops, and goes to its next state. Else while its animation timer runs nothing; then it
 * rides: moves, X speed up by $80 and the way it faces (MariaKind15RideSpeedsHi), steered by the pad, and cleared once
 * past $40 on the right or under $C0 on the left of the next screen.
 * HOW: OBJ_HIT_BY_SLOT, that object's OBJ_HITBOX_ON and OBJ_HEALTH; MariaObjectStop, MariaObjectNextState; DEC of the
 * timer; MariaObjectMove, the 16-bit add, MariaObjectSteerByPad, ClearObject by the tail JMP.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaKind15Ride(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t hitter;

    if (slot == SLOT_FIRST) {
        hitter = RD8(OBJ->hit_by_slot[slot]);
        if (RD8_IDX(COL(OBJ->hitbox_on), hitter) >= K15_LIVE_HIT && !(RD8_IDX(COL(OBJ->health), hitter) & 0x80)) {
            WR8(OBJ->anim_timer[slot], K15_RIDE_WAIT);
            JSR_AT(0xD8B8, MariaObjectStop(slot));
            (void)MariaObjectNextState(slot);
            return slot;
        }
    }
    if (RD8(OBJ->anim_timer[slot]) != 0) {
        DEC8(OBJ->anim_timer[slot]);
        return slot;
    }
    ride_on(slot);
    return slot;
}

void abi_MariaKind15Ride(void)
{
    cpu.x = MariaKind15Ride();
}


/*
 * @routine 01E4:0FB MariaObjectSteerByPad
 * @run 6E:D8FB
 * WHAT IT DOES: With up or down held, the object's Y speed's high byte goes one less (up) or one more (down).
 * HOW: zPadHeld's bits 4 and 6; the ADC.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its one caller reads nothing else.
 */
void MariaObjectSteerByPad(uint8_t slot)
{
    uint8_t pad = (uint8_t)(RD8(ZP->pad_held) & PAD_UP_DOWN);
    uint8_t step;

    if (pad == 0) {
        return;
    }
    step = (pad & PAD_UP) != 0 ? 0xFF : 0x01;
    WR8(OBJ->vy_hi[slot], (uint8_t)(step + RD8(OBJ->vy_hi[slot])));
}

void abi_MariaObjectSteerByPad(void)
{
    MariaObjectSteerByPad(cpu.x);
}


/*
 * @routine 01E4:113 MariaKind15Spawn
 * @run 6E:D913
 * WHAT IT DOES: Kind 15's state 4: rides until its animation timer runs out; then slots 6 to 8 are emptied, the timer
 * $80, its mark, it stops, and its next state.
 * HOW: DEC of the timer, the JMP into MariaKind15Ride's ride; ClearObjectInY three times through the kernel's vector;
 * MariaObjectMarkOn, MariaObjectStop, the tail JMP to MariaObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaKind15Spawn(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    if (DEC8(OBJ->anim_timer[slot]) != 0) {
        ride_on(slot);
        return slot;
    }
    JSR_AT(0xD922, ClearObjectInY(K15_RAIN_FIRST));
    JSR_AT(0xD926, ClearObjectInY(K15_RAIN_FIRST + 1));
    JSR_AT(0xD92A, ClearObjectInY(K15_RAIN_FIRST + 2));
    WR8(OBJ->anim_timer[slot], K15_RAIN_TIMER);
    JSR_AT(0xD932, (void)MariaObjectMarkOn(slot));
    JSR_AT(0xD935, MariaObjectStop(slot));
    (void)MariaObjectNextState(slot);
    return slot;
}

void abi_MariaKind15Spawn(void)
{
    cpu.x = MariaKind15Spawn();
}


/*
 * @routine 01E4:138 MariaKind15Rain
 * @run 6E:D938
 * WHAT IT DOES: Kind 15's state 5: moves; every eighth frame, in the first empty slot of 6 to 15, a piece of kind 11 at
 * its place plus MariaKind15RainPlaces by OBJ_RAIN_COUNT, with sound $15, and the count on; when its timer runs out it
 * is cleared.
 * HOW: MariaObjectMove; OBJ_KIND by Y; ClearObjectInY through the kernel's vector; the 16-bit adds of the place with X
 * on the stack; SoundCommand; DEC of the timer, ClearObject by the tail JMP.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaKind15Rain(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t piece, place, value;
    Sum s;

    JSR_AT(0xD93D, (void)MariaObjectMove(slot));
    if ((RD8(OBJ->anim_timer[slot]) & K15_RAIN_EVERY) == 0) {
        for (piece = K15_RAIN_FIRST; piece != K15_RAIN_END; piece++) {
            if (RD8(OBJ->kind[piece]) != 0) {
                continue;
            }
            JSR_AT(0xD95C, ClearObjectInY(piece));
            WR8(OBJ->kind[piece], K15_PIECE_KIND);
            push8(slot);
            place = (uint8_t)((RD8(OBJ->rain_count[slot]) & 0x07) << 2);
            WR8(OBJ->x_lo[piece], TBL8(MariaKind15RainPlaces, place));
            WR8(OBJ->x_hi[piece], TBL8(MariaKind15RainPlaces, place + 1));
            WR8(OBJ->y_lo[piece], TBL8(MariaKind15RainPlaces, place + 2));
            WR8(OBJ->y_hi[piece], TBL8(MariaKind15RainPlaces, place + 3));
            slot = pull8();
            value = RD8(OBJ->x_lo[slot]);
            s = add_bytes(value, RD8(OBJ->x_lo[piece]), false);
            WR8(OBJ->x_lo[piece], s.value);
            value = RD8(OBJ->x_hi[slot]);
            WR8(OBJ->x_hi[piece], add_bytes(value, RD8(OBJ->x_hi[piece]), s.carry).value);
            value = RD8(OBJ->y_lo[slot]);
            s = add_bytes(value, RD8(OBJ->y_lo[piece]), false);
            WR8(OBJ->y_lo[piece], s.value);
            value = RD8(OBJ->y_hi[slot]);
            WR8(OBJ->y_hi[piece], add_bytes(value, RD8(OBJ->y_hi[piece]), s.carry).value);
            JSR_AT(0xD9AE, (void)SoundCommand(K15_RAIN_SOUND, slot, piece));
            INC8(OBJ->rain_count[slot]);
            break;
        }
    }
    if (DEC8(OBJ->anim_timer[slot]) == 0) {
        ClearObject(slot);
    }
    return slot;
}

void abi_MariaKind15Rain(void)
{
    cpu.x = MariaKind15Rain();
}
