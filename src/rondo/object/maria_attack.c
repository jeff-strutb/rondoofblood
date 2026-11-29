/*
 * Maria's attack and her items (01DD, bank $6D): the attack button's three outcomes (PlayerAttackKind: an attack, an
 * item thrown, her pad sequence's move), the item crash from the ground or in the air and its phases, and the jump
 * and ledge hold the crash ends in.
 *
 * Her attack is an object: slot 3, or 4 when 3 is out, of kind 1, with sound 4. An item thrown is an object of the
 * item's number in slot 5 (8 when 5 is out); item 7 also takes an attack slot and an object of kind 7 in 5 to 14
 * that keeps the attack slot in OBJ_WORK_D; item 4 is a state of its own, $10. The item crash puts the item's crash
 * object in slot 5 (MariaCrashKinds), slows time (TimeSlowMode 2) and runs a frame handler by its kind.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "maria.h"

enum {
    OBJECT_PLAYER = 0, SLOT_ATTACK = 3, SLOT_ATTACK_2 = 4, SLOT_ITEM = 5, SLOT_ITEM_2 = 8, SLOT_ITEM4_EXTRA = 9,
    SLOT_SEQUENCE = 0x0F, SLOT_ITEM7_END = 0x0F,
    KIND_ATTACK = 1, KIND_ITEM7_PART = 7, KIND_ITEM4 = 4, KIND_ITEM4_EXTRA = 0x0C, KIND_SEQUENCE = 0x0A,
    SOUND_ATTACK = 4, SOUND_THROW = 0x69, SOUND_SEQUENCE = 0x6A,
    ITEM_FOUR = 4, ITEM_SEVEN = 7, ITEM4_HEARTS = 0x50, ITEM4_NONE = 2,
    STATE_STAND = 0, STATE_JUMP = 3, STATE_ITEM4 = 0x10, STATE_SEQUENCE = 0x11, STATE_CLIMB_FIRST = 5,
    STEP_ATTACK = 1, STEP_CRASH = 2, STEP_CRASH_AIR = 5,
    ANIMATION_ATTACK = 0x20, ANIMATION_CRASH = 0x2A, ANIMATION_CRASH_AIR = 0x2B, ANIMATION_SEQUENCE = 0x29,
    ANIMATION_ITEM4 = 0x26, ANIMATION_ITEM4_WALK = 0x27, ANIMATION_CRASH_RISE = 0x2C, ANIMATION_CRASH_LAND = 0x2D,
    ANIMATION_CRASH_TURN = 0x2F, ANIMATION_JUMP_UP = 0x0A, ANIMATION_JUMP_ACROSS = 0x0B,
    CRASH_KIND_BASE = 0x0D, CRASH_TIME_SLOW = 2, CRASH_FRAME_HELD = 0x52, CRASH_SCRIPT = 0x1B, CRASH_SIGNALLED = 2,
    TIMER_STOPPED = 0xFF, RECOVER_TIMER = 0x20, JUMP_VY_LO = 0x80, JUMP_VY_HI = 0xFC, LIFT_STEP = 3,
    ABOVE_THE_MAP = 0xFF, CRASH_RISE_ROWS = 0xF0,
    PAD_RIGHT = 0x20, PAD_LEFT = 0x80,
    CRASH_PHASE_WAIT = 0xA559, CRASH_PHASE_SIGNAL = 0xA56B, CRASH_PHASE_RISE = 0xA58B, CRASH_PHASE_LAND = 0xA5CD,
    CRASH_FRAME_B = 0xA5C0, CRASH_FRAME_A = 0xA54C, CRASH_FRAME_C = 0xA5AD, CRASH_FRAME_END = 0xA507,
    CRASH_FRAME_D = 0xA530
};

#define MariaCrashKinds_TBL MariaCrashKinds
#define MariaCrashSounds_TBL MariaCrashSounds
#define MariaItem4ByState_TBL MariaItem4ByState
#define MariaCrashHandlers_TBL MariaCrashHandlers
#define MariaCrashPhases_TBL MariaCrashPhases
#define MariaCrashPhasesB_TBL MariaCrashPhasesB
#define MariaWalkSpeeds_TBL MariaWalkSpeeds
#define MariaClimbFrames_TBL MariaClimbFrames
#define MariaClimbWork_TBL MariaClimbWork

/*
 * What callers read: after her state frame nothing (every caller writes A, X, Y and the flags first). Inside her code
 * MariaAttack's callers and MariaAttackSlot's branch on its Z, so those two (and the paths MariaAttack goes on into:
 * MariaSequenceMoveStart, MariaThrowItem) return it as `zero`; the rest return nothing.
 */

