/*
 * Maria on a ledge (states 5 to 8, 01DE-01E0 in bank $6D): her hold on the ledge ahead (5, 6) or behind her (7, 8),
 * the steps by OBJ_SUBSTATE (MariaClimbLowSteps, MariaClimbHighSteps): holding, waiting on the animation, going across
 * to the edge (PlayerClimbReach), turning, going up; and the checks a hold makes: the jump (or the ladder below), the
 * item crash, the attack, the pad that climbs or changes her hold.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "maria.h"

enum {
    OBJECT_PLAYER = 0,
    STATE_CLIMB_FIRST = 5, STATE_CLIMB_BEHIND = 7,
    STEP_UP = 4, FRAME_HOLD = 5, FRAME_ACROSS = 6, ACROSS_TIMER = 6, HOLD_STOPPED = 0xFF,
    ANIMATION_HOLD_UP = 0x15, ANIMATION_ATTACK = 0x20, ANIMATION_GOING_UP = 0x13, ANIMATION_TURNED = 0x12,
    CLIMB_PAD_DIRECTIONS = 0xF0, CLIMB_PAD_BUTTONS = 0x03, CLIMB_TURN_FRAMES = 7, LEDGE_BIT = 0x04,
    BEHIND_LOOKS = 4, PAD_DOWN = 0x40, PAD_II = 0x02, PAD_I = 0x01, PAD_UP = 0x10,
    CLIMB_STEP_HOLD = 0xAE08, CLIMB_STEP_WAIT = 0xAE71, CLIMB_STEP_ACROSS = 0xAE77, CLIMB_STEP_TURN = 0xAEE2,
    CLIMB_STEP_UP = 0xAF31, CLIMB_STEP_CRASH = 0xA4E7, CLIMB_STEP_HOLD_BEHIND = 0xAF4C
};

#define MariaProbeOffsets_TBL MariaProbeOffsets
#define MariaClimbMoveSpeeds_TBL MariaClimbMoveSpeeds
#define MariaClimbPadsA_TBL MariaClimbPadsA
#define MariaClimbPadsB_TBL MariaClimbPadsB
#define MariaClimbPadsC_TBL MariaClimbPadsC
#define MariaClimbTurnPadsA_TBL MariaClimbTurnPadsA
#define MariaClimbTurnPadsB_TBL MariaClimbTurnPadsB
#define MariaClimbTurnPadsC_TBL MariaClimbTurnPadsC
#define MariaClimbTurnAnimations_TBL MariaClimbTurnAnimations
#define MariaClimbTurnFrames_TBL MariaClimbTurnFrames
#define MariaClimbTurnFacings_TBL MariaClimbTurnFacings
#define MariaClimbTurnStates_TBL MariaClimbTurnStates
#define MariaClimbLowLooks_TBL MariaClimbLowLooks
#define MariaClimbFacings_TBL MariaClimbFacings
#define MariaClimbTurnPads_TBL MariaClimbTurnPads
#define MariaClimbLowSteps_TBL MariaClimbLowSteps
#define MariaClimbHighSteps_TBL MariaClimbHighSteps

/*
 * What callers read: after her state frame nothing. Inside, MariaJumpOrClimb and MariaItemOrAttack give the C their
 * callers branch on, MariaReadAtOffset the answer they test; the rest return nothing.
 */

/* The JMP (table,X) to a step that is none of the holds': its code, entered as the jump leaves the processor. */
static void step_elsewhere(uint16_t target, uint8_t step)
{
    uint8_t doubled = (uint8_t)(step << 1);

    cpu.a = doubled;
    cpu.x = doubled;
    abi_nz(doubled);
    abi_flag(P_C, (step & 0x80) != 0);
    run_routine(target);
}

/* A hold's step by the word its table gave. */
static void climb_step(uint16_t target, uint8_t step)
{
    switch (target) {
    case CLIMB_STEP_HOLD:
        MariaClimbLowFrame();
        break;
    case CLIMB_STEP_HOLD_BEHIND:
        MariaClimbHighFrame();
        break;
    case CLIMB_STEP_WAIT:
        MariaClimbWait();
        break;
    case CLIMB_STEP_ACROSS:
        MariaClimbAcross();
        break;
    case CLIMB_STEP_TURN:
        MariaClimbTurn();
        break;
    case CLIMB_STEP_UP:
        MariaClimbUp();
        break;
    case CLIMB_STEP_CRASH:
        MariaCrashFrame();
        break;
    default:
        step_elsewhere(target, step);
        break;
    }
}


