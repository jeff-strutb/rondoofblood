/*
 * Maria's hit (state 9, 01DF in bank $6D): its start by the state she was hit in (MariaHurtByState), the hit's
 * effects by bits 4 to 6 of OBJ_HIT_TAKEN, the throws of kinds 3 and 4, and the steps by OBJ_SUBSTATE
 * (MariaHurtSteps): start, the slide, knocked up, resume, down, thrown, thrown and landed. Richter's are in
 * richter_hurt.c; hers have her own numbers and, from the hold (PlayerHeld), a landing on a marked floor that never
 * returns (MariaHurtHeldLanding).
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "maria.h"

enum {
    OBJECT_PLAYER = 0, SLOT_SEQUENCE = 0x0F,
    HIT_KIND_MASK = 0x07, HIT_LOW_MASK = 0x03, HIT_KIND_THREE = 3, HIT_KIND_FOUR = 4, HIT_KIND_FIVE = 5,
    HIT_KIND_SPIKE = 6, HIT_KIND_SPIKE_AS = 2,
    HIT_HOLD = 0x10, HIT_HELD = 0x20, HIT_SLOW = 0x40, HIT_SOUNDLESS = 0x60,
    STATE_CROUCH = 2,
    STEP_KNOCKED = 2, STEP_RESUME = 3, STEP_DOWN = 6, STEP_SLIDE = 1, STEP_SLIDE_LOW = 0x0B, STEP_THROWN = 7,
    STEP_THROWN_FAR = 9, STEP_HOLD_STEP = 1, STEP_HOLD_STEP_B = 5,
    ANIMATION_KNOCKED = 0x22, ANIMATION_DOWN = 0x1A, ANIMATION_THROWN = 0x1B, ANIMATION_THROWN_LAND = 0x1D,
    ANIMATION_THROWN_HELD = 0x24, FRAME_SLIDE = 0x16, FRAME_CLIMB_HIT = 0x2C, FRAME_CROUCHED = 0x1B,
    SLIDE_FRAMES = 8, CLIMB_HIT_FRAMES = 0x20, HOLD_STOPPED = 0xFF,
    KNOCK_VY_HI = 0xFC, AIR_VY_HI = 0xFE, CLIMB_FIVE_VY_HI = 0xFB, THROW_VY_LO = 0x50, THROW_GROUND_VY_HI = 0xFC,
    THROW_AIR_VY_HI = 0xFE, THROW_FOUR_VY_HI = 0xF9, THROW_FOUR_VX_LO = 0x80, THROW_FOUR_VX_HI = 0x04,
    LAND_VY_HI = 7, HELD_VY_HI = 2,
    SOUND_HIT = 0x66, SOUND_HOLD = 0x12, SOUND_SLOW = 0x24, SOUND_THROW = 0x67, SOUND_LANDED = 2, SOUND_LAND_HURT = 0x4A,
    SCRIPT_HOLD = 0x0A, SCRIPT_HELD = 1, SCRIPT_SLOW = 0x1C, HOLD_KIND = 1, HOLD_TIMER = 0x0A,
    SLOW_TIMER_LO = 0xFF, SLOW_TIMER_HI = 1, THROWN_LAND_EVERY = 0x07,
    HURT_FROM_STAND = 0xB36C, HURT_FROM_CROUCH = 0xB3A4, HURT_IN_AIR = 0xB3C8, HURT_WHILE_CLIMBING = 0xB3E4,
    HURT_KNOCK_UP = 0xB37C, HURT_FROM_ITEM4 = 0xB360, HURT_FROM_SEQUENCE = 0xB365,
    STEP_START_AT = 0xB2F3, STEP_SLIDE_START_AT = 0xB61D, STEP_KNOCKED_AT = 0xB593, STEP_RESUME_AT = 0xB657,
    STEP_DOWN_AT = 0xB68A, STEP_THROWN_AT = 0xB50D, STEP_LANDED_AT = 0xB56E, STEP_SLIDE_AT = 0xB61F
};

#define MariaHurtByState_TBL MariaHurtByState
#define MariaHurtThrowKinds_TBL MariaHurtThrowKinds
#define MariaThrowSpeedsX_TBL MariaThrowSpeedsX
#define MariaThrownLandSpeedsX_TBL MariaThrownLandSpeedsX
#define MariaKnockSpeeds_TBL MariaKnockSpeeds
#define MariaHurtSteps_TBL MariaHurtSteps

/*
 * What callers read: after her state frame nothing; inside, nothing these leave either (each JSR's caller loads A
 * next or ends). The shared probes' Z is read from their exit shims (SHIM_EXIT, maria.h).
 */

static void hurt_crouch(void);

/* The floor check, then the solid read under its column: true, with the column, when she stands on it. */
static bool floor_solid(uint16_t ret_floor, uint16_t ret_solid, uint8_t *column)
{
    FloorResult floor;
    ColumnRead solid;

    JSR_AT(ret_floor, floor = MariaFloorCheck());
    if (floor.how == FLOOR_NONE) {
        return false;
    }
    *column = floor.column;
    JSR_AT(ret_solid, solid = MariaSolidUnderColumn(floor.column));
    return solid_answer(solid) == 0;                  /* BEQ on its answer: the AND #$81, or the LDA #$00 */
}

/* A JMP (table,X) to a word none of these: its code, entered as the jump leaves the processor. */
static void jump_elsewhere(uint16_t target, uint8_t value)
{
    uint8_t doubled = (uint8_t)(value << 1);

    cpu.a = doubled;
    cpu.x = doubled;
    abi_nz(doubled);
    abi_flag(P_C, (value & 0x80) != 0);
    run_routine(target);
}