/* A JMP (table,X) to a word that is none of the dispatcher's own: its code, entered with X the doubled index. */
static void jump_elsewhere(uint16_t target, uint8_t doubled)
{
    cpu.x = doubled;
    cpu.a = doubled;
    abi_nz(doubled);
    run_routine(target);
}

/* ------------------------------------------------------------------------------------------------ the item crash */

/* $A37B on: the crash's animation, all speed gone, the crash object in slot 5 by the item, its sound, the phase and the
 * signal cleared, time slowed, the hit timer stopped, the pad's forced presses off. */
static void crash_start(uint8_t animation)
{
    uint8_t item, kind, index, sound;

    JSR_AT(0xA37E, (void)MariaSetAnimation(animation));
    JSR_AT(0xA381, MariaStopMoving());
    JSR_AT(0xA386, ClearObject(SLOT_ITEM));
    item = RD8(ZP->field93);
    kind = TBL8(MariaCrashKinds, item);
    WR8(OBJ->kind[SLOT_ITEM], kind);
    index = (uint8_t)(kind - CRASH_KIND_BASE);
    WR8(ZP->crash_kind, index);
    sound = TBL8(MariaCrashSounds, index);
    if (sound != 0) {
        JSR_AT(0xA39C, (void)SoundCommand(sound, index, 0));   /* X the kind; the Y SoundCommand pushes is not game state */
    }
    WR8(ZP->crash_phase, 0);
    WR8(ZP->fieldd2, 0);
    WR8(PVARS->time_slow_mode, CRASH_TIME_SLOW);
    WR8(OBJ->anim_timer[OBJECT_PLAYER], TIMER_STOPPED);
    MariaPadForcesOff();
}


/*
 * @routine 01DD:366 MariaCrashInAir
 * @run 6D:A366
 * WHAT IT DOES: Starts her item crash in the air: step 5 of the state she is in, animation $2B, then as
 * MariaCrashOnGround.
 * HOW: The store, then a branch into MariaCrashOnGround's start.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read (each reaches it by a tail JMP that ends her state's frame).
 */
void MariaCrashInAir(void)
{
    WR8(OBJ->substate[OBJECT_PLAYER], STEP_CRASH_AIR);
    crash_start(ANIMATION_CRASH_AIR);
}

void abi_MariaCrashInAir(void)
{
    MariaCrashInAir();
}


/*
 * @routine 01DD:36F MariaCrashOnGround
 * @run 6D:A36F
 * WHAT IT DOES: Starts her item crash from the ground: state 0 step 2, animation $2A, then the crash's object, kind,
 * sound and slowed time.
 * HOW: The stores, then the crash's start (MariaSetAnimation, MariaStopMoving, ClearObject, SoundCommand when the
 * crash has a sound, the tail JMP to MariaPadForcesOff).
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read (each reaches it by a tail JMP that ends her state's frame).
 */
void MariaCrashOnGround(void)
{
    WR8(OBJ->state[OBJECT_PLAYER], STATE_STAND);
    WR8(OBJ->substate[OBJECT_PLAYER], STEP_CRASH);
    crash_start(ANIMATION_CRASH);
}

void abi_MariaCrashOnGround(void)
{
    MariaCrashOnGround();
}

/* ------------------------------------------------------------------------------------------------ the attack button */


/*
 * @routine 01DD:3C0 MariaSequenceMoveStart
 * @run 6D:A3C0
 * WHAT IT DOES: Starts the move of her pad sequence: sound $6A, state $11 step 0, object slot 15 of kind $0A, animation
 * $29, the pad's forced presses off, all speed gone.
 * HOW: SoundCommand, ClearObject, MariaSetAnimation, MariaPadForcesOff, then the tail JMP to MariaStopMoving.
 * WAITS: no.
 * Entry: nothing (SoundCommand only pushes the X and Y it is given and pulls them back: not game state). Exit: Z
 * (the result) as MariaSetAnimation left it: MariaPadForcesOff and MariaStopMoving keep the flags, and MariaAttack's
 * callers branch on it.
 */
bool MariaSequenceMoveStart(void)
{
    AnimationStep animation;

    JSR_AT(0xA3C5, (void)SoundCommand(SOUND_SEQUENCE, 0, 0));
    WR8(OBJ->state[OBJECT_PLAYER], STATE_SEQUENCE);
    WR8(OBJ->substate[OBJECT_PLAYER], 0);
    JSR_AT(0xA3D4, ClearObject(SLOT_SEQUENCE));
    WR8(OBJ->kind[SLOT_SEQUENCE], KIND_SEQUENCE);
    JSR_AT(0xA3DE, animation = MariaSetAnimation(ANIMATION_SEQUENCE));
    JSR_AT(0xA3E1, MariaPadForcesOff());
    MariaStopMoving();
    return animation_z(animation);
}