/*
 * @routine 01DE:51A MariaStateClimbLow
 * @run 6D:AD1A
 * WHAT IT DOES: States 5 and 6, the hold on the ledge ahead: the step's handler from MariaClimbLowSteps (hold, wait,
 * across, turn, up, the item crash).
 * HOW: MariaStepIndex, then the JMP (table,X).
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaStateClimbLow(void)
{
    uint8_t step, doubled, lo;

    JSR_AT(0xAD1D, step = MariaStepIndex());
    doubled = (uint8_t)(step << 1);
    lo = TBL8(MariaClimbLowSteps, doubled);
    climb_step((uint16_t)(lo | (TBL8(MariaClimbLowSteps, doubled + 1) << 8)), step);
}

void abi_MariaStateClimbLow(void)
{
    MariaStateClimbLow();
}


/*
 * @routine 01DE:52C MariaClimbMove
 * @run 6D:AD2C
 * WHAT IT DOES: On a ledge: stopped, unless her animation has just gone to a new step, when she moves by her state's
 * speeds ($0200 or $FE00 across and down).
 * HOW: MariaStopMoving; OBJ_ANIMATION_AT kept in zClimbStepBefore around MariaAnimationRunning; MariaClimbMoveSpeeds by
 * state less 5 doubled.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read (each goes on to MariaNotePressesB, which loads A first).
 */
void MariaClimbMove(void)
{
    AnimationStep running;
    uint8_t value, index;

    JSR_AT(0xAD2F, MariaStopMoving());
    value = RD8(OBJ->animation_at[OBJECT_PLAYER]);
    WR8(ZP->climb_step_before, value);
    JSR_AT(0xAD37, running = MariaAnimationRunning());
    if (animation_z(running)) {
        return;
    }
    if (RD8(OBJ->animation_at[OBJECT_PLAYER]) == RD8(ZP->climb_step_before)) {
        return;
    }
    index = (uint8_t)((uint8_t)(RD8(OBJ->state[OBJECT_PLAYER]) - STATE_CLIMB_FIRST) << 1);
    WR8(OBJ->vx_hi[OBJECT_PLAYER], TBL8(MariaClimbMoveSpeeds, index));
    WR8(OBJ->vy_hi[OBJECT_PLAYER], TBL8(MariaClimbMoveSpeeds, index + 1));
    WR8(OBJ->vx_lo[OBJECT_PLAYER], 0);
    WR8(OBJ->vy_lo[OBJECT_PLAYER], 0);
}

void abi_MariaClimbMove(void)
{
    MariaClimbMove();
}


/*
 * @routine 01DE:563 MariaClimbPad
 * @run 6D:AD63
 * WHAT IT DOES: The pad on a ledge's hold: a climbing direction (MariaClimbPadsA, B, and C when the pad's second
 * forced press is clear) with neither button held starts her animation again; a turning direction
 * (MariaClimbTurnPadsA, B, and C when the forced press is clear) held for eight frames (zFieldC4) changes her hold:
 * animation, frame, facing and state from the tables, her animation stopped, step 0, no X or Y fraction.
 * HOW: zPadHeld's directions compared with the tables by state less 5; INC of zFieldC4; MariaSetAnimation with
 * OBJ_ANIMATION by the tail JMP.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read (each reaches it by a tail JMP that ends her state's frame).
 */