/*
 * @routine 01DF:288 MariaStateHurt
 * @run 6D:B288
 * WHAT IT DOES: State 9, the hit's reaction: the step's handler from MariaHurtSteps.
 * HOW: MariaStepIndex, then the JMP (table,X).
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaStateHurt(void)
{
    uint8_t step, doubled, lo;
    uint16_t target;

    JSR_AT(0xB28B, step = MariaStepIndex());
    doubled = (uint8_t)(step << 1);
    lo = TBL8(MariaHurtSteps, doubled);
    target = (uint16_t)(lo | (TBL8(MariaHurtSteps, doubled + 1) << 8));
    switch (target) {
    case STEP_START_AT:
        MariaHurtStart();
        break;
    case STEP_SLIDE_START_AT:
        MariaHurtSlideStart();
        break;
    case STEP_KNOCKED_AT:
        MariaHurtKnocked();
        break;
    case STEP_RESUME_AT:
        MariaHurtResume();
        break;
    case STEP_DOWN_AT:
        MariaHurtDownStep();
        break;
    case STEP_THROWN_AT:
        MariaHurtThrown();
        break;
    case STEP_LANDED_AT:
        MariaHurtThrownLanded();
        break;
    case STEP_SLIDE_AT:
        MariaHurtSlide();
        break;
    default:
        jump_elsewhere(target, step);
        break;
    }
}

void abi_MariaStateHurt(void)
{
    MariaStateHurt();
}


/*
 * @routine 01DF:2A6 MariaHurtSide
 * @run 6D:B2A6
 * WHAT IT DOES: Says which way the hit knocks her (OBJ_KNOCK_RIGHT): a spike (kind 6, made kind 2) the way she faces;
 * kind 4 to the right; else away from the object that hit her (OBJ_HIT_BY_SLOT) by its X; and OBJ_KNOCK_FORWARD 1 when
 * that is the way she faces.
 * HOW: The kind in bits 0 to 2 of OBJ_HIT_TAKEN; the hitter's X high byte's sign, or its X low against hers.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read (each loads A or calls next).
 */
void MariaHurtSide(void)
{
    uint8_t value, slot, mine;

    value = RD8(OBJ->facing_left[OBJECT_PLAYER]);
    WR8(OBJ->knock_right[OBJECT_PLAYER], value);
    if ((RD8(OBJ->hit_taken[OBJECT_PLAYER]) & HIT_KIND_MASK) == HIT_KIND_SPIKE) {
        WR8(OBJ->hit_taken[OBJECT_PLAYER], HIT_KIND_SPIKE_AS);
    } else {
        WR8(OBJ->knock_right[OBJECT_PLAYER], 0);
        if ((RD8(OBJ->hit_taken[OBJECT_PLAYER]) & HIT_KIND_MASK) == HIT_KIND_FOUR) {
            INC8(OBJ->knock_right[OBJECT_PLAYER]);
        } else {
            slot = RD8(OBJ->hit_by_slot[OBJECT_PLAYER]);
            value = RD8(OBJ->x_hi[slot]);
            if (value != 0) {
                if (value & 0x80) {
                    INC8(OBJ->knock_right[OBJECT_PLAYER]);
                }
            } else {
                value = RD8(OBJ->x_lo[slot]);
                mine = RD8(OBJ->x_lo[OBJECT_PLAYER]);
                if (value < mine) {
                    INC8(OBJ->knock_right[OBJECT_PLAYER]);
                }
            }
        }
    }
    value = RD8(OBJ->knock_right[OBJECT_PLAYER]);
    value ^= RD8(OBJ->facing_left[OBJECT_PLAYER]);
    WR8(OBJ->knock_forward[OBJECT_PLAYER], (uint8_t)(value & 0x01));
}

void abi_MariaHurtSide(void)
{
    MariaHurtSide();
}


