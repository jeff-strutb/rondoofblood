/*
 * Maria's objects (her overlay, bank $6E): kinds 11 and 18, which ride with her, and kind 19, the nine objects of
 * slots 5 to 14 that fly to their places, wait, fall and end (slot 14 slows the time and starts a fade).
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
    OBJECT_PLAYER = 0, STATE_HIT = 9, SLOT_FIRST = 5, SLOT_LAST = 0x0E,
    K11_HALF = 0x0E, K11_WORK_N = 0x0D, K11_ANIMATION = 0x15, K11_SPRITE_SET = 3,
    K18_FRAME_AT = 0x50, K18_HOLD_A = 0x51, K18_HOLD_B = 0x52, K18_FRAME = 0x2A, K18_DX = 9, K18_DY = 0xF1,
    K18_HELD_DX = 7, K18_HELD_DY = 0xEC,
    K19_KIND = 0x13, K19_SLOTS = 9, K19_HALF_H = 8, K19_HALF_W = 5, K19_WORK_N = 0x0B, K19_DX = 2, K19_DY = 0xFE,
    K19_SOUND = 0x5F, K19_FALL_ENTRY = 0x0F, K19_FALL_LO = 0xC8, K19_FALL_HI = 0xFF, K19_FALL_FRAMES = 0x20,
    K19_AT_STEP = 2, K19_LAST_STATE = 4, K19_FADE = 2, K19_TURN = 8, K19_ANGLE_MASK = 0xF8, K19_SPEED_HI = 1,
    K19_START = 0xDA8F, K19_AIM = 0xDAD0, K19_WAIT = 0xDB0C, K19_FALL = 0xDB2D, K19_WAIT_LAST = 0xDB51,
    K19_END = 0xDB5D
};

#define MariaKind19TargetsX_TBL MariaKind19TargetsX
#define MariaKind19TargetsY_TBL MariaKind19TargetsY
#define MariaKind19Animations_TBL MariaKind19Animations
#define MariaKind19Waits_TBL MariaKind19Waits
#define MariaKind19States_TBL MariaKind19States


/*
 * @routine 01E4:1B3 MariaKind11
 * @run 6E:D9B3
 * WHAT IT DOES: The handler of kind 11, a falling piece: in state 0 a hitbox $1C square, live, OBJ_WORK_N $0D,
 * animation $15, sprite set 3, and its next state; after, it moves with its animation and is cleared when the
 * animation has stopped.
 * HOW: OBJ_STATE; MariaObjectSetAnimation, MariaObjectNextState; MariaObjectMove, MariaObjectAnimationRunning's Z,
 * ClearObject by the tail JMP.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
 */
uint8_t MariaKind11(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    AnimationStep running;

    if (RD8(OBJ->state[slot]) == 0) {
        WR8(OBJ->hitbox_half_h[slot], K11_HALF);
        WR8(OBJ->hitbox_half_w[slot], K11_HALF);
        WR8(OBJ->hitbox_on[slot], 1);
        WR8(OBJ->work_n[slot], K11_WORK_N);
        JSR_AT(0xD9D1, (void)MariaObjectSetAnimation(slot, K11_ANIMATION));
        WR8(OBJ->sprite_set[slot], K11_SPRITE_SET);
        (void)MariaObjectNextState(slot);
        return slot;
    }
    JSR_AT(0xD9DC, (void)MariaObjectMove(slot));
    JSR_AT(0xD9DF, running = MariaObjectAnimationRunning(slot));
    if (animation_z(running)) {
        ClearObject(slot);
    }
    return slot;
}

void abi_MariaKind11(void)
{
    cpu.x = MariaKind11();
}


/*
 * @routine 01E4:225 MariaKind18
 * @run 6E:DA25
 * WHAT IT DOES: The handler of kind 18. State 0: cleared when she is hit; at her frame $50 its next state, sprite set
 * 1, frame $2A, and her place plus (9, -$0F) with her flip and facing. After: at her frame $50 the same place; at $51
 * and $52 her place plus (7, -$14); at any other frame a kind 3 slot is claimed and it is cleared.
 * HOW: Her OBJ_STATE and OBJ_FRAME; MariaObjectNextState, MariaObjectFromPlayer, MariaObjectAtPlayer with zTemp04 and
 * zTemp06; MariaClaimKind3Slot, ClearObject by the tail JMP.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
 */