void MariaClimbPad(void)
{
    uint8_t index = (uint8_t)(RD8(OBJ->state[OBJECT_PLAYER]) - STATE_CLIMB_FIRST);
    uint8_t pad, value;
    bool turn = false, on = false;

    pad = (uint8_t)(RD8(ZP->pad_held) & CLIMB_PAD_DIRECTIONS);
    if (pad == TBL8(MariaClimbPadsA, index) || pad == TBL8(MariaClimbPadsB, index)) {
        on = true;
    } else if (RD8(PVARS->forced_press_b) == 0 && pad == TBL8(MariaClimbPadsC, index)) {
        on = true;
    }
    if (on) {
        if (RD8(ZP->pad_held) & CLIMB_PAD_BUTTONS) {
            return;
        }
        (void)MariaSetAnimation(RD8(OBJ->animation[OBJECT_PLAYER]));
        return;
    }
    pad = (uint8_t)(RD8(ZP->pad_held) & CLIMB_PAD_DIRECTIONS);
    if (pad == TBL8(MariaClimbTurnPadsA, index) || pad == TBL8(MariaClimbTurnPadsB, index)) {
        turn = true;
    } else if (RD8(PVARS->forced_press_b) == 0 && pad == TBL8(MariaClimbTurnPadsC, index)) {
        turn = true;
    }
    if (!turn) {
        return;
    }
    if (RD8(ZP->fieldc4) < CLIMB_TURN_FRAMES) {
        INC8(ZP->fieldc4);
        return;
    }
    WR8(ZP->fieldc4, 0);
    WR8(OBJ->animation[OBJECT_PLAYER], TBL8(MariaClimbTurnAnimations, index));
    WR8(OBJ->hurt_timer[OBJECT_PLAYER], HOLD_STOPPED);
    WR8(OBJ->frame[OBJECT_PLAYER], TBL8(MariaClimbTurnFrames, index));
    WR8(OBJ->facing_left[OBJECT_PLAYER], TBL8(MariaClimbTurnFacings, index));
    value = TBL8(MariaClimbTurnStates, index);
    WR8(OBJ->state[OBJECT_PLAYER], value);
    WR8(OBJ->substate[OBJECT_PLAYER], 0);
    WR8(OBJ->x_frac[OBJECT_PLAYER], 0);
    WR8(OBJ->y_frac[OBJECT_PLAYER], 0);
}

void abi_MariaClimbPad(void)
{
    MariaClimbPad();
}

/* $AE16 on, $AF5A on: the hold's checks run once her hit timer has stopped ($FF). */
static bool hold_stopped(void)
{
    return RD8(OBJ->hurt_timer[OBJECT_PLAYER]) == HOLD_STOPPED;
}


/*
 * @routine 01DE:608 MariaClimbLowFrame
 * @run 6D:AE08
 * WHAT IT DOES: Step 0 of the hold on the ledge ahead (states 5 and 6): the move, the presses, letting go on the jump;
 * once her animation has stopped: the pad override of the hold set, frame 5, and a look ahead (MariaClimbLowLooks):
 * with nothing there, she goes up (step 4, animation 0, the walking speed, OBJ_ANIMATION $15); else the item crash,
 * the attack, or the pad.
 * HOW: MariaClimbMove, MariaNotePressesB, MariaJumpOrClimb and MariaClimbLetGo; MariaReadAtOffset; MariaTryItemCrash,
 * MariaItemOrAttack, MariaClimbPad by their tail JMPs; MariaSetAnimationZero, MariaSpeedWalk.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaClimbLowFrame(void)
{
    uint8_t index, answer;
    ItemCrash crash;
    bool leave, use;

    JSR_AT(0xAE0B, MariaClimbMove());
    JSR_AT(0xAE0E, MariaNotePressesB());
    JSR_AT(0xAE11, leave = MariaJumpOrClimb());
    if (leave) {
        MariaClimbLetGo();
        return;
    }
    if (!hold_stopped()) {
        return;
    }
    index = (uint8_t)(RD8(OBJ->state[OBJECT_PLAYER]) - STATE_CLIMB_FIRST);
    WR8(PVARS->pad_overrides[index], 1);
    WR8(OBJ->frame[OBJECT_PLAYER], FRAME_HOLD);
    index = (uint8_t)(RD8(OBJ->state[OBJECT_PLAYER]) - STATE_CLIMB_FIRST);
    JSR_AT(0xAE3C, answer = MariaReadAtOffset(TBL8(MariaClimbLowLooks, index)));
    if ((answer & LEDGE_BIT) == 0) {
        WR8(OBJ->substate[OBJECT_PLAYER], STEP_UP);
        JSR_AT(0xAE5B, MariaSetAnimationZero());
        JSR_AT(0xAE5E, MariaSpeedWalk());
        WR8(OBJ->animation[OBJECT_PLAYER], ANIMATION_HOLD_UP);
        return;
    }
    JSR_AT(0xAE43, crash = MariaTryItemCrash());
    if (crash.how == CRASH_STARTED) {
        MariaCrashInAir();
        return;
    }
    JSR_AT(0xAE4B, use = MariaItemOrAttack());
    if (use) {
        MariaClimbAttack();
        return;
    }
    MariaClimbPad();
}

void abi_MariaClimbLowFrame(void)
{
    MariaClimbLowFrame();
}


/*
 * @routine 01DE:666 MariaClimbAttack
 * @run 6D:AE66
 * WHAT IT DOES: Her attack from a ledge: what the attack button said (MariaAttack); if her attack's object started,
 * animation $20 and step 1 in the state she is in.
 * HOW: MariaAttack's Z; the JMP into MariaStandAttack past its state's store.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read (each reaches it by a tail JMP that ends her state's frame).
 */