/*
 * @routine 01DF:2F3 MariaHurtStart
 * @run 6D:B2F3
 * WHAT IT DOES: The hit's step 0: stands her on a floor at her Y or a pixel below if there is one; clears the pad's
 * forced presses, the attack's outcome, the hold and the slowing; says which way she is knocked; kinds 3 and 4 throw
 * her; else she stops and the hit's start by the state she was in runs (MariaHurtByState).
 * HOW: MariaReadColumns and MariaFloorCheck (INC of her Y between), MariaLandOnFloor; MariaPadForcesOff; MariaHurtSide;
 * the JMPs to MariaHurtKindThree and MariaHurtKindFour; MariaStopMoving; OBJ_STATE_BEFORE_HIT doubled, the JMP
 * (table,X).
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaHurtStart(void)
{
    FloorResult floor;
    uint8_t kind, state, doubled, lo;
    uint16_t target;
    bool land = true;

    JSR_AT(0xB2F6, (void)MariaReadColumns());
    JSR_AT(0xB2F9, floor = MariaFloorCheck());
    if (floor.how == FLOOR_NONE) {
        INC8(OBJ->y_lo[OBJECT_PLAYER]);
        JSR_AT(0xB301, (void)MariaReadColumns());
        JSR_AT(0xB304, floor = MariaFloorCheck());
        land = floor.how != FLOOR_NONE;
    }
    if (land) {
        JSR_AT(0xB309, (void)MariaLandOnFloor());
    }
    JSR_AT(0xB30C, MariaPadForcesOff());
    WR8(PVARS->attack_kind, 0);
    WR8(PVARS->held, 0);
    WR8(PVARS->held_count, 0);
    WR8(PVARS->slow_timer_lo, 0);
    WR8(PVARS->slow_timer_hi, 0);
    JSR_AT(0xB31E, MariaHurtSide());
    kind = (uint8_t)(RD8(OBJ->hit_taken[OBJECT_PLAYER]) & HIT_KIND_MASK);
    if (kind == HIT_KIND_THREE) {
        MariaHurtKindThree();
        return;
    }
    if (kind == HIT_KIND_FOUR) {
        MariaHurtKindFour();
        return;
    }
    JSR_AT(0xB334, MariaStopMoving());
    state = RD8(OBJ->state_before_hit[OBJECT_PLAYER]);
    doubled = (uint8_t)(state << 1);
    lo = TBL8(MariaHurtByState, doubled);
    target = (uint16_t)(lo | (TBL8(MariaHurtByState, doubled + 1) << 8));
    switch (target) {
    case HURT_FROM_STAND:
        MariaHurtFromStand();
        break;
    case HURT_FROM_CROUCH:
        MariaHurtFromCrouch();
        break;
    case HURT_IN_AIR:
        MariaHurtInAir();
        break;
    case HURT_WHILE_CLIMBING:
        MariaHurtWhileClimbing();
        break;
    case HURT_KNOCK_UP:
        MariaHurtKnockUp();
        break;
    case HURT_FROM_ITEM4:
        MariaHurtFromItem4();
        break;
    case HURT_FROM_SEQUENCE:
        MariaHurtFromSequence();
        break;
    default:
        jump_elsewhere(target, state);
        break;
    }
}

void abi_MariaHurtStart(void)
{
    MariaHurtStart();
}


/*
 * @routine 01DF:360 MariaHurtFromItem4
 * @run 6D:B360
 * WHAT IT DOES: A hit in item 4's state ($10): item 4 ended (MariaClearSlot5AsKind9), then knocked up.
 * HOW: MariaClearSlot5AsKind9, then a branch to MariaHurtKnockUp.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaHurtFromItem4(void)
{
    JSR_AT(0xB363, MariaClearSlot5AsKind9());
    MariaHurtKnockUp();
}

void abi_MariaHurtFromItem4(void)
{
    MariaHurtFromItem4();
}


/*
 * @routine 01DF:365 MariaHurtFromSequence
 * @run 6D:B365
 * WHAT IT DOES: A hit in her pad sequence's move (state $11): its object in slot 15 emptied, then knocked up.
 * HOW: ClearObject, then a branch to MariaHurtKnockUp.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaHurtFromSequence(void)
{
    JSR_AT(0xB36A, ClearObject(SLOT_SEQUENCE));
    MariaHurtKnockUp();
}

void abi_MariaHurtFromSequence(void)
{
    MariaHurtFromSequence();
}


/*
 * @routine 01DF:36C MariaHurtFromStand
 * @run 6D:B36C
 * WHAT IT DOES: A hit while standing or walking: knocked up at step 1 or unless the hit's low bits are 1; then down.
 * HOW: OBJ_STEP_BEFORE_HIT and bits 0 and 1 of OBJ_HIT_TAKEN; on into MariaHurtKnockUp or the JMP to MariaHurtDown.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaHurtFromStand(void)
{
    if (RD8(OBJ->step_before_hit[OBJECT_PLAYER]) != STEP_HOLD_STEP
        && (RD8(OBJ->hit_taken[OBJECT_PLAYER]) & HIT_LOW_MASK) == 1) {
        MariaHurtDown();
        return;
    }
    MariaHurtKnockUp();
}

void abi_MariaHurtFromStand(void)
{
    MariaHurtFromStand();
}


/*
 * @routine 01DF:37C MariaHurtKnockUp
 * @run 6D:B37C
 * WHAT IT DOES: Knocks her up: step 2, animation $22 (plus OBJ_KNOCK_FORWARD), Y speed $FC00, then the hit's sound and
 * effects.
 * HOW: MariaSetAnimation, the stores, the JMP to MariaHitSoundAndEffects.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read (each loads A next, or ends her state's frame).
 */
void MariaHurtKnockUp(void)
{
    uint8_t animation;

    WR8(OBJ->substate[OBJECT_PLAYER], STEP_KNOCKED);
    animation = (uint8_t)(ANIMATION_KNOCKED + RD8(OBJ->knock_forward[OBJECT_PLAYER]));
    JSR_AT(0xB38A, (void)MariaSetAnimation(animation));
    WR8(OBJ->vy_lo[OBJECT_PLAYER], 0);
    WR8(OBJ->vy_hi[OBJECT_PLAYER], KNOCK_VY_HI);
    MariaHitSoundAndEffects();
}

void abi_MariaHurtKnockUp(void)
{
    MariaHurtKnockUp();
}