void abi_MariaSequenceMoveStart(void)
{
    abi_nz(MariaSequenceMoveStart() ? 0 : 1);
}

/* MariaAttackSlot's body: Z set (true) when her attack's object went into slot 3 or 4, X the slot it looked at last. */
static bool attack_slot(uint8_t *slot)
{
    uint8_t x = SLOT_ATTACK;

    if (RD8(OBJ->kind[x]) != 0) {
        x++;
        if (RD8(OBJ->kind[x]) != 0) {
            *slot = x;
            return false;                                 /* A the kind, not 0 */
        }
    }
    *slot = x;
    JSR_AT(0xA3F5, ClearObject(x));
    WR8(OBJ->kind[x], KIND_ATTACK);
    JSR_AT(0xA3FF, (void)SoundCommand(SOUND_ATTACK, x, 0));
    WR8(PVARS->forced_press_b, 0);
    return true;                                          /* LDA #0 */
}


/*
 * @routine 01DD:3E4 MariaAttack
 * @run 6D:A3E4
 * WHAT IT DOES: Does what the attack button said (PlayerAttackKind): her pad sequence's move ($FF), the item thrown
 * (1), or her attack's object (0).
 * HOW: The sign, then zero, of PlayerAttackKind; on into MariaAttackSlot.
 * WAITS: no.
 * Entry: nothing. Exit: Z (the result): set when her attack's object started, or as the item's throw or the
 * sequence's move left it. Its JSR callers (MariaClimbAttack, MariaCrouchAttack, MariaAttackFromUse) branch on it;
 * the rest reach it by a tail JMP that ends her state's frame.
 */
bool MariaAttack(void)
{
    uint8_t kind = RD8(PVARS->attack_kind);
    uint8_t slot;

    if (kind & 0x80) {
        return MariaSequenceMoveStart();
    }
    if (kind != 0) {
        return MariaThrowItem();
    }
    return MariaAttackSlot(&slot);
}

void abi_MariaAttack(void)
{
    abi_nz(MariaAttack() ? 0 : 1);
}


/*
 * @routine 01DD:3EB MariaAttackSlot
 * @run 6D:A3EB
 * WHAT IT DOES: Starts her attack's object: the first of slots 3 and 4 that is empty becomes kind 1, with sound 4, and
 * the pad's second forced press is cleared. With both out, nothing.
 * HOW: OBJ_KIND not zero is out; ClearObject, then SoundCommand.
 * WAITS: no.
 * Entry: nothing. Exit: Z (the result) set when it started her attack's object, and X the slot (in *slot); its
 * callers branch on Z, and MariaThrowItem takes X.
 */
bool MariaAttackSlot(uint8_t *slot)
{
    return attack_slot(slot);
}

void abi_MariaAttackSlot(void)
{
    uint8_t slot;

    abi_nz(MariaAttackSlot(&slot) ? 0 : 1);
    cpu.x = slot;
}


/*
 * @routine 01DD:40D MariaAttackFromUse
 * @run 6D:A40D
 * WHAT IT DOES: The attack button's press as MariaUseItem left it: her pad sequence's move; the standing attack with
 * the item thrown; or the attack's object, and if it started, the standing attack.
 * HOW: PlayerAttackKind read for its sign and again for zero; a BSR to MariaAttack, whose Z says the object started;
 * on into MariaStandAttack.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads (MariaGroundChecks reaches it by a tail JMP that ends her state's
 * frame).
 */
void MariaAttackFromUse(void)
{
    bool zero;

    if (RD8(PVARS->attack_kind) & 0x80) {
        (void)MariaSequenceMoveStart();
        return;
    }
    if (RD8(PVARS->attack_kind) != 0) {
        MariaAttackAndThrow();
        return;
    }
    JSR_AT(0xA419, zero = MariaAttack());
    if (!zero) {
        return;
    }
    MariaStandAttack();                                   /* on into it */
}

void abi_MariaAttackFromUse(void)
{
    MariaAttackFromUse();
}


/*
 * @routine 01DD:41B MariaStandAttack
 * @run 6D:A41B
 * WHAT IT DOES: Puts her in the standing attack: state 0, step 1, animation $20.
 * HOW: MariaSetAnimation between the stores.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read (MariaAttackAndThrow goes on to MariaThrowItem, which loads A
 * first).
 */
void MariaStandAttack(void)
{
    WR8(OBJ->state[OBJECT_PLAYER], STATE_STAND);
    JSR_AT(0xA425, (void)MariaSetAnimation(ANIMATION_ATTACK));
    WR8(OBJ->substate[OBJECT_PLAYER], STEP_ATTACK);
}