void MariaClimbAttack(void)
{
    bool started;

    JSR_AT(0xAE69, started = MariaAttack());
    if (!started) {
        return;
    }
    /* The JMP into MariaStandAttack past its state's store, A $20. */
    JSR_AT(0xA425, (void)MariaSetAnimation(ANIMATION_ATTACK));
    WR8(OBJ->substate[OBJECT_PLAYER], 1);
}

void abi_MariaClimbAttack(void)
{
    MariaClimbAttack();
}


/*
 * @routine 01DE:671 MariaClimbWait
 * @run 6D:AE71
 * WHAT IT DOES: A step of the hold that waits on her animation; when it has stopped, she is back in her ledge's hold.
 * HOW: MariaAnimationWait, which ends the step while the animation runs; the tail JMP to MariaClimbHold.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaClimbWait(void)
{
    AnimationWaitEnd wait;

    jsr_push(0xAE74);
    wait = MariaAnimationWait();
    if (wait.dropped) {
        return;                                           /* the wait took this routine's return */
    }
    jsr_pop();
    MariaClimbHold();
}

void abi_MariaClimbWait(void)
{
    MariaClimbWait();
}

/* $AEC2 on: her facing by the table's entry, no fraction, no X speed. */
static void across_face(uint8_t index)
{
    WR8(OBJ->facing_left[OBJECT_PLAYER], TBL8(MariaClimbFacings, index));
    WR8(OBJ->x_frac[OBJECT_PLAYER], 0);
    WR8(OBJ->y_frac[OBJECT_PLAYER], 0);
    MariaStopX();
}