/*
 * @routine 01DF:397 MariaHurtDown
 * @run 6D:B397
 * WHAT IT DOES: Puts her down: step 6 with animation $1A, then the hit's sound and effects.
 * HOW: MariaSetAnimation, the JMP to MariaHitSoundAndEffects.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaHurtDown(void)
{
    WR8(OBJ->substate[OBJECT_PLAYER], STEP_DOWN);
    JSR_AT(0xB3A1, (void)MariaSetAnimation(ANIMATION_DOWN));
    MariaHitSoundAndEffects();
}

void abi_MariaHurtDown(void)
{
    MariaHurtDown();
}


/*
 * @routine 01DF:3A4 MariaHurtFromCrouch
 * @run 6D:B3A4
 * WHAT IT DOES: A hit while crouched: knocked up unless at step 0; otherwise a slide, step $0B when the hit's low bits
 * are 1 else step 1, frame $16 for 8 frames; then the hit's sound and effects.
 * HOW: OBJ_STEP_BEFORE_HIT and bits 0 and 1 of OBJ_HIT_TAKEN; the JMPs to MariaHurtKnockUp and MariaHitSoundAndEffects.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaHurtFromCrouch(void)
{
    if (RD8(OBJ->step_before_hit[OBJECT_PLAYER]) != 0) {
        MariaHurtKnockUp();
        return;
    }
    WR8(OBJ->substate[OBJECT_PLAYER],
        (RD8(OBJ->hit_taken[OBJECT_PLAYER]) & HIT_LOW_MASK) == 1 ? STEP_SLIDE_LOW : STEP_SLIDE);
    WR8(OBJ->frame[OBJECT_PLAYER], FRAME_SLIDE);
    WR8(OBJ->hit_frames[OBJECT_PLAYER], SLIDE_FRAMES);
    MariaHitSoundAndEffects();
}

void abi_MariaHurtFromCrouch(void)
{
    MariaHurtFromCrouch();
}


/*
 * @routine 01DF:3C8 MariaHurtInAir
 * @run 6D:B3C8
 * WHAT IT DOES: A hit in the air, on the ledge ahead or in the hit's own state: knocked up, at Y speed $FE00.
 * HOW: MariaHurtKnockUp, then the speed.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaHurtInAir(void)
{
    JSR_AT(0xB3CB, MariaHurtKnockUp());
    WR8(OBJ->vy_lo[OBJECT_PLAYER], 0);
    WR8(OBJ->vy_hi[OBJECT_PLAYER], AIR_VY_HI);
}

void abi_MariaHurtInAir(void)
{
    MariaHurtInAir();
}


/*
 * @routine 01DF:3D6 MariaHurtClimbKindFive
 * @run 6D:B3D6
 * WHAT IT DOES: A hit of kind 5 on the ledge behind her: knocked up, at Y speed $FB00.
 * HOW: MariaHurtKnockUp, then the speed.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaHurtClimbKindFive(void)
{
    JSR_AT(0xB3D9, MariaHurtKnockUp());
    WR8(OBJ->vy_lo[OBJECT_PLAYER], 0);
    WR8(OBJ->vy_hi[OBJECT_PLAYER], CLIMB_FIVE_VY_HI);
}

void abi_MariaHurtClimbKindFive(void)
{
    MariaHurtClimbKindFive();
}


/*
 * @routine 01DF:3E4 MariaHurtWhileClimbing
 * @run 6D:B3E4
 * WHAT IT DOES: A hit on the ledge behind her (states 7 and 8): kind 5 as MariaHurtClimbKindFive; else frame $2C for
 * $20 frames, step 3, then the hit's sound and effects.
 * HOW: The kind; the stores; a branch into MariaHitSoundAndEffects.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaHurtWhileClimbing(void)
{
    if ((RD8(OBJ->hit_taken[OBJECT_PLAYER]) & HIT_KIND_MASK) == HIT_KIND_FIVE) {
        MariaHurtClimbKindFive();
        return;
    }
    WR8(OBJ->hit_frames[OBJECT_PLAYER], CLIMB_HIT_FRAMES);
    WR8(OBJ->frame[OBJECT_PLAYER], FRAME_CLIMB_HIT);
    WR8(OBJ->substate[OBJECT_PLAYER], STEP_RESUME);
    MariaHitSoundAndEffects();
}

void abi_MariaHurtWhileClimbing(void)
{
    MariaHurtWhileClimbing();
}


/*
 * @routine 01DF:3FE MariaHitSoundAndEffects
 * @run 6D:B3FE
 * WHAT IT DOES: Sound $66 for a hit with neither bit 5 nor bit 6 of OBJ_HIT_TAKEN, then the hit's effects.
 * HOW: TST, SoundCommand, and on into MariaHitEffects.
 * WAITS: no.
 * Entry: nothing (the X and Y SoundCommand pushes and pulls back are not game state). Exit: nothing its callers
 * read.
 */
void MariaHitSoundAndEffects(void)
{
    if ((RD8(OBJ->hit_taken[OBJECT_PLAYER]) & HIT_SOUNDLESS) == 0) {
        JSR_AT(0xB409, (void)SoundCommand(SOUND_HIT, 0, 0));
    }
    MariaHitEffects();
}

void abi_MariaHitSoundAndEffects(void)
{
    MariaHitSoundAndEffects();
}