void abi_MariaStandAttack(void)
{
    MariaStandAttack();
}


/*
 * @routine 01DD:42B MariaAttackAndThrow
 * @run 6D:A42B
 * WHAT IT DOES: The standing attack, then the item thrown.
 * HOW: A BSR to MariaStandAttack, then on into MariaThrowItem.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads (MariaAttackFromUse reaches it by a branch that ends the frame).
 */
void MariaAttackAndThrow(void)
{
    JSR_AT(0xA42D, MariaStandAttack());
    (void)MariaThrowItem();
}

void abi_MariaAttackAndThrow(void)
{
    MariaAttackAndThrow();
}


/*
 * @routine 01DD:42D MariaThrowItem
 * @run 6D:A42D
 * WHAT IT DOES: Throws the item in hand (zField93), with sound $69. Item 7 starts her attack and, with it, an object
 * of kind 7 in the first empty slot of 5 to 14 that keeps the attack's slot in OBJ_WORK_D. Item 4 is a state of its
 * own: state $10 with animation $26 standing or $27 walking (nothing in a state MariaItem4ByState gives 2), no speed,
 * an object of kind 4 in slot 5 and, with $50 hearts or more, one of kind $0C in slot 9. Any other item is an object
 * of the item's number in slot 5, or 8 when 5 is out, and the pad's second forced press is cleared.
 * HOW: SoundCommand, then by item; MariaAttackSlot, ClearObject, MariaSetAnimation and MariaStopMoving.
 * WAITS: no.
 * Entry: nothing (SoundCommand only pushes the X and Y it is given and pulls them back: not game state). Exit: Z
 * (the result) as its last step left it, which MariaAttack's callers branch on.
 */
bool MariaThrowItem(void)
{
    uint8_t item, slot, attack, choice;
    bool zero;

    JSR_AT(0xA432, (void)SoundCommand(SOUND_THROW, 0, 0));
    item = RD8(ZP->field93);
    if (item == ITEM_SEVEN) {
        JSR_AT(0xA453, zero = MariaAttackSlot(&attack));
        if (!zero) {
            return false;
        }
        for (slot = SLOT_ITEM; slot != SLOT_ITEM7_END; slot++) {
            if (RD8(OBJ->kind[slot]) == 0) {
                JSR_AT(0xA468, ClearObject(slot));
                WR8(OBJ->kind[slot], KIND_ITEM7_PART);
                WR8(OBJ->work_d[slot], attack);
                return attack == 0;                       /* TYA: Z from the attack's slot */
            }
        }
        return true;                                      /* the CPX #$0F that ends the search */
    }
    if (item == ITEM_FOUR) {
        choice = TBL8(MariaItem4ByState, RD8(OBJ->state[OBJECT_PLAYER]));
        if (choice == ITEM4_NONE) {
            return true;
        }
        JSR_AT(0xA487, (void)MariaSetAnimation(choice == 0 ? ANIMATION_ITEM4 : ANIMATION_ITEM4_WALK));
        WR8(OBJ->work_d[OBJECT_PLAYER], 0);
        WR8(OBJ->state[OBJECT_PLAYER], STATE_ITEM4);
        WR8(OBJ->substate[OBJECT_PLAYER], 0);
        JSR_AT(0xA499, ClearObject(SLOT_ITEM));
        WR8(OBJ->kind[SLOT_ITEM], KIND_ITEM4);
        JSR_AT(0xA4A1, MariaStopMoving());
        if (RD8(ZP->field94) < ITEM4_HEARTS) {
            return false;                                 /* the CMP's Z: below $50, not equal */
        }
        JSR_AT(0xA4AC, ClearObject(SLOT_ITEM4_EXTRA));
        WR8(OBJ->kind[SLOT_ITEM4_EXTRA], KIND_ITEM4_EXTRA);
        return false;
    }
    slot = RD8(OBJ->kind[SLOT_ITEM]) != 0 ? SLOT_ITEM_2 : SLOT_ITEM;
    JSR_AT(0xA447, ClearObject(slot));
    WR8(OBJ->kind[slot], item);
    WR8(PVARS->forced_press_b, 0);
    return true;                                          /* LDA #0 */
}

void abi_MariaThrowItem(void)
{
    abi_nz(MariaThrowItem() ? 0 : 1);
}

/* ------------------------------------------------------------------------------------------------ the crash's frames */