/*
 * @routine 01DE:677 MariaClimbAcross
 * @run 6D:AE77
 * WHAT IT DOES: Step 2 of a hold, going across to the ledge's edge: the jump lets go into a jump; while PlayerClimbReach
 * is not zero she moves a pixel a frame toward the edge ($0100 or $FF00) with her animation; at the edge, on the
 * ledge ahead frame 6 for 6 frames and the next step, on the ledge behind animation $13 and step 0; she faces up the
 * ledge and stops.
 * HOW: MariaJumpOrClimb and the JMP to MariaJump; DEC or INC of the reach; MariaAnimationTick; MariaClimbFacings by
 * state less 5 or 7; the tail JMP to MariaStopX.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaClimbAcross(void)
{
    uint8_t reach, state;
    bool leave;

    JSR_AT(0xAE7A, leave = MariaJumpOrClimb());
    if (leave) {
        MariaJump();
        return;
    }
    reach = RD8(PVARS->climb_reach);
    if (reach != 0) {
        if (reach & 0x80) {
            JSR_AT(0xAE9A, (void)MariaAnimationTick());
            WR8(OBJ->vx_lo[OBJECT_PLAYER], 0);
            WR8(OBJ->vx_hi[OBJECT_PLAYER], 0xFF);
            INC8(PVARS->climb_reach);
            return;
        }
        JSR_AT(0xAE89, (void)MariaAnimationTick());
        WR8(OBJ->vx_lo[OBJECT_PLAYER], 0);
        WR8(OBJ->vx_hi[OBJECT_PLAYER], 1);
        DEC8(PVARS->climb_reach);
        return;
    }
    state = RD8(OBJ->state[OBJECT_PLAYER]);
    if (state < STATE_CLIMB_BEHIND) {
        WR8(OBJ->frame[OBJECT_PLAYER], FRAME_ACROSS);
        WR8(OBJ->hurt_timer[OBJECT_PLAYER], ACROSS_TIMER);
        INC8(OBJ->substate[OBJECT_PLAYER]);
        across_face((uint8_t)(RD8(OBJ->state[OBJECT_PLAYER]) - STATE_CLIMB_FIRST));
        return;
    }
    WR8(OBJ->substate[OBJECT_PLAYER], 0);
    push8(state);
    JSR_AT(0xAEDB, (void)MariaSetAnimation(ANIMATION_GOING_UP));
    state = pull8();
    across_face((uint8_t)(state - STATE_CLIMB_BEHIND));
}

void abi_MariaClimbAcross(void)
{
    MariaClimbAcross();
}


/*
 * @routine 01DE:6E2 MariaClimbTurn
 * @run 6D:AEE2
 * WHAT IT DOES: Step 3 of the hold on the ledge ahead: the jump lets go; when the timer runs out, with the hold's pad
 * (MariaClimbTurnPads) held she turns (animation $12, step 0), else she is back in the hold.
 * HOW: MariaJumpOrClimb and the JMP to MariaJump; DEC of OBJ_HURT_TIMER; the AND with zPadHeld; MariaSetAnimation or a
 * branch to MariaClimbHold.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaClimbTurn(void)
{
    uint8_t index;
    bool leave;

    JSR_AT(0xAEE5, leave = MariaJumpOrClimb());
    if (leave) {
        MariaJump();
        return;
    }
    if (DEC8(OBJ->hurt_timer[OBJECT_PLAYER]) != 0) {
        return;
    }
    index = (uint8_t)(RD8(OBJ->state[OBJECT_PLAYER]) - STATE_CLIMB_FIRST);
    if ((RD8(ZP->pad_held) & TBL8(MariaClimbTurnPads, index)) == 0) {
        MariaClimbHold();
        return;
    }
    JSR_AT(0xAF03, (void)MariaSetAnimation(ANIMATION_TURNED));
    WR8(OBJ->substate[OBJECT_PLAYER], 0);
}

void abi_MariaClimbTurn(void)
{
    MariaClimbTurn();
}


/*
 * @routine 01DE:731 MariaClimbUp
 * @run 6D:AF31
 * WHAT IT DOES: Step 4, going up onto the ledge: when her animation has stopped, she stands.
 * HOW: MariaAnimationRunning's Z; the tail JMP to MariaStand.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaClimbUp(void)
{
    AnimationStep running;

    JSR_AT(0xAF34, running = MariaAnimationRunning());
    if (!animation_z(running)) {
        return;
    }
    MariaStand();
}

void abi_MariaClimbUp(void)
{
    MariaClimbUp();
}


/*
 * @routine 01DE:73A MariaStateClimbHigh
 * @run 6D:AF3A
 * WHAT IT DOES: States 7 and 8, the hold on the ledge behind her: the step's handler from MariaClimbHighSteps (hold,
 * wait, across, wait, wait, the item crash).
 * HOW: MariaStepIndex, then the JMP (table,X).
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaStateClimbHigh(void)
{
    uint8_t step, doubled, lo;

    JSR_AT(0xAF3D, step = MariaStepIndex());
    doubled = (uint8_t)(step << 1);
    lo = TBL8(MariaClimbHighSteps, doubled);
    climb_step((uint16_t)(lo | (TBL8(MariaClimbHighSteps, doubled + 1) << 8)), step);
}

void abi_MariaStateClimbHigh(void)
{
    MariaStateClimbHigh();
}


/*
 * @routine 01DE:74C MariaClimbHighFrame
 * @run 6D:AF4C
 * WHAT IT DOES: Step 0 of the hold on the ledge behind her (states 7 and 8): the move, the presses, letting go on the
 * jump; once her animation has stopped: frame 5, the hold's pad override set; the item crash, the attack; then a look
 * (by state less 7, doubled, plus 4): with bit 2 there, the pad; else she stands.
 * HOW: as MariaClimbLowFrame, with PadOverrides from its third byte and the tail JMPs to MariaClimbPad and MariaStand.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaClimbHighFrame(void)
{
    uint8_t index, answer;
    ItemCrash crash;
    bool leave, use;

    JSR_AT(0xAF4F, MariaClimbMove());
    JSR_AT(0xAF52, MariaNotePressesB());
    JSR_AT(0xAF55, leave = MariaJumpOrClimb());
    if (leave) {
        MariaClimbLetGo();
        return;
    }
    if (!hold_stopped()) {
        return;
    }
    WR8(OBJ->frame[OBJECT_PLAYER], FRAME_HOLD);
    index = (uint8_t)(RD8(OBJ->state[OBJECT_PLAYER]) - STATE_CLIMB_BEHIND);
    WR8(PVARS->pad_overrides[2 + index], 1);
    JSR_AT(0xAF76, crash = MariaTryItemCrash());
    if (crash.how == CRASH_STARTED) {
        MariaCrashInAir();
        return;
    }
    JSR_AT(0xAF7E, use = MariaItemOrAttack());
    if (use) {
        MariaClimbAttack();
        return;
    }
    index = (uint8_t)(((uint8_t)(RD8(OBJ->state[OBJECT_PLAYER]) - STATE_CLIMB_BEHIND) << 1) + BEHIND_LOOKS);
    JSR_AT(0xAF91, answer = MariaReadAtOffset(index));
    if (answer & LEDGE_BIT) {
        MariaClimbPad();
        return;
    }
    MariaStand();
}

void abi_MariaClimbHighFrame(void)
{
    MariaClimbHighFrame();
}


/*
 * @routine 01DE:79B MariaClimbLetGo
 * @run 6D:AF9B
 * WHAT IT DOES: Lets go of the ledge on the jump: the pad's overrides and second forced press cleared, the turn count
 * cleared; with down held, she drops if there is a ladder below her (and stays with none); else she jumps.
 * HOW: MariaClearPadOverrides; TST of zPadHeld; MariaLadderCheck's carry; the tail JMPs to MariaToFall and MariaJump.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaClimbLetGo(void)
{
    LadderCheck ladder;

    JSR_AT(0xAF9E, MariaClearPadOverrides());
    WR8(PVARS->forced_press_b, 0);
    WR8(ZP->fieldc6, 0);
    if (RD8(ZP->pad_held) & PAD_DOWN) {
        JSR_AT(0xAFAB, ladder = MariaLadderCheck());
        if (!ladder.c) {
            return;
        }
        WR8(PVARS->may_leave_top, 0);
        MariaToFall();
        return;
    }
    WR8(PVARS->may_leave_top, 0);
    MariaJump();
}

void abi_MariaClimbLetGo(void)
{
    MariaClimbLetGo();
}


/*
 * @routine 01E0:2C7 MariaReadAtOffset
 * @run 6D:BAC7
 * WHAT IT DOES: RichterReadAtOffset in Maria's overlay: reads the terrain at a point offset from her own X and Y low
 * bytes by a pair from MariaProbeOffsets.
 * HOW: X low plus the table's byte at Y into zTemp00; Y low plus the next becomes the row, its carry the Y high's; the
 * tail JMP to MariaReadOnScreen.
 * WAITS: no.
 * Entry: Y the offset into MariaProbeOffsets. Exit: A the answer (the result); its callers test its bit 2 and read
 * nothing else.
 */