/*
 * @routine 01DF:409 MariaHitEffects
 * @run 6D:B409
 * WHAT IT DOES: What a hit does besides hurting, by bits 4 to 6 of OBJ_HIT_TAKEN, the first set of them: bit 4 empties
 * slots 1 and 2 and makes them kind 1 (slot 1's timer $0A), script $0A; bit 5 the hold (sound $12, PlayerHeld counted
 * up), script 1; bit 6 the slowing (sound $24, PlayerSlowTimer $01FF), script $1C. The hit is cleared.
 * HOW: TST of OBJ_HIT_TAKEN; ClearObject, SoundCommand; the tail JMP to MariaStartHitScript.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaHitEffects(void)
{
    uint8_t script;

    if (RD8(OBJ->hit_taken[OBJECT_PLAYER]) & HIT_HOLD) {
        JSR_AT(0xB424, ClearObject(1));
        JSR_AT(0xB428, ClearObject(2));
        WR8(OBJ->kind[1], HOLD_KIND);
        WR8(OBJ->kind[2], HOLD_KIND);
        WR8(OBJ->anim_timer[1], HOLD_TIMER);
        script = SCRIPT_HOLD;
    } else if (RD8(OBJ->hit_taken[OBJECT_PLAYER]) & HIT_HELD) {
        JSR_AT(0xB442, (void)SoundCommand(SOUND_HOLD, 0, 0));
        INC8(PVARS->held);
        script = SCRIPT_HELD;
    } else if (RD8(OBJ->hit_taken[OBJECT_PLAYER]) & HIT_SLOW) {
        JSR_AT(0xB44E, (void)SoundCommand(SOUND_SLOW, 0, 0));
        WR8(PVARS->slow_timer_lo, SLOW_TIMER_LO);
        WR8(PVARS->slow_timer_hi, SLOW_TIMER_HI);
        script = SCRIPT_SLOW;
    } else {
        WR8(OBJ->hit_taken[OBJECT_PLAYER], 0);
        return;
    }
    WR8(OBJ->hit_taken[OBJECT_PLAYER], 0);
    MariaStartHitScript(script);
}

void abi_MariaHitEffects(void)
{
    MariaHitEffects();
}

/* $B489 on: the throw's X speed by the side, its animation, step `step`, the throw's sound, the effects. */
static void throw_tail(uint8_t step, uint16_t ret_animation, uint16_t ret_sound)
{
    uint8_t animation;

    animation = (uint8_t)(ANIMATION_THROWN + RD8(OBJ->knock_forward[OBJECT_PLAYER]));
    JSR_AT(ret_animation, (void)MariaSetAnimation(animation));
    WR8(OBJ->substate[OBJECT_PLAYER], step);
    WR8(PVARS->may_leave_top, 0);
    JSR_AT(ret_sound, (void)SoundCommand(SOUND_THROW, 0, 0));
    MariaHitEffects();
}