/*
 * @routine 01DD:4E7 MariaCrashFrame
 * @run 6D:A4E7
 * WHAT IT DOES: A frame of her item crash (state 0 step 2): the columns under her, a landing when she has footing,
 * then the crash's frame handler by its kind (MariaCrashHandlers).
 * HOW: MariaReadColumns, MariaHasNoFooting's carry, MariaLandOnFloor; zCrashKind doubled, the JMP (table,X).
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads (it ends her state's frame).
 */
void MariaCrashFrame(void)
{
    FootingCheck footing;
    uint8_t doubled, lo;
    uint16_t target;

    JSR_AT(0xA4EA, (void)MariaReadColumns());
    JSR_AT(0xA4ED, footing = MariaHasNoFooting());
    if (!footing.no_floor) {
        JSR_AT(0xA4F2, (void)MariaLandOnFloor());
    }
    doubled = (uint8_t)(RD8(ZP->crash_kind) << 1);
    lo = TBL8(MariaCrashHandlers, doubled);
    target = (uint16_t)(lo | (TBL8(MariaCrashHandlers, doubled + 1) << 8));
    switch (target) {
    case CRASH_FRAME_B:
        MariaCrashPhaseB();
        break;
    case CRASH_FRAME_A:
        MariaCrashPhase();
        break;
    case CRASH_FRAME_C:
        MariaCrashFall();
        break;
    case CRASH_FRAME_END:
        MariaCrashEnd();
        break;
    case CRASH_FRAME_D:
        MariaCrashTurn();
        break;
    default:
        jump_elsewhere(target, doubled);
        break;
    }
}

void abi_MariaCrashFrame(void)
{
    MariaCrashFrame();
}

/* $A50F on: the crash's recovery, then her stand, or her hold on the ledge she was on. */
static void crash_over(void)
{
    JSR_AT(0xA511, MariaCrashRecover());
    if (RD8(OBJ->state[OBJECT_PLAYER]) == STATE_STAND) {
        WR8(PVARS->may_leave_top, 0);
        MariaStand();
        return;
    }
    WR8(OBJ->substate[OBJECT_PLAYER], 0);
    MariaClimbHold();
}


/*
 * @routine 01DD:507 MariaCrashEnd
 * @run 6D:A507
 * WHAT IT DOES: The crash frame of kinds 4 and 5: time back to normal; when her animation has stopped, the crash's end
 * (MariaCrashRecover, then standing in state 0, or her ledge's hold).
 * HOW: MariaAnimationRunning's Z; the tail JMPs to MariaStand and MariaClimbHold.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaCrashEnd(void)
{
    AnimationStep running;

    WR8(PVARS->time_slow_mode, 0);
    JSR_AT(0xA50D, running = MariaAnimationRunning());
    if (!animation_z(running)) {
        return;
    }
    crash_over();
}

void abi_MariaCrashEnd(void)
{
    MariaCrashEnd();
}


/*
 * @routine 01DD:522 MariaCrashRecover
 * @run 6D:A522
 * WHAT IT DOES: The end of a crash for her: the item's first use to come again, and no hit timer.
 * HOW: PlayerItemFirstUse 1; OBJ_ANIM_TIMER $20, then 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read (each loads A next).
 */
void MariaCrashRecover(void)
{
    WR8(PVARS->item_first_use, 1);
    WR8(OBJ->anim_timer[OBJECT_PLAYER], RECOVER_TIMER);
    WR8(OBJ->anim_timer[OBJECT_PLAYER], 0);
}

void abi_MariaCrashRecover(void)
{
    MariaCrashRecover();
}

/* $A568: the crash's next phase. */
static void crash_next_phase(void)
{
    INC8(ZP->crash_phase);
}


/*
 * @routine 01DD:530 MariaCrashTurn
 * @run 6D:A530
 * WHAT IT DOES: The crash frame of kind 6: in phase 0 her animation runs until frame $52, then turns to animation $2F
 * and the phase goes on; after that, when the animation has stopped, the crash's end.
 * HOW: MariaAnimationTick and the frame, MariaSetAnimation; MariaAnimationRunning's Z, then MariaCrashEnd's tail.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaCrashTurn(void)
{
    AnimationStep running;

    if (RD8(ZP->crash_phase) == 0) {
        JSR_AT(0xA537, (void)MariaAnimationTick());
        if (RD8(OBJ->frame[OBJECT_PLAYER]) != CRASH_FRAME_HELD) {
            return;
        }
        JSR_AT(0xA543, (void)MariaSetAnimation(ANIMATION_CRASH_TURN));
        crash_next_phase();
        return;
    }
    JSR_AT(0xA548, running = MariaAnimationRunning());
    if (!animation_z(running)) {
        return;
    }
    crash_over();
}

void abi_MariaCrashTurn(void)
{
    MariaCrashTurn();
}

/* The JMP (table,X) of the crash's phases: the word at the doubled phase. */
static void crash_phase_by(uint16_t target, uint8_t doubled)
{
    switch (target) {
    case CRASH_PHASE_WAIT:
        MariaCrashWait();
        break;
    case CRASH_PHASE_SIGNAL:
        MariaCrashSignal();
        break;
    case CRASH_PHASE_RISE:
        MariaCrashRise();
        break;
    case CRASH_PHASE_LAND:
        MariaCrashLand();
        break;
    default:
        jump_elsewhere(target, doubled);
        break;
    }
}