uint8_t MariaKind18(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t frame;

    if (RD8(OBJ->state[slot]) == 0) {
        if (RD8(OBJ->state[OBJECT_PLAYER]) == STATE_HIT) {
            ClearObject(slot);
            return slot;
        }
        if (RD8(OBJ->frame[OBJECT_PLAYER]) != K18_FRAME_AT) {
            return slot;
        }
        JSR_AT(0xDA41, (void)MariaObjectNextState(slot));
        WR8(OBJ->sprite_set[slot], 1);
        WR8(OBJ->frame[slot], K18_FRAME);
    } else {
        frame = RD8(OBJ->frame[OBJECT_PLAYER]);
        if (frame != K18_FRAME_AT) {
            if (frame == K18_HOLD_A || frame == K18_HOLD_B) {
                WR8(ZP->temp04, K18_HELD_DX);
                WR8(ZP->temp06, K18_HELD_DY);
                JSR_AT(0xDA7A, (void)MariaObjectAtPlayer(slot));
                (void)MariaObjectFromPlayer(slot);
                return slot;
            }
            JSR_AT(0xDA6C, MariaClaimKind3Slot(slot));
            ClearObject(slot);
            return slot;
        }
    }
    JSR_AT(0xDA4E, (void)MariaObjectFromPlayer(slot));
    WR8(ZP->temp04, K18_DX);
    WR8(ZP->temp06, K18_DY);
    JSR_AT(0xDA59, (void)MariaObjectAtPlayer(slot));
    return slot;
}

void abi_MariaKind18(void)
{
    cpu.x = MariaKind18();
}


/*
 * @routine 01E4:27D MariaKind19
 * @run 6E:DA7D
 * WHAT IT DOES: The handler of kind 19: its state's routine from MariaKind19States (start, aim, wait, fall, wait for
 * slot 14, end).
 * HOW: MariaStateDoubled, then the JMP (table,X).
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X (the result) as the state's routine leaves it, the slot; MariaRunObjects
 * reads nothing else.
 */
uint8_t MariaKind19(void)
{
    uint8_t index, lo;
    uint16_t target;

    JSR_AT(0xDA80, index = MariaStateDoubled().first);
    lo = TBL8(MariaKind19States, index);
    target = (uint16_t)(lo | (TBL8(MariaKind19States, index + 1) << 8));
    switch (target) {
    case K19_START:
        return MariaKind19Start();
    case K19_AIM:
        return MariaKind19Aim();
    case K19_WAIT:
        return MariaKind19Wait();
    case K19_FALL:
        return MariaKind19Fall();
    case K19_WAIT_LAST:
        return MariaKind19WaitLast();
    case K19_END:
        return MariaKind19End();
    default:
        cpu.x = index;                                   /* a word that is none of these: its code, at the JMP */
        run_routine(target);
        return cpu.x;
    }
}

void abi_MariaKind19(void)
{
    cpu.x = MariaKind19();
}