uint8_t MariaReadAtOffset(uint8_t offset)
{
    uint8_t value;
    Sum column, row;

    value = RD8(OBJ->x_lo[OBJECT_PLAYER]);
    column = add_bytes(value, TBL8(MariaProbeOffsets, offset), false);
    WR8(ZP->temp00, column.value);
    value = RD8(OBJ->y_lo[OBJECT_PLAYER]);
    row = add_bytes(value, TBL8(MariaProbeOffsets, offset + 1), false);
    /* The read may run the stage's own code, entered with this add's A and flags and Y the offset. */
    cpu.y = offset;
    abi_ended(ended_of_sum(row));
    return tile_answer(MariaReadOnScreen(row.value, row.carry));
}

void abi_MariaReadAtOffset(void)
{
    cpu.a = MariaReadAtOffset(cpu.y);
    abi_nz(cpu.a);
}


/*
 * @routine 01E0:37A MariaJumpOrClimb
 * @run 6D:BB7A
 * WHAT IT DOES: RichterJumpOrClimb in Maria's overlay: with the jump pressed, the pad's second forced press is
 * cleared and, with down held, the answer is whether there is a ladder below her (MariaLadderCheck); else the jump.
 * HOW: A BSR to MariaJumpPressed; its CLC and SEC tails; the tail JMP to MariaLadderCheck.
 * WAITS: no.
 * Entry: nothing. Exit: C (the result): set when the jump is pressed and down is not held, or down is held and
 * MariaLadderCheck found a ladder; its callers branch on C and read nothing else.
 */