/*
 * @routine 01DD:54C MariaCrashPhase
 * @run 6D:A54C
 * WHAT IT DOES: The crash frame of kind 1: its phase's handler, from MariaCrashPhases (wait, signal, rise).
 * HOW: zCrashPhase doubled; the JMP (table,X).
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaCrashPhase(void)
{
    uint8_t doubled = (uint8_t)(RD8(ZP->crash_phase) << 1);
    uint8_t lo = TBL8(MariaCrashPhases, doubled);

    crash_phase_by((uint16_t)(lo | (TBL8(MariaCrashPhases, doubled + 1) << 8)), doubled);
}

void abi_MariaCrashPhase(void)
{
    MariaCrashPhase();
}


/*
 * @routine 01DD:559 MariaCrashWait
 * @run 6D:A559
 * WHAT IT DOES: A crash's first phase: her animation runs until frame $52, then script $1B starts and the phase goes
 * on.
 * HOW: MariaAnimationTick and the frame; MariaStartHitScript; INC zCrashPhase.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaCrashWait(void)
{
    JSR_AT(0xA55C, (void)MariaAnimationTick());
    if (RD8(OBJ->frame[OBJECT_PLAYER]) != CRASH_FRAME_HELD) {
        return;
    }
    JSR_AT(0xA568, MariaStartHitScript(CRASH_SCRIPT));
    crash_next_phase();
}

void abi_MariaCrashWait(void)
{
    MariaCrashWait();
}


/*
 * @routine 01DD:56B MariaCrashSignal
 * @run 6D:A56B
 * WHAT IT DOES: A crash's phase that waits on zFieldD2: once set, animation $2C, zFieldD2 2, her animation stopped,
 * time back to normal, she may leave the top of the map with no push, and the phase goes on.
 * HOW: The test, MariaSetAnimation, the stores, INC zCrashPhase.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read (MariaCrashLand loads A next).
 */
void MariaCrashSignal(void)
{
    if (RD8(ZP->fieldd2) == 0) {
        return;
    }
    JSR_AT(0xA575, (void)MariaSetAnimation(ANIMATION_CRASH_RISE));
    WR8(ZP->fieldd2, CRASH_SIGNALLED);
    WR8(OBJ->anim_timer[OBJECT_PLAYER], TIMER_STOPPED);
    WR8(PVARS->time_slow_mode, 0);
    WR8(PVARS->may_leave_top, 1);
    WR8(ZP->player_push, 0);
    crash_next_phase();
}

void abi_MariaCrashSignal(void)
{
    MariaCrashSignal();
}