/*
 * @routine 01E4:28F MariaKind19Start
 * @run 6E:DA8F
 * WHAT IT DOES: Kind 19's state 0: from slot 5, slots 6 to 14 become kind $13 too; each takes a hitbox $10 high and
 * $0A wide, live, OBJ_WORK_N $0B, her flip and facing, her place plus (2, -2), faces right, and starts its animation
 * by slot (MariaKind19Animations).
 * HOW: The stores; MariaObjectFromPlayer, MariaObjectAtPlayer; the tail JMP to MariaObjectStartAnimation.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaKind19Start(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t i;

    if (slot == SLOT_FIRST) {
        for (i = 0; i != K19_SLOTS; i++) {
            WR8(OBJ->kind[SLOT_FIRST + 1 + i], K19_KIND);
        }
    }
    WR8(OBJ->hitbox_half_h[slot], K19_HALF_H);
    WR8(OBJ->hitbox_half_w[slot], K19_HALF_W);
    WR8(OBJ->hitbox_on[slot], 1);
    WR8(OBJ->work_n[slot], K19_WORK_N);
    JSR_AT(0xDAB7, (void)MariaObjectFromPlayer(slot));
    WR8(ZP->temp04, K19_DX);
    WR8(ZP->temp06, K19_DY);
    JSR_AT(0xDAC2, (void)MariaObjectAtPlayer(slot));
    WR8(OBJ->facing_left[slot], 0);
    MariaObjectStartAnimation(slot, TBL8(MariaKind19Animations, (uint8_t)(slot - SLOT_FIRST)));
    return slot;
}

void abi_MariaKind19Start(void)
{
    cpu.x = MariaKind19Start();
}


/*
 * @routine 01E4:2D0 MariaKind19Aim
 * @run 6E:DAD0
 * WHAT IT DOES: Kind 19's state 1: its animation, its aim, its move; once above its place's Y, slot 14 sounds $5F,
 * slows time and starts a fade; each takes its wait (MariaKind19Waits), stops, and its next state.
 * HOW: MariaObjectAnimationTick, MariaObjectAimAtPlace, MariaObjectApplyVelocity; its Y against MariaKind19TargetsY;
 * SoundCommand, TimeSlowMode, zFadeCount, zFadeActive; MariaObjectStop, the tail JMP to MariaObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaKind19Aim(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t index;

    JSR_AT(0xDAD5, (void)MariaObjectAnimationTick(slot));
    JSR_AT(0xDAD8, MariaObjectAimAtPlace(slot));
    JSR_AT(0xDADB, (void)MariaObjectApplyVelocity(slot));
    index = (uint8_t)(slot - SLOT_FIRST);
    if (RD8(OBJ->y_lo[slot]) >= TBL8(MariaKind19TargetsY, index)) {
        return slot;
    }
    if (slot == SLOT_LAST) {
        JSR_AT(0xDAF2, (void)SoundCommand(K19_SOUND, slot, index));   /* Y the slot less 5 */
        WR8(PVARS->time_slow_mode, 1);
        WR8(ZP->fade_count, 1);
        WR8(ZP->fade_active, 1);
    }
    index = (uint8_t)(slot - SLOT_FIRST);
    WR8(OBJ->anim_timer[slot], TBL8(MariaKind19Waits, index));
    JSR_AT(0xDB09, MariaObjectStop(slot));
    (void)MariaObjectNextState(slot);
    return slot;
}

void abi_MariaKind19Aim(void)
{
    cpu.x = MariaKind19Aim();
}