/*
 * @routine 01DF:45C MariaHurtKindThree
 * @run 6D:B45C
 * WHAT IT DOES: A hit of kind 3 throws her: stopped; in the air up at $FE50, else (item 4's state ended first)
 * lifted three pixels and up at $FC50; across by MariaThrowSpeedsX; animation $1B (plus OBJ_KNOCK_FORWARD), step 7,
 * she may not leave the top; sound $67, the hit's effects.
 * HOW: MariaStopMoving, MariaHurtThrowKinds by the state she was hit in, MariaClearSlot5AsKind9, MariaLiftThree;
 * MariaSetAnimation, SoundCommand, the JMP to MariaHitEffects.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaHurtKindThree(void)
{
    uint8_t kind, index;

    JSR_AT(0xB45F, MariaStopMoving());
    kind = TBL8(MariaHurtThrowKinds, RD8(OBJ->state_before_hit[OBJECT_PLAYER]));
    if (kind != 0 && kind != 2) {
        WR8(OBJ->vy_lo[OBJECT_PLAYER], THROW_VY_LO);
        WR8(OBJ->vy_hi[OBJECT_PLAYER], THROW_AIR_VY_HI);
    } else {
        if (kind == 2) {
            JSR_AT(0xB46E, MariaClearSlot5AsKind9());
        }
        JSR_AT(0xB47F, MariaLiftThree());
        WR8(OBJ->vy_lo[OBJECT_PLAYER], THROW_VY_LO);
        WR8(OBJ->vy_hi[OBJECT_PLAYER], THROW_GROUND_VY_HI);
    }
    index = (uint8_t)(RD8(OBJ->knock_right[OBJECT_PLAYER]) << 1);
    WR8(OBJ->vx_lo[OBJECT_PLAYER], TBL8(MariaThrowSpeedsX, index));
    WR8(OBJ->vx_hi[OBJECT_PLAYER], TBL8(MariaThrowSpeedsX, index + 1));
    throw_tail(STEP_THROWN, 0xB4A3, 0xB4B0);
}

void abi_MariaHurtKindThree(void)
{
    MariaHurtKindThree();
}


/*
 * @routine 01DF:4C8 MariaHurtKindFour
 * @run 6D:B4C8
 * WHAT IT DOES: A hit of kind 4 throws her to the right: stopped (item 4's state ended first), up at $F900, lifted
 * three pixels, right at $0480; animation $1B (plus OBJ_KNOCK_FORWARD), step 9, she may not leave the top; sound $67,
 * the hit's effects.
 * HOW: As MariaHurtKindThree.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaHurtKindFour(void)
{
    WR8(OBJ->knock_right[OBJECT_PLAYER], 1);
    JSR_AT(0xB4D0, MariaStopMoving());
    if (TBL8(MariaHurtThrowKinds, RD8(OBJ->state_before_hit[OBJECT_PLAYER])) == 2) {
        JSR_AT(0xB4DD, MariaClearSlot5AsKind9());
    }
    WR8(OBJ->vy_lo[OBJECT_PLAYER], 0);
    WR8(OBJ->vy_hi[OBJECT_PLAYER], THROW_FOUR_VY_HI);
    JSR_AT(0xB4EA, MariaLiftThree());
    WR8(OBJ->vx_lo[OBJECT_PLAYER], THROW_FOUR_VX_LO);
    WR8(OBJ->vx_hi[OBJECT_PLAYER], THROW_FOUR_VX_HI);
    throw_tail(STEP_THROWN_FAR, 0xB4FD, 0xB50A);
}

void abi_MariaHurtKindFour(void)
{
    MariaHurtKindFour();
}


/*
 * @routine 01DF:50D MariaHurtThrown
 * @run 6D:B50D
 * WHAT IT DOES: The throw's steps 7 and 9: on the map's first screen and falling, lands on a floor her column stands on
 * (her Y up by its row, no Y speed, slots 1 and 2 as kind 5; animation $1D with sound 2 when her animation has
 * stopped, else $24; the next step and the landing's X speed); else the bit-3 burst; light gravity and her animation.
 * HOW: MariaReadColumns, MariaFloorCheck, MariaSolidUnderColumn; MariaReplaceSlotsOneTwoKind5, SoundCommand,
 * MariaSetAnimation, MariaThrownLandSpeedsX; MariaCheckBit3Under, MariaGravityLight and the tail JMP to
 * MariaAnimationTick.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaHurtThrown(void)
{
    uint8_t column = 0, value, index, animation;

    JSR_AT(0xB510, (void)MariaReadColumns());
    if (RD8(OBJ->y_hi[OBJECT_PLAYER]) == 0 && !(RD8(OBJ->vy_hi[OBJECT_PLAYER]) & 0x80)) {
        if (floor_solid(0xB51D, 0xB522, &column)) {
            value = RD8(OBJ->y_lo[OBJECT_PLAYER]);
            WR8(OBJ->y_lo[OBJECT_PLAYER], (uint8_t)(value - RD8(PVARS->column_row[column])));
            WR8(OBJ->vy_lo[OBJECT_PLAYER], 0);
            WR8(OBJ->vy_hi[OBJECT_PLAYER], 0);
            JSR_AT(0xB537, MariaReplaceSlotsOneTwoKind5());
            if (RD8(OBJ->hurt_timer[OBJECT_PLAYER]) == HOLD_STOPPED) {
                JSR_AT(0xB543, (void)SoundCommand(SOUND_LANDED, column, 0));
                animation = ANIMATION_THROWN_LAND;
            } else {
                animation = ANIMATION_THROWN_HELD;
            }
            JSR_AT(0xB555, (void)MariaSetAnimation(animation));
            INC8(OBJ->substate[OBJECT_PLAYER]);
            index = (uint8_t)(RD8(OBJ->knock_right[OBJECT_PLAYER]) << 1);
            WR8(OBJ->vx_lo[OBJECT_PLAYER], TBL8(MariaThrownLandSpeedsX, index));
            WR8(OBJ->vx_hi[OBJECT_PLAYER], TBL8(MariaThrownLandSpeedsX, index + 1));
            return;
        }
        JSR_AT(0xB54A, MariaCheckBit3Under());
    }
    JSR_AT(0xB54D, MariaGravityLight());
    (void)MariaAnimationTick();
}

void abi_MariaHurtThrown(void)
{
    MariaHurtThrown();
}


/*
 * @routine 01DF:56E MariaHurtThrownLanded
 * @run 6D:B56E
 * WHAT IT DOES: The throw's steps 8 and $0A: slots 1 and 2 as kind 5 every eighth frame; with a floor under her or a
 * pixel below, while her animation runs nothing more, and when it has stopped the hit ends in a crouch; with none, back
 * to the step before.
 * HOW: TST of zWaveCounter, MariaReplaceSlotsOneTwoKind5; MariaReadColumns and MariaFloorCheck (INC of her Y between);
 * MariaAnimationWait, which ends the step while it runs, then the JMP to the crouch's end ($B63B); DEC of the step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaHurtThrownLanded(void)
{
    FloorResult floor;
    AnimationWaitEnd wait;

    if ((RD8(ZP->wave_counter) & THROWN_LAND_EVERY) == 0) {
        JSR_AT(0xB576, MariaReplaceSlotsOneTwoKind5());
    }
    JSR_AT(0xB579, (void)MariaReadColumns());
    JSR_AT(0xB57C, floor = MariaFloorCheck());
    if (floor.how == FLOOR_NONE) {
        INC8(OBJ->y_lo[OBJECT_PLAYER]);
        JSR_AT(0xB584, (void)MariaReadColumns());
        JSR_AT(0xB587, floor = MariaFloorCheck());
        if (floor.how == FLOOR_NONE) {
            DEC8(OBJ->substate[OBJECT_PLAYER]);
            return;
        }
    }
    jsr_push(0xB58C);
    wait = MariaAnimationWait();
    if (wait.dropped) {
        return;
    }
    jsr_pop();
    hurt_crouch();
}

void abi_MariaHurtThrownLanded(void)
{
    MariaHurtThrownLanded();
}

/* $B5D5 on: the companions replaced, the hurt landing's sound. */
static void knocked_landed(void)
{
    JSR_AT(0xB5D8, MariaReplaceSlotsOneTwoKind5());
    (void)SoundCommand(SOUND_LAND_HURT, 0, 0);
}