/*
 * @routine 01DD:58B MariaCrashRise
 * @run 6D:A58B
 * WHAT IT DOES: A crash's last phase: her animation runs and she may leave the top of the map; once zFieldD2 is set,
 * the crash's end for her and a jump, from no higher than row 0.
 * HOW: MariaAnimationTick; MariaCrashRecover; her Y below $10 is set to 0; the tail JMP to MariaJump.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaCrashRise(void)
{
    Sum s;

    JSR_AT(0xA58E, (void)MariaAnimationTick());
    WR8(PVARS->may_leave_top, 1);
    WR8(ZP->player_push, 0);
    if (RD8(ZP->fieldd2) == 0) {
        return;
    }
    JSR_AT(0xA59C, MariaCrashRecover());
    WR8(PVARS->may_leave_top, 0);
    s = add_bytes(RD8(OBJ->y_lo[OBJECT_PLAYER]), CRASH_RISE_ROWS, false);
    if (!s.carry) {
        WR8(OBJ->y_lo[OBJECT_PLAYER], 0);
    }
    MariaJump();
}

void abi_MariaCrashRise(void)
{
    MariaCrashRise();
}


/*
 * @routine 01DD:5AD MariaCrashFall
 * @run 6D:A5AD
 * WHAT IT DOES: The crash frame of kinds 2 and 3: phase 0 as MariaCrashWait; after it, when her animation has stopped,
 * time back to normal and the crash's end.
 * HOW: zCrashPhase; the tail JMP to MariaCrashWait; MariaAnimationRunning's Z, then MariaCrashEnd's tail.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaCrashFall(void)
{
    AnimationStep running;

    if (RD8(ZP->crash_phase) == 0) {
        MariaCrashWait();
        return;
    }
    JSR_AT(0xA5B7, running = MariaAnimationRunning());
    if (!animation_z(running)) {
        return;
    }
    WR8(PVARS->time_slow_mode, 0);
    crash_over();
}

void abi_MariaCrashFall(void)
{
    MariaCrashFall();
}


/*
 * @routine 01DD:5C0 MariaCrashPhaseB
 * @run 6D:A5C0
 * WHAT IT DOES: The crash frame of kind 0: its phase's handler, from MariaCrashPhasesB (wait, land, rise).
 * HOW: zCrashPhase doubled; the JMP (table,X).
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaCrashPhaseB(void)
{
    uint8_t doubled = (uint8_t)(RD8(ZP->crash_phase) << 1);
    uint8_t lo = TBL8(MariaCrashPhasesB, doubled);

    crash_phase_by((uint16_t)(lo | (TBL8(MariaCrashPhasesB, doubled + 1) << 8)), doubled);
}

void abi_MariaCrashPhaseB(void)
{
    MariaCrashPhaseB();
}


/*
 * @routine 01DD:5CD MariaCrashLand
 * @run 6D:A5CD
 * WHAT IT DOES: Phase 1 of crash kind 0: MariaCrashSignal, and once that has moved the phase on, animation $2D.
 * HOW: MariaCrashSignal, then zCrashPhase compared with 1; the tail JMP to MariaSetAnimation.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaCrashLand(void)
{
    JSR_AT(0xA5D0, MariaCrashSignal());
    if (RD8(ZP->crash_phase) == 1) {
        return;
    }
    (void)MariaSetAnimation(ANIMATION_CRASH_LAND);
}

void abi_MariaCrashLand(void)
{
    MariaCrashLand();
}

/* ------------------------------------------------------------------------------------------------ walk, jump, hold */


/*
 * @routine 01DD:6AD MariaSetAnimationZero
 * @run 6D:A6AD
 * WHAT IT DOES: Sets her animation 0.
 * HOW: The tail JMP to MariaSetAnimation.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its one caller (MariaClimbLowFrame) reads: it goes on to MariaSpeedWalk.
 */
void MariaSetAnimationZero(void)
{
    (void)MariaSetAnimation(0);
}

void abi_MariaSetAnimationZero(void)
{
    MariaSetAnimationZero();
}


/*
 * @routine 01DD:6B2 MariaSpeedWalk
 * @run 6D:A6B2
 * WHAT IT DOES: Gives her the walking speed the way she faces ($0160 right, $FEA0 left).
 * HOW: MariaWalkSpeeds by OBJ_FACING_LEFT doubled.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read (each loads A next, PLAs, or ends her state's frame).
 */
void MariaSpeedWalk(void)
{
    uint8_t index = (uint8_t)(RD8(OBJ->facing_left[OBJECT_PLAYER]) << 1);

    WR8(OBJ->vx_lo[OBJECT_PLAYER], TBL8(MariaWalkSpeeds, index));
    WR8(OBJ->vx_hi[OBJECT_PLAYER], TBL8(MariaWalkSpeeds, index + 1));
}

void abi_MariaSpeedWalk(void)
{
    MariaSpeedWalk();
}


/*
 * @routine 01DD:6C8 MariaJump
 * @run 6D:A6C8
 * WHAT IT DOES: Starts her jump (state 3, step 0): may not leave the top, the pad's second forced press and zFieldC6
 * cleared, the rise begun. With right or left held, she faces that way for animation $0B and takes the walking speed;
 * jumping the way she did not face, she keeps her facing and the animation is $0A, as for a jump straight up.
 * HOW: A BSR to MariaJumpSpeed; BBS5 and BBS7 of zPadHeld (two reads) give Y 0 or 1 for the facing; MariaSetAnimation,
 * MariaSpeedWalk; her old facing from the stack compared with the new.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read (each reaches it by a tail JMP that ends her state's frame).
 */