bool MariaJumpOrClimb(void)
{
    LadderCheck ladder;
    bool pressed;

    JSR_AT(0xBB7C, pressed = MariaJumpPressed());
    if (!pressed) {
        return false;                                     /* the BCC into MariaJumpPressed's CLC, RTS */
    }
    WR8(PVARS->forced_press_b, 0);
    if (!(RD8(ZP->pad_held) & PAD_DOWN)) {
        return true;                                      /* into its SEC, RTS */
    }
    ladder = MariaLadderCheck();
    return ladder.c;
}

void abi_MariaJumpOrClimb(void)
{
    abi_flag(P_C, MariaJumpOrClimb());
}


/*
 * @routine 01E0:414 MariaNotePressesB
 * @run 6D:BC14
 * WHAT IT DOES: Keeps this frame's presses of buttons II and I in the pad's second forced press.
 * HOW: Bit 1 of zPadPressed by a BSR to MariaOrForcedPressB, ORed in once more, then bit 0, on into it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read (each goes on to MariaJumpOrClimb, which reads none of it).
 */
void MariaNotePressesB(void)
{
    uint8_t value = (uint8_t)(RD8(ZP->pad_pressed) & PAD_II);

    JSR_AT(0xBC1A, value = MariaOrForcedPressB(value));
    value = (uint8_t)(value | RD8(PVARS->forced_press_b));
    WR8(PVARS->forced_press_b, value);
    value = (uint8_t)(RD8(ZP->pad_pressed) & PAD_I);
    (void)MariaOrForcedPressB(value);
}

void abi_MariaNotePressesB(void)
{
    MariaNotePressesB();
}


/*
 * @routine 01E0:424 MariaOrForcedPressB
 * @run 6D:BC24
 * WHAT IT DOES: ORs A into the pad's second forced press.
 * HOW: ORA, STA.
 * WAITS: no.
 * Entry: A the bits. Exit: A the new PadForcedPressB (the result), which MariaNotePressesB ORs in again.
 */
uint8_t MariaOrForcedPressB(uint8_t bits)
{
    uint8_t value = (uint8_t)(bits | RD8(PVARS->forced_press_b));

    WR8(PVARS->forced_press_b, value);
    return value;
}

void abi_MariaOrForcedPressB(void)
{
    cpu.a = MariaOrForcedPressB(cpu.a);
    abi_nz(cpu.a);
}


/*
 * @routine 01E0:42B MariaItemOrAttack
 * @run 6D:BC2B
 * WHAT IT DOES: On a ledge: the attack button (MariaUseItem); if it did nothing, with button II held and up pressed,
 * her item thrown as MariaUseItem throws it with down held.
 * HOW: A BSR to MariaUseItem; BBR1 of zPadHeld, TST of zPadPressed; branches into MariaUseItem's CLC and its throw.
 * WAITS: no.
 * Entry: nothing. Exit: C (the result) set when an item was used, from the press or a throw; its callers branch on C
 * and read nothing else.
 */
bool MariaItemOrAttack(void)
{
    TurnWindow use;

    JSR_AT(0xBC2D, use = MariaUseItem());
    if (use.end.c_set && use.end.c) {
        return true;
    }
    if ((RD8(ZP->pad_held) & PAD_II) && (RD8(ZP->pad_pressed) & PAD_UP)) {
        use = MariaUseItemFromThrow();                    /* the BRA into MariaUseItem at $BC1C */
        return use.end.c_set && use.end.c;
    }
    return false;                                         /* into MariaUseItem's CLC, RTS */
}

void abi_MariaItemOrAttack(void)
{
    abi_flag(P_C, MariaItemOrAttack());
}