/*
 * @routine 01DF:593 MariaHurtKnocked
 * @run 6D:B593
 * WHAT IT DOES: The knock's steps 2, 4 and 5: her animation, the knock speed; rising, light gravity; falling, lands on
 * a floor her column stands on (held: Y speed $0200, the landing, slots 1 and 2 as kind 5 and sound $4A; else full fall
 * speed and MariaJumpLand), or on a marked floor; else the bit-3 burst and light gravity.
 * HOW: MariaAnimationTick, a BSR to MariaKnockSpeedX; MariaReadColumns, MariaFloorCheck, MariaSolidUnderColumn,
 * PlayerHeld; MariaJumpLand, MariaReplaceSlotsOneTwoKind5, SoundCommand; MariaOnMarkedFloor, MariaFeetOnMarkedFloor and
 * their hurt landings; MariaCheckBit3Under; the tail JMP to MariaGravityLight.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaHurtKnocked(void)
{
    MarkedFloor marked;
    uint8_t column = 0;
    bool feet;

    JSR_AT(0xB596, (void)MariaAnimationTick());
    JSR_AT(0xB598, MariaKnockSpeedX());
    if (!(RD8(OBJ->vy_hi[OBJECT_PLAYER]) & 0x80)) {
        JSR_AT(0xB5A0, (void)MariaReadColumns());
        if (floor_solid(0xB5A3, 0xB5A8, &column)) {
            if (RD8(PVARS->held) != 0) {
                WR8(OBJ->vy_hi[OBJECT_PLAYER], HELD_VY_HI);
                JSR_AT(0xB5D5, MariaJumpLand(column));
                knocked_landed();
                return;
            }
            WR8(OBJ->vy_hi[OBJECT_PLAYER], LAND_VY_HI);
            MariaJumpLand(column);
            return;
        }
        JSR_AT(0xB5BA, marked = MariaOnMarkedFloor());
        if (marked.how == FLOOR_MARKED || marked.how == FLOOR_MARKED_DOWN) {
            MariaHurtLandOnMarked();
            return;
        }
        JSR_AT(0xB5C2, feet = MariaFeetOnMarkedFloor());
        if (feet) {
            MariaHurtLandOnMarkedFeet();
            return;
        }
        JSR_AT(0xB5CA, MariaCheckBit3Under());
    }
    MariaGravityLight();
}

void abi_MariaHurtKnocked(void)
{
    MariaHurtKnocked();
}


/*
 * @routine 01DF:5DD MariaHurtLandOnMarked
 * @run 6D:B5DD
 * WHAT IT DOES: The knock lands on a marked floor: held, MariaHurtHeldLanding; else full fall speed and as
 * MariaLandOnMarked.
 * HOW: PlayerHeld; the JMP to MariaLandOnMarked.
 * WAITS: held, never ends.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaHurtLandOnMarked(void)
{
    if (RD8(PVARS->held) != 0) {
        MariaHurtHeldLanding();
        return;
    }
    WR8(OBJ->vy_hi[OBJECT_PLAYER], LAND_VY_HI);
    MariaLandOnMarked();
}

void abi_MariaHurtLandOnMarked(void)
{
    MariaHurtLandOnMarked();
}


/*
 * @routine 01DF:5EA MariaHurtLandOnMarkedFeet
 * @run 6D:B5EA
 * WHAT IT DOES: As MariaHurtLandOnMarked for marked ground under her feet: held, MariaHurtHeldLandingFeet; else full
 * fall speed and as MariaLandOnMarkedFeet.
 * HOW: PlayerHeld; the JMP to MariaLandOnMarkedFeet.
 * WAITS: held, never ends.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaHurtLandOnMarkedFeet(void)
{
    if (RD8(PVARS->held) != 0) {
        MariaHurtHeldLandingFeet();
        return;
    }
    WR8(OBJ->vy_hi[OBJECT_PLAYER], LAND_VY_HI);
    MariaLandOnMarkedFeet();
}

void abi_MariaHurtLandOnMarkedFeet(void)
{
    MariaHurtLandOnMarkedFeet();
}


/*
 * @routine 01DF:5F7 MariaHurtHeldLanding
 * @run 6D:B5F7
 * WHAT IT DOES: The held landing on a marked floor. Where Richter's matching routine (in RichterHurtLandOnMarkedFeet)
 * calls his landing's sound, hers calls its own address: her Y speed's high byte 2, then a JSR to itself, without end.
 * HOW: LDA #2, STA OBJ_VY_HI, JSR $B5F7: each round makes the same store and pushes another return address ($B5FF);
 * the stack wraps in its page. The BRA after it is never reached.
 * The original JSRs to itself without end, filling the stack; the C loops in its place.
 * WAITS: never ends.
 * Entry: nothing. Exit: none: the JSR to itself never returns (an original-game loop; each pass pushes another
 * return).
 */
void MariaHurtHeldLanding(void)
{
    for (;;) {
        WR8(OBJ->vy_hi[OBJECT_PLAYER], HELD_VY_HI);
        jsr_push(0xB5FF);
    }
}

void abi_MariaHurtHeldLanding(void)
{
    MariaHurtHeldLanding();
}


/*
 * @routine 01DF:601 MariaHurtHeldLandingFeet
 * @run 6D:B601
 * WHAT IT DOES: The same for a marked floor under her feet: her Y speed's high byte 2, then the JSR to
 * MariaHurtHeldLanding, which never returns.
 * HOW: LDA #2, STA OBJ_VY_HI, JSR $B5F7.
 * WAITS: never ends.
 * Entry: nothing. Exit: none: its JSR to MariaHurtHeldLanding never returns.
 */
void MariaHurtHeldLandingFeet(void)
{
    WR8(OBJ->vy_hi[OBJECT_PLAYER], HELD_VY_HI);
    jsr_push(0xB609);
    MariaHurtHeldLanding();
}

void abi_MariaHurtHeldLandingFeet(void)
{
    MariaHurtHeldLandingFeet();
}


/*
 * @routine 01DF:60B MariaKnockSpeedX
 * @run 6D:B60B
 * WHAT IT DOES: Gives her the knock's X speed for the side the hit throws her to ($FF00 left, $0100 right).
 * HOW: MariaKnockSpeeds by OBJ_KNOCK_RIGHT doubled.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read (each loads A next).
 */
void MariaKnockSpeedX(void)
{
    uint8_t index = (uint8_t)(RD8(OBJ->knock_right[OBJECT_PLAYER]) << 1);

    WR8(OBJ->vx_lo[OBJECT_PLAYER], TBL8(MariaKnockSpeeds, index));
    WR8(OBJ->vx_hi[OBJECT_PLAYER], TBL8(MariaKnockSpeeds, index + 1));
}

void abi_MariaKnockSpeedX(void)
{
    MariaKnockSpeedX();
}