void MariaJump(void)
{
    uint8_t facing, before;

    WR8(PVARS->may_leave_top, 0);
    WR8(PVARS->forced_press_b, 0);
    WR8(ZP->fieldc6, 0);
    WR8(OBJ->state[OBJECT_PLAYER], STATE_JUMP);
    WR8(OBJ->substate[OBJECT_PLAYER], 0);
    JSR_AT(0xA6DC, MariaJumpSpeed());
    if (RD8(ZP->pad_held) & PAD_RIGHT) {
        facing = 0;
    } else if (RD8(ZP->pad_held) & PAD_LEFT) {
        facing = 1;
    } else {
        (void)MariaSetAnimation(ANIMATION_JUMP_UP);
        return;
    }
    before = RD8(OBJ->facing_left[OBJECT_PLAYER]);
    push8(before);
    WR8(OBJ->facing_left[OBJECT_PLAYER], facing);
    JSR_AT(0xA6F5, (void)MariaSetAnimation(ANIMATION_JUMP_ACROSS));
    JSR_AT(0xA6F8, MariaSpeedWalk());
    before = pull8();
    if (before == RD8(OBJ->facing_left[OBJECT_PLAYER])) {
        WR8(OBJ->facing_left[OBJECT_PLAYER], before);
        return;
    }
    WR8(OBJ->facing_left[OBJECT_PLAYER], before);
    (void)MariaSetAnimation(ANIMATION_JUMP_UP);
}

void abi_MariaJump(void)
{
    MariaJump();
}


/*
 * @routine 01DD:70A MariaJumpSpeed
 * @run 6D:A70A
 * WHAT IT DOES: Starts her jump's rise: keeps her Y on the map (PlayerJumpStartY), stops her, gives her Y speed $FC80
 * (up), and lifts her three rows.
 * HOW: Her Y plus ScrollYLo, the scroll's screen and the carry; MariaStopMoving; on into MariaLiftThree.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its one caller (MariaJump) reads: it clears Y and tests the pad next.
 */
void MariaJumpSpeed(void)
{
    uint8_t value;
    Sum lo;

    value = RD8(OBJ->y_lo[OBJECT_PLAYER]);
    lo = add_bytes(value, RD8(SCROLL->y_lo[0]), false);
    WR8(PVARS2->jump_start_y.lo, lo.value);
    value = RD8(SCROLLE->y_hi_screen[0]);
    WR8(PVARS2->jump_start_y.hi, add_bytes(value, 0, lo.carry).value);
    JSR_AT(0xA71F, MariaStopMoving());
    WR8(OBJ->vy_lo[OBJECT_PLAYER], JUMP_VY_LO);
    WR8(OBJ->vy_hi[OBJECT_PLAYER], JUMP_VY_HI);
    MariaLiftThree();                                     /* on into it */
}

void abi_MariaJumpSpeed(void)
{
    MariaJumpSpeed();
}


/*
 * @routine 01DD:729 MariaLiftThree
 * @run 6D:A729
 * WHAT IT DOES: Moves her up three rows, no higher than the top of the map (Y $0000).
 * HOW: A 16-bit subtract; a high byte of $FF is put back to zero.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read (each loads A next).
 */
void MariaLiftThree(void)
{
    uint8_t value;
    Sum lo;

    value = RD8(OBJ->y_lo[OBJECT_PLAYER]);
    lo = sub_bytes(value, LIFT_STEP, true);
    WR8(OBJ->y_lo[OBJECT_PLAYER], lo.value);
    value = RD8(OBJ->y_hi[OBJECT_PLAYER]);
    value = sub_bytes(value, 0, lo.carry).value;
    WR8(OBJ->y_hi[OBJECT_PLAYER], value);
    if (value == ABOVE_THE_MAP) {
        WR8(OBJ->y_lo[OBJECT_PLAYER], 0);
        WR8(OBJ->y_hi[OBJECT_PLAYER], 0);
    }
}

void abi_MariaLiftThree(void)
{
    MariaLiftThree();
}


/*
 * @routine 01DE:707 MariaClimbHold
 * @run 6D:AF07
 * WHAT IT DOES: Puts her back in her ledge's hold (states 5 to 8): the attack button's outcome cleared, her frame and
 * OBJ_WORK_A by low or high ledge, her animation stopped (OBJ_HURT_TIMER $FF), step 0.
 * HOW: (state - 5) / 2 picks MariaClimbFrames and MariaClimbWork.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaClimbHold(void)
{
    uint8_t index;

    WR8(PVARS->attack_kind, 0);
    index = (uint8_t)((uint8_t)(RD8(OBJ->state[OBJECT_PLAYER]) - STATE_CLIMB_FIRST) >> 1);
    WR8(OBJ->frame[OBJECT_PLAYER], TBL8(MariaClimbFrames, index));
    WR8(OBJ->work_a[OBJECT_PLAYER], TBL8(MariaClimbWork, index));
    WR8(OBJ->hurt_timer[OBJECT_PLAYER], TIMER_STOPPED);
    WR8(OBJ->substate[OBJECT_PLAYER], 0);
}

void abi_MariaClimbHold(void)
{
    MariaClimbHold();
}