/*
 * @routine 01E4:30C MariaKind19Wait
 * @run 6E:DB0C
 * WHAT IT DOES: Kind 19's state 2: its wait counts down every other frame with its animation; when it runs out, the
 * Y speed of entry $0F, a fall of $FFC8 a frame (OBJ_FALL_LO and _HI), and its next state.
 * HOW: TST of zWaveCounter, DEC of OBJ_ANIM_TIMER; MariaObjectAnimationTick by the tail JMP; MariaSetVelocityYFromTable,
 * MariaObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaKind19Wait(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    if ((RD8(ZP->wave_counter) & 0x01) != 0 || DEC8(OBJ->anim_timer[slot]) != 0) {
        (void)MariaObjectAnimationTick(slot);
        return slot;
    }
    JSR_AT(0xDB20, (void)MariaSetVelocityYFromTable(slot, K19_FALL_ENTRY));
    WR8(OBJ->fall_lo[slot], K19_FALL_LO);
    WR8(OBJ->fall_hi[slot], K19_FALL_HI);
    (void)MariaObjectNextState(slot);
    return slot;
}

void abi_MariaKind19Wait(void)
{
    cpu.x = MariaKind19Wait();
}


/*
 * @routine 01E4:32D MariaKind19Fall
 * @run 6E:DB2D
 * WHAT IT DOES: Kind 19's state 3: moves and falls; after $20 frames its animation goes back three and is at step 2,
 * and its next state.
 * HOW: MariaObjectApplyVelocity, MariaObjectFallCapped; INC of OBJ_ANIM_TIMER; DECs of OBJ_ANIMATION, the tail JMP to
 * MariaObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaKind19Fall(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    JSR_AT(0xDB32, (void)MariaObjectApplyVelocity(slot));
    JSR_AT(0xDB35, (void)MariaObjectFallCapped(slot));
    INC8(OBJ->anim_timer[slot]);
    if (RD8(OBJ->anim_timer[slot]) != K19_FALL_FRAMES) {
        return slot;
    }
    DEC8(OBJ->work_a[slot]);
    DEC8(OBJ->work_a[slot]);
    DEC8(OBJ->work_a[slot]);
    WR8(OBJ->animation_at[slot], K19_AT_STEP);
    (void)MariaObjectNextState(slot);
    return slot;
}

void abi_MariaKind19Fall(void)
{
    cpu.x = MariaKind19Fall();
}


/*
 * @routine 01E4:351 MariaKind19WaitLast
 * @run 6E:DB51
 * WHAT IT DOES: Kind 19's state 4: waits until slot 14 is in state 4 too, then its next state.
 * HOW: OBJ_STATE of slot 14; the tail JMP to MariaObjectNextState, or MariaKind19Fall's RTS.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaKind19WaitLast(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    if (RD8(OBJ->state[SLOT_LAST]) == K19_LAST_STATE) {
        (void)MariaObjectNextState(slot);
    }
    return slot;
}

void abi_MariaKind19WaitLast(void)
{
    cpu.x = MariaKind19WaitLast();
}


/*
 * @routine 01E4:35D MariaKind19End
 * @run 6E:DB5D
 * WHAT IT DOES: Kind 19's state 5: when its animation has stopped, time back to normal, the fade's count 2, and it is
 * cleared.
 * HOW: MariaObjectAnimationRunning's Z; the stores; ClearObject by the tail JMP.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaKind19End(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    AnimationStep running;

    JSR_AT(0xDB62, running = MariaObjectAnimationRunning(slot));
    if (!animation_z(running)) {
        return slot;
    }
    WR8(PVARS->time_slow_mode, 0);
    WR8(ZP->fade_count, K19_FADE);
    ClearObject(slot);
    return slot;
}

void abi_MariaKind19End(void)
{
    cpu.x = MariaKind19End();
}


/*
 * @routine 01E4:36F MariaObjectAimAtPlace
 * @run 6E:DB6F
 * WHAT IT DOES: Turns a kind 19 object toward its place (MariaKind19TargetsX and Y by slot less 5) by up to 8 a frame
 * (its angle in OBJ_FLY_ANGLE, kept a multiple of 8), and gives it speed $0100 along it.
 * HOW: The place less its own X and Y into zTemp00-03; AngleFromDelta, TurnAngleToward with step 8, SetVelocityFromAngle
 * by the tail JMP (the kernel's vectors at $404E, $406C and $4048).
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its one caller (MariaKind19Aim) goes on to MariaObjectApplyVelocity, which
 * takes X only.
 */
void MariaObjectAimAtPlace(uint8_t slot)
{
    uint8_t index = (uint8_t)(slot - SLOT_FIRST);
    uint8_t value, angle;
    Sum s;
    TurnAngleResult turned;

    value = TBL8(MariaKind19TargetsX, index);
    s = sub_bytes(value, RD8(OBJ->x_lo[slot]), true);
    WR8(ZP->temp00, s.value);
    WR8(ZP->temp01, sub_bytes(0, RD8(OBJ->x_hi[slot]), s.carry).value);
    value = TBL8(MariaKind19TargetsY, index);
    s = sub_bytes(value, RD8(OBJ->y_lo[slot]), true);
    WR8(ZP->temp02, s.value);
    WR8(ZP->temp03, sub_bytes(0, RD8(OBJ->y_hi[slot]), s.carry).value);
    JSR_AT(0xDB95, angle = AngleFromDelta().a);
    WR8(ZP->temp02, angle);
    WR8(ZP->temp00, K19_TURN);
    value = RD8(OBJ->fly_angle[slot]);
    WR8(ZP->temp01, value);
    JSR_AT(0xDBA3, turned = TurnAngleToward());
    angle = (uint8_t)((turned.equal ? turned.angle : turned.last.value) & K19_ANGLE_MASK);
    WR8(OBJ->fly_angle[slot], angle);
    push8(angle);
    WR8(ZP->temp00, 0);
    WR8(ZP->temp01, K19_SPEED_HI);
    angle = pull8();
    (void)SetVelocityFromAngle(angle, slot);
}

void abi_MariaObjectAimAtPlace(void)
{
    MariaObjectAimAtPlace(cpu.x);
}