/*
 * @routine 01DF:61D MariaHurtSlideStart
 * @run 6D:B61D
 * WHAT IT DOES: The slide's first step: the knock speed, then as MariaHurtSlide.
 * HOW: A BSR to MariaKnockSpeedX, on into MariaHurtSlide.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaHurtSlideStart(void)
{
    JSR_AT(0xB61F, MariaKnockSpeedX());
    MariaHurtSlide();                                     /* on into it */
}

void abi_MariaHurtSlideStart(void)
{
    MariaHurtSlideStart();
}

/* $B63B on: crouched after the hit: frame $1B, the hold stopped, no speed, state 2 step 0. */
static void hurt_crouch(void)
{
    WR8(OBJ->frame[OBJECT_PLAYER], FRAME_CROUCHED);
    WR8(OBJ->hurt_timer[OBJECT_PLAYER], HOLD_STOPPED);
    JSR_AT(0xB648, MariaStopMoving());
    WR8(OBJ->state[OBJECT_PLAYER], STATE_CROUCH);
    WR8(OBJ->substate[OBJECT_PLAYER], 0);
}

/* MariaFloorCheck, once more a row lower: false (her fall begun) when neither found a floor. */
static bool floor_or_fall(uint16_t ret_floor, uint16_t ret_columns, uint16_t ret_again)
{
    FloorResult floor;

    JSR_AT(ret_floor, floor = MariaFloorCheck());
    if (floor.how != FLOOR_NONE) {
        return true;
    }
    INC8(OBJ->y_lo[OBJECT_PLAYER]);
    JSR_AT(ret_columns, (void)MariaReadColumns());
    JSR_AT(ret_again, floor = MariaFloorCheck());
    if (floor.how != FLOOR_NONE) {
        return true;
    }
    MariaToFall();
    return false;
}


/*
 * @routine 01DF:61F MariaHurtSlide
 * @run 6D:B61F
 * WHAT IT DOES: The slide's step (1 and $0B): falls if no floor is under her or a pixel below; else stands on it, and
 * when its frames run out the hit ends in a crouch.
 * HOW: MariaFloorCheck (MariaReadColumns before the second), MariaToFall by its JMP, MariaLandOnFloor; DEC of
 * OBJ_HIT_FRAMES.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaHurtSlide(void)
{
    if (!floor_or_fall(0xB622, 0xB62A, 0xB62D)) {
        return;
    }
    JSR_AT(0xB635, (void)MariaLandOnFloor());
    if (DEC8(OBJ->hit_frames[OBJECT_PLAYER]) != 0) {
        return;
    }
    hurt_crouch();
}

void abi_MariaHurtSlide(void)
{
    MariaHurtSlide();
}


/*
 * @routine 01DF:657 MariaHurtResume
 * @run 6D:B657
 * WHAT IT DOES: The hit's step 3: when its frames run out she is back in the state and step she was hit in, and at
 * step 1 or 5 back in her ledge's hold.
 * HOW: DEC of OBJ_HIT_FRAMES; OBJ_STATE_BEFORE_HIT and OBJ_STEP_BEFORE_HIT; the JMP to MariaClimbHold.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaHurtResume(void)
{
    uint8_t value, step;

    if (DEC8(OBJ->hit_frames[OBJECT_PLAYER]) != 0) {
        return;
    }
    value = RD8(OBJ->state_before_hit[OBJECT_PLAYER]);
    WR8(OBJ->state[OBJECT_PLAYER], value);
    step = RD8(OBJ->step_before_hit[OBJECT_PLAYER]);
    WR8(OBJ->substate[OBJECT_PLAYER], step);
    if (step == STEP_HOLD_STEP || step == STEP_HOLD_STEP_B) {
        MariaClimbHold();
    }
}

void abi_MariaHurtResume(void)
{
    MariaHurtResume();
}


/*
 * @routine 01DF:674 MariaHurtHoldFrame
 * @run 6D:B674
 * WHAT IT DOES: Runs the animation's time but keeps the frame she shows; stands her when it ends.
 * HOW: Her frame on the stack around MariaAnimationTick; OBJ_HURT_TIMER $FF ends it; the tail JMP to MariaStand.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaHurtHoldFrame(void)
{
    uint8_t frame = RD8(OBJ->frame[OBJECT_PLAYER]);

    push8(frame);
    JSR_AT(0xB67B, (void)MariaAnimationTick());
    WR8(OBJ->frame[OBJECT_PLAYER], pull8());
    if (RD8(OBJ->hurt_timer[OBJECT_PLAYER]) != HOLD_STOPPED) {
        return;
    }
    MariaStand();
}

void abi_MariaHurtHoldFrame(void)
{
    MariaHurtHoldFrame();
}


/*
 * @routine 01DF:68A MariaHurtDownStep
 * @run 6D:B68A
 * WHAT IT DOES: The step she is down in (6): falls if no floor is under her or a pixel below; else stands on it; held,
 * as MariaHurtHoldFrame; else when her animation has stopped she stands.
 * HOW: MariaFloorCheck (MariaReadColumns before the second), MariaToFall by its JMP, MariaLandOnFloor, PlayerHeld, a
 * branch to MariaHurtHoldFrame, MariaAnimationRunning, the JMP to MariaStand.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaHurtDownStep(void)
{
    AnimationStep running;

    if (!floor_or_fall(0xB68D, 0xB695, 0xB698)) {
        return;
    }
    JSR_AT(0xB6A0, (void)MariaLandOnFloor());
    if (RD8(PVARS->held) != 0) {
        MariaHurtHoldFrame();
        return;
    }
    JSR_AT(0xB6A8, running = MariaAnimationRunning());
    if (!animation_z(running)) {
        return;
    }
    MariaStand();
}

void abi_MariaHurtDownStep(void)
{
    MariaHurtDownStep();
}
