/*
 * Stage 02's objects, runs BDE5-C226.
 */
#include "stage_obj_ops.h"
#include "object_lift_c.h"
#include "stage_enemies_l7.h"
#include "stage02_objects_c.h"
#include "calls_b.h"

enum {
    BurstIntoTwoPieces051BArgs = 0xBE2A,      /* two pieces: start argument */
    BurstIntoTwoPieces051BCounts = 0xBE2C,    /* two pieces: OBJ_PIECE_NEXT */
    BurstIntoTwoPieces051BXHigh = 0xBE2E,     /* two pieces: X speed high */
    BurstIntoTwoPieces051BXLow = 0xBE30,      /* two pieces: X speed low */
    BurstIntoTwoPieces051BYHigh = 0xBE32,     /* two pieces: Y speed high */
    BurstIntoTwoPieces051BYLow = 0xBE34,      /* two pieces: Y speed low */
    SlowByFacing051BSteps = 0xBF03,           /* a word per facing */
    BySubstate051BBFCASubstates = 0xBFDC,
    SpeedByPlayerSide051BSpeeds = 0xC0BD,     /* X speed words */
    BySubstate051BC0D5Substates = 0xC0E7,
    BreakAndLeapWhenCameraReaches051BSpeeds = 0xC14C,   /* X speed words by side */
    SetHitBoxByFrameTable051BDx = 0xC1A1, SetHitBoxByFrameTable051BDy = 0xC1A7,
    SetHitBoxByFrameTable051BHalfW = 0xC1AD, SetHitBoxByFrameTable051BHalfH = 0xC1B3,
    SetHitBoxByFrameTable051BWorkC = 0xC1B9, SetHitBoxByFrameTable051BWorkB = 0xC1BF,
    SetHitBoxByFrameTable051BRows = 0xC1C5,   /* a row per frame from $29 */
    StepListByNumber051BLists = 0xC213,       /* list addresses */
    PLAYER_SLIDING = 0x03,                    /* the player's state compared here */
};

/* JSR to a routine of this file that keeps the object in X. */
#define CALL(ret, call) do { jsr_push(ret); call; jsr_pop(); } while (0)

/* JSR MoveAndLand with a probe height of 4: the hits (bit 0 landed, bit 1 walled). */
static uint8_t move_and_land(uint8_t slot, uint8_t column, bool carry, uint16_t ret)
{
    Mover m;

    jsr_push(ret);
    m = MoveAndLand(0x04, slot, column, carry);
    jsr_pop();
    return m.hits;
}

/* JSR StopOnLanding with a probe height of 4: true when it landed (its C). */
static bool stop_on_landing(uint8_t slot, uint8_t column, bool carry, uint16_t ret)
{
    Mover m;

    jsr_push(ret);
    m = StopOnLanding(0x04, slot, column, carry);
    jsr_pop();
    return (m.hits & 0x01) != 0;
}

/*
 * @routine 051C:5E5 BurstIntoTwoPieces051B
 * @run 70:BDE5
 * WHAT IT DOES: Starts two kind $4F objects in free slots from $30 with this one's facing and each piece's argument, count and
 * speeds from the tables at $BE2A, then clears this one.
 * HOW: A loop of two; the piece number in zBurstCount.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void BurstIntoTwoPieces051B(uint8_t slot)
{
    uint8_t piece, to, i;

    piece = 0;
    do {
        WR8(ZP->burst_count, piece);
        if (!find_slot(FindFreeSlotFrom30, &to, 0xBDEB)) {
            break;
        }
        start_at_place(0x4F, slot, to, 0xBDF2);
        WR8(OBJ->facing_left[to], RD8(OBJ->facing_left[slot]));
        push8(slot);
        i = RD8(ZP->burst_count);
        WR8(OBJ->start_arg[to], rd8((uint16_t)(BurstIntoTwoPieces051BArgs + i)));
        WR8(OBJ->piece_next[to], rd8((uint16_t)(BurstIntoTwoPieces051BCounts + i)));
        WR8(OBJ->vx_hi[to], rd8((uint16_t)(BurstIntoTwoPieces051BXHigh + i)));
        WR8(OBJ->vx_lo[to], rd8((uint16_t)(BurstIntoTwoPieces051BXLow + i)));
        WR8(OBJ->vy_hi[to], rd8((uint16_t)(BurstIntoTwoPieces051BYHigh + i)));
        WR8(OBJ->vy_lo[to], rd8((uint16_t)(BurstIntoTwoPieces051BYLow + i)));
        slot = pull8();
        piece = (uint8_t)(RD8(ZP->burst_count) + 1);
    } while (piece < 2);
    ClearObject(slot);
}

void abi_BurstIntoTwoPieces051B(void)
{
    BurstIntoTwoPieces051B(cpu.x);
}

/*
 * @routine 051C:636 LoadThenByStartArgSign051B
 * @run 70:BE36
 * WHAT IT DOES: Loads the record and goes to substate 1; with bit 7 of OBJ_START_ARG, also drops the hit box and loop flag bit 6
 * and goes to state 4.
 * HOW: Stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LoadThenByStartArgSign051B(uint8_t slot)
{
    load_record(slot, 0xBE39);
    WR8(OBJ->substate[slot], 0x01);
    if ((RD8(OBJ->start_arg[slot]) & 0x80) == 0) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->loop_flags[slot], (uint8_t)(RD8(OBJ->loop_flags[slot]) & 0xBF));
    WR8(OBJ->state[slot], 0x04);
    WR8(OBJ->substate[slot], 0);
}

void abi_LoadThenByStartArgSign051B(void)
{
    LoadThenByStartArgSign051B(cpu.x);
}

/*
 * @routine 051C:658 SlowAndLandWhileList14_051B
 * @run 70:BE58
 * WHAT IT DOES: Slows the X speed, steps list $14 ($C200) until it ends, then goes to state 2, else moves and lands.
 * HOW: SlowByFacing051B, StepListByNumber051B, MoveAndLand with height 4.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SlowAndLandWhileList14_051B(uint8_t slot)
{
    ListStep step;

    CALL(0xBE5B, SlowByFacing051B(slot));
    CALL(0xBE60, step = StepListByNumber051B(slot, 0x14));
    if (step.step == FRAME_LIST_ENDED) {
        StartState2_051B(slot);
        return;
    }
    (void)move_and_land(slot, step.y, step.step == FRAME_CHANGED, 0xBE6A);
}

void abi_SlowAndLandWhileList14_051B(void)
{
    SlowAndLandWhileList14_051B(cpu.x);
}

/*
 * @routine 051C:66B FaceOffThePlayer051B
 * @run 70:BE6B
 * WHAT IT DOES: Facing as the player faces, goes to $BF92. Else substate 0 steps list $12 and, within $40, goes to substate 1;
 * substate 1 slows, steps list 4 until it ends (state 2) unless the player faces away in state 3, which goes to
 * state $0A facing the other way. Moves and lands while the list runs.
 * HOW: Calls and compares.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FaceOffThePlayer051B(uint8_t slot)
{
    ListStep step;
    uint8_t facing, column, side;
    bool carry;

    facing = RD8(OBJ->facing_left[0]);
    if ((facing ^ RD8(OBJ->facing_left[slot])) == 0) {
        StartState6_051B(slot);
        return;
    }
    if (RD8(OBJ->substate[slot]) == 0) {
        PlayerDistance d;

        CALL(0xBE80, step = StepListByNumber051B(slot, 0x12));
        d = distance_x(slot, 0xBE83);
        column = step.y;
        carry = d.distance >= 0x40;
        if (!carry) {
            restart_animation(slot);
            INC8(OBJ->substate[slot]);
        }
    } else {
        CALL(0xBE95, SlowByFacing051B(slot));
        side = (uint8_t)(side_of_player(slot, 0xBE98) & 0x01);
        if (side != RD8(OBJ->facing_left[slot]) && RD8(OBJ->state[0]) == PLAYER_SLIDING) {
            WR8(OBJ->piece_place[slot], 0x0B);
            CALL(0xBEBE, (void)SpeedByPlayerSide051B(slot));
            WR8(OBJ->state[slot], 0x0A);
            WR8(OBJ->facing_left[slot], (uint8_t)(RD8(OBJ->facing_left[slot]) ^ 0x01));
            WR8(OBJ->substate[slot], 0);
            restart_animation(slot);
            return;
        }
        CALL(0xBEAB, step = StepListByNumber051B(slot, 0x04));
        if (step.step == FRAME_LIST_ENDED) {
            StartState2_051B(slot);
            return;
        }
        column = step.y;
        carry = step.step == FRAME_CHANGED;
    }
    (void)move_and_land(slot, column, carry, 0xBEB5);
}

void abi_FaceOffThePlayer051B(void)
{
    FaceOffThePlayer051B(cpu.x);
}

/*
 * @routine 051C:6D5 LandSlowList8_051B
 * @run 70:BED5
 * WHAT IT DOES: Moves and lands, slows, steps list 8 and goes to state 2 when it ends.
 * HOW: MoveAndLand, SlowByFacing051B, StepListByNumber051B.
 * WAITS: no.
 * Entry: X the object; Y and C as the dispatch left them (MoveAndLand's column and carry). Exit: X kept; no caller
 * reads more (it ends an object's handler).
 */
void LandSlowList8_051B(uint8_t slot, uint8_t y, bool carry)
{
    ListStep step;

    (void)move_and_land(slot, y, carry, 0xBEDA);
    CALL(0xBEDD, SlowByFacing051B(slot));
    CALL(0xBEE2, step = StepListByNumber051B(slot, 0x08));
    if (step.step == FRAME_LIST_ENDED) {
        CALL(0xBEE7, StartState2_051B(slot));
    }
}

void abi_LandSlowList8_051B(void)
{
    LandSlowList8_051B(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 051C:6E8 SlowByFacing051B
 * @run 70:BEE8
 * WHAT IT DOES: Takes the value for the facing in the table at $BF03 from the X speed.
 * HOW: A 16-bit subtraction.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers set Y and the flags again before reading them.
 */
void SlowByFacing051B(uint8_t slot)
{
    uint8_t row, lo, hi, step;
    bool borrow;

    row = (uint8_t)((RD8(OBJ->facing_left[slot]) & 0x01) << 1);
    lo = RD8(OBJ->vx_lo[slot]);
    step = rd8((uint16_t)(SlowByFacing051BSteps + row));
    borrow = lo < step;
    WR8(OBJ->vx_lo[slot], (uint8_t)(lo - step));
    hi = RD8(OBJ->vx_hi[slot]);
    step = rd8((uint16_t)(SlowByFacing051BSteps + 1 + row));
    WR8(OBJ->vx_hi[slot], (uint8_t)(hi - step - borrow));
}

void abi_SlowByFacing051B(void)
{
    SlowByFacing051B(cpu.x);
}

/*
 * @routine 051C:707 List10ThenLand051B
 * @run 70:BF07
 * WHAT IT DOES: Substate 0 steps list $10 and lands ($BF1D); substate 1 is $BF2E.
 * HOW: StepListByNumber051B.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void List10ThenLand051B(uint8_t slot)
{
    ListStep step;

    if (RD8(OBJ->substate[slot]) != 0) {
        List0EThenState2_051B(slot);
        return;
    }
    CALL(0xBF11, step = StepListByNumber051B(slot, 0x10));
    NextSubstateOnLanding051B(slot, step.y, step.step == FRAME_CHANGED);
}

void abi_List10ThenLand051B(void)
{
    List10ThenLand051B(cpu.x);
}

/*
 * @routine 051C:713 List0AThenLand051B
 * @run 70:BF13
 * WHAT IT DOES: Substate 0 steps list $0A and lands ($BF1D); substate 1 is $BF2E.
 * HOW: StepListByNumber051B.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). It runs on into
 * NextSubstateOnLanding051B.
 */
void List0AThenLand051B(uint8_t slot)
{
    ListStep step;

    if (RD8(OBJ->substate[slot]) != 0) {
        List0EThenState2_051B(slot);
        return;
    }
    CALL(0xBF1D, step = StepListByNumber051B(slot, 0x0A));
    NextSubstateOnLanding051B(slot, step.y, step.step == FRAME_CHANGED);
}

void abi_List0AThenLand051B(void)
{
    List0AThenLand051B(cpu.x);
}

/*
 * @routine 051C:71D NextSubstateOnLanding051B
 * @run 70:BF1D
 * WHAT IT DOES: Stops on landing; landed, the next substate with the animation from its start.
 * HOW: StopOnLanding with height 4.
 * WAITS: no.
 * Entry: X the object; Y and C as the frame list's step left them (StopOnLanding's column and carry). Exit: X kept; no
 * caller reads more (it ends an object's handler).
 */
void NextSubstateOnLanding051B(uint8_t slot, uint8_t y, bool carry)
{
    if (!stop_on_landing(slot, y, carry, 0xBF22)) {
        return;
    }
    INC8(OBJ->substate[slot]);
    restart_animation(slot);
}

void abi_NextSubstateOnLanding051B(void)
{
    NextSubstateOnLanding051B(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 051C:72E List0EThenState2_051B
 * @run 70:BF2E
 * WHAT IT DOES: Steps list $0E and goes to state 2 when it ends.
 * HOW: StepListByNumber051B.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void List0EThenState2_051B(uint8_t slot)
{
    ListStep step;

    CALL(0xBF33, step = StepListByNumber051B(slot, 0x0E));
    if (step.step == FRAME_LIST_ENDED) {
        StartState2_051B(slot);
    }
}

void abi_List0EThenState2_051B(void)
{
    List0EThenState2_051B(cpu.x);
}

/*
 * @routine 051C:738 StartState8_051B
 * @run 70:BF38
 * WHAT IT DOES: Velocity by $C0A3 with OBJ_PIECE_PLACE 6, then state 8 from its start.
 * HOW: SpeedByPlayerSide051B and stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartState8_051B(uint8_t slot)
{
    WR8(OBJ->piece_place[slot], 0x06);
    CALL(0xBF40, (void)SpeedByPlayerSide051B(slot));
    WR8(OBJ->state[slot], 0x08);
    WR8(OBJ->substate[slot], 0);
    restart_animation(slot);
}

void abi_StartState8_051B(void)
{
    StartState8_051B(cpu.x);
}

/*
 * @routine 051C:74F DecideByDistance051B
 * @run 70:BF4F
 * WHAT IT DOES: Within $40 backs off ($BF92). Further, unless slot 3 holds a kind under $58 (then $BF81), the pad's bit 6 clear
 * goes to state 8 ($BF38), set to state 7 ($BF65).
 * HOW: DistanceXToPlayer, the kind in slot 3 and BiosPadState.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void DecideByDistance051B(uint8_t slot)
{
    uint8_t distance;

    distance = distance_x(slot, 0xBF52).distance;
    if (distance < 0x40) {
        StartState6_051B(slot);
        return;
    }
    if (RD8(OBJ->kind[3]) == 0 || distance >= 0x58) {
        WaitWhileCharged051B(slot);
        return;
    }
    if ((RD8(PADS->now) & 0x40) == 0) {
        StartState8_051B(slot);
        return;
    }
    StartState7_051B(slot);
}

void abi_DecideByDistance051B(void)
{
    DecideByDistance051B(cpu.x);
}

/*
 * @routine 051C:765 StartState7_051B
 * @run 70:BF65
 * WHAT IT DOES: Velocity by $C0A3 with OBJ_PIECE_PLACE 4, then state 7 rising at -4.
 * HOW: SpeedByPlayerSide051B and stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartState7_051B(uint8_t slot)
{
    WR8(OBJ->piece_place[slot], 0x04);
    CALL(0xBF6D, (void)SpeedByPlayerSide051B(slot));
    WR8(OBJ->state[slot], 0x07);
    WR8(OBJ->vy_hi[slot], 0xFC);
    WR8(OBJ->substate[slot], 0);
    restart_animation(slot);
}

void abi_StartState7_051B(void)
{
    StartState7_051B(cpu.x);
}

/*
 * @routine 051C:781 WaitWhileCharged051B
 * @run 70:BF81
 * WHAT IT DOES: Substate 0: while the player moves toward it, counts OBJ_SWOOP_SPEED_LO out and backs off ($BF92) at zero;
 * otherwise reloads the count ($BFAE). Substate 1 counts down ($BFB7).
 * HOW: PlayerHeadingToObject051B.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void WaitWhileCharged051B(uint8_t slot)
{
    uint8_t differs;
    bool moving;

    if (RD8(OBJ->substate[slot]) != 0) {
        CountThenState2_051B(slot);
        return;
    }
    CALL(0xBF89, moving = PlayerHeadingToObject051B(slot, &differs));
    if (!moving || differs != 0) {
        ReloadWaitThenNext051B(slot);
        return;
    }
    if (DEC8(OBJ->swoop_speed_lo[slot]) != 0) {
        return;
    }
    StartState6_051B(slot);
}

void abi_WaitWhileCharged051B(void)
{
    WaitWhileCharged051B(cpu.x);
}

/*
 * @routine 051C:792 StartState6_051B
 * @run 70:BF92
 * WHAT IT DOES: Velocity by $C0A3 with OBJ_PIECE_PLACE 2, then state 6 rising at -6.
 * HOW: SpeedByPlayerSide051B and stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartState6_051B(uint8_t slot)
{
    WR8(OBJ->piece_place[slot], 0x02);
    CALL(0xBF9A, (void)SpeedByPlayerSide051B(slot));
    WR8(OBJ->state[slot], 0x06);
    WR8(OBJ->vy_hi[slot], 0xFA);
    WR8(OBJ->substate[slot], 0);
    restart_animation(slot);
}

void abi_StartState6_051B(void)
{
    StartState6_051B(cpu.x);
}

/*
 * @routine 051C:7AE ReloadWaitThenNext051B
 * @run 70:BFAE
 * WHAT IT DOES: A wait of $50 in OBJ_SWOOP_SPEED_LO and the next substate.
 * HOW: Stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ReloadWaitThenNext051B(uint8_t slot)
{
    WR8(OBJ->swoop_speed_lo[slot], 0x50);
    INC8(OBJ->substate[slot]);
}

void abi_ReloadWaitThenNext051B(void)
{
    ReloadWaitThenNext051B(cpu.x);
}

/*
 * @routine 051C:7B7 CountThenState2_051B
 * @run 70:BFB7
 * WHAT IT DOES: Counts OBJ_SWOOP_SPEED_LO down and goes to state 2 at zero.
 * HOW: A decrement.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CountThenState2_051B(uint8_t slot)
{
    if (DEC8(OBJ->swoop_speed_lo[slot]) != 0) {
        return;
    }
    StartState2_051B(slot);
}

void abi_CountThenState2_051B(void)
{
    CountThenState2_051B(cpu.x);
}

/*
 * @routine 051C:7BF List6ThenState2_051B
 * @run 70:BFBF
 * WHAT IT DOES: Steps list 6 and goes to state 2 when it ends.
 * HOW: StepListByNumber051B.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void List6ThenState2_051B(uint8_t slot)
{
    ListStep step;

    CALL(0xBFC4, step = StepListByNumber051B(slot, 0x06));
    if (step.step == FRAME_LIST_ENDED) {
        CALL(0xBFC9, StartState2_051B(slot));
    }
}

void abi_List6ThenState2_051B(void)
{
    List6ThenState2_051B(cpu.x);
}

/*
 * @routine 051C:7CA BySubstate051BBFCA
 * @run 70:BFCA
 * WHAT IT DOES: Goes to the substate's handler.
 * HOW: A table of handlers at $BFDC.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void BySubstate051BBFCA(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, BySubstate051BBFCASubstates);
}

void abi_BySubstate051BBFCA(void)
{
    BySubstate051BBFCA(cpu.x);
}

/*
 * @routine 051C:7E2 List0TwiceThenTurn051B
 * @run 70:BFE2
 * WHAT IT DOES: Steps list 0; the second time it ends, counts OBJ_PIECE_PLACE up and sets the speed anew. Moves on ($C012), or
 * while the list runs looks at the player ($C01E) when the step's carry is clear.
 * HOW: StepListByNumber051B and the substate as the count.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void List0TwiceThenTurn051B(uint8_t slot)
{
    ListStep step;
    SpeedSide speed;
    uint8_t substate;

    CALL(0xBFE6, step = StepListByNumber051B(slot, 0x00));
    if (step.step == FRAME_HELD) {
        ChooseAttackByPlayer051B(slot);
        return;
    }
    if (step.step == FRAME_CHANGED) {
        MoveLandThenLookOrJump051B(slot, step.y, true);
        return;
    }
    INC8(OBJ->substate[slot]);
    substate = RD8(OBJ->substate[slot]);
    if (substate != 0x02) {
        MoveLandThenLookOrJump051B(slot, step.y, substate >= 0x02);
        return;
    }
    INC8(OBJ->piece_place[slot]);
    CALL(0xBFFC, speed = SpeedByPlayerSide051B(slot));
    MoveLandThenLookOrJump051B(slot, speed.y, speed.carry);
}

void abi_List0TwiceThenTurn051B(void)
{
    List0TwiceThenTurn051B(cpu.x);
}

/*
 * @routine 051C:7FE List2ThenTurnBack051B
 * @run 70:BFFE
 * WHAT IT DOES: Steps list 2; when it ends, substate 0 with OBJ_PIECE_PLACE 0 and the speed anew. Moves on ($C012), or while the
 * list runs looks at the player ($C01E) when the step's carry is clear.
 * HOW: StepListByNumber051B.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). At the list's end it runs on
 * into MoveLandThenLookOrJump051B.
 */
void List2ThenTurnBack051B(uint8_t slot)
{
    ListStep step;
    SpeedSide speed;

    CALL(0xC003, step = StepListByNumber051B(slot, 0x02));
    if (step.step == FRAME_HELD) {
        ChooseAttackByPlayer051B(slot);
        return;
    }
    if (step.step == FRAME_CHANGED) {
        MoveLandThenLookOrJump051B(slot, step.y, true);
        return;
    }
    WR8(OBJ->substate[slot], 0);
    WR8(OBJ->piece_place[slot], 0);
    CALL(0xC012, speed = SpeedByPlayerSide051B(slot));
    MoveLandThenLookOrJump051B(slot, speed.y, speed.carry);
}

void abi_List2ThenTurnBack051B(void)
{
    List2ThenTurnBack051B(cpu.x);
}

/*
 * @routine 051D:012 MoveLandThenLookOrJump051B
 * @run 71:C012
 * WHAT IT DOES: Moves and lands; off the ground (bit 0 clear) goes to state 7 ($BF65), else looks at the player ($C01E).
 * HOW: MoveAndLand with height 4.
 * WAITS: no.
 * Entry: X the object; Y and C as the step before left them (MoveAndLand's column and carry). Exit: X kept; no caller
 * reads more (it ends an object's handler).
 */
void MoveLandThenLookOrJump051B(uint8_t slot, uint8_t y, bool carry)
{
    if ((move_and_land(slot, y, carry, 0xC017) & 0x01) != 0) {
        ChooseAttackByPlayer051B(slot);
        return;
    }
    StartState7_051B(slot);
}

void abi_MoveLandThenLookOrJump051B(void)
{
    MoveLandThenLookOrJump051B(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 051D:01E ChooseAttackByPlayer051B
 * @run 71:C01E
 * WHAT IT DOES: Within $28 goes to state 3. Under state 3 with the player facing the other way, to state 9. Otherwise, while the
 * player moves away with the list stopped, to state 5.
 * HOW: DistanceXToPlayer, facing, PlayerHeadingToObject051B.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ChooseAttackByPlayer051B(uint8_t slot)
{
    uint8_t facing, differs;
    bool moving;

    if (distance_x(slot, 0xC021).distance < 0x28) {
        WR8(OBJ->piece_place[slot], 0);
        WR8(OBJ->vx_hi[slot], 0);
        WR8(OBJ->vx_lo[slot], 0);
        WR8(OBJ->state[slot], 0x03);
        WR8(OBJ->substate[slot], 0);
        restart_animation(slot);
        return;
    }
    if (RD8(OBJ->state[slot]) < 0x03) {
        facing = RD8(OBJ->facing_left[0]);
        if ((facing ^ RD8(OBJ->facing_left[slot])) != 0) {
            WR8(OBJ->piece_place[slot], 0x08);
            CALL(0xC07E, (void)SpeedByPlayerSide051B(slot));
            WR8(OBJ->state[slot], 0x09);
            restart_animation(slot);
            WR8(OBJ->substate[slot], 0);
            return;
        }
    }
    CALL(0xC037, moving = PlayerHeadingToObject051B(slot, &differs));
    if (!moving || differs != 0) {
        return;
    }
    WR8(OBJ->piece_place[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->swoop_speed_lo[slot], 0x40);
    WR8(OBJ->frame[slot], 0x32);
    CALL(0xC06A, (void)SetHitBoxByFrameTable051B(slot));
    WR8(OBJ->state[slot], 0x05);
    restart_animation(slot);
}

void abi_ChooseAttackByPlayer051B(void)
{
    ChooseAttackByPlayer051B(cpu.x);
}

/*
 * @routine 051D:08D PlayerHeadingToObject051B
 * @run 71:C08D
 * WHAT IT DOES: Carry clear when the player is not moving; else carry set and A bit 0 of the sign of its X speed against the
 * object's facing.
 * HOW: The player's X speed bytes; two ROLs bring the sign to bit 0.
 * WAITS: no.
 * Entry: X the object. Exit: true (C set) when the player moves along X; then *differs (A, Z) is 1 when his speed's
 * sign is not the object's facing, else 0. Not moving: C clear, A 0, Z set.
 */
bool PlayerHeadingToObject051B(uint8_t slot, uint8_t *differs)
{
    uint8_t lo, hi;

    lo = RD8(OBJ->vx_lo[0]);
    if ((lo | RD8(OBJ->vx_hi[0])) == 0) {
        *differs = 0;
        return false;
    }
    hi = RD8(OBJ->vx_hi[0]);
    *differs = (uint8_t)(((hi >> 7) ^ RD8(OBJ->facing_left[slot])) & 0x01);
    return true;
}

void abi_PlayerHeadingToObject051B(void)
{
    uint8_t differs;
    bool moving = PlayerHeadingToObject051B(cpu.x, &differs);

    cpu.a = differs;
    abi_nz(differs);
    abi_flag(P_C, moving);
}

/*
 * @routine 051D:0A3 SpeedByPlayerSide051B
 * @run 71:C0A3
 * WHAT IT DOES: Faces the player and takes the X speed the table at $C0BD holds for the facing and OBJ_PIECE_PLACE.
 * HOW: SideOfPlayer and a word table.
 * WAITS: no.
 * Entry: X the object. Exit: Y the table offset and C the bit shifted out of it (the next MoveAndLand's column and
 * carry where a caller runs on into one).
 */
SpeedSide SpeedByPlayerSide051B(uint8_t slot)
{
    SpeedSide s;
    uint8_t side, row;

    side = (uint8_t)(side_of_player(slot, 0xC0A6) & 0x01);
    WR8(OBJ->facing_left[slot], side);
    row = (uint8_t)(side ^ RD8(OBJ->piece_place[slot]));
    s.carry = (row & 0x80) != 0;
    s.y = (uint8_t)(row << 1);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(SpeedByPlayerSide051BSpeeds + 1 + s.y)));
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(SpeedByPlayerSide051BSpeeds + s.y)));
    return s;
}

void abi_SpeedByPlayerSide051B(void)
{
    SpeedSide s = SpeedByPlayerSide051B(cpu.x);

    cpu.y = s.y;
    abi_flag(P_C, s.carry);
}

/*
 * @routine 051D:0D5 BySubstate051BC0D5
 * @run 71:C0D5
 * WHAT IT DOES: Goes to the substate's handler.
 * HOW: A table of handlers at $C0E7.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void BySubstate051BC0D5(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, BySubstate051BC0D5Substates);
}

void abi_BySubstate051BC0D5(void)
{
    BySubstate051BC0D5(cpu.x);
}

/*
 * @routine 051D:0ED BreakAndLeapWhenCameraReaches051B
 * @run 71:C0ED
 * WHAT IT DOES: Once its X reaches the column in OBJ_START_ARG's low digit: draws the tile script the high digit names, clears the
 * next slot, starts four pieces ($B6ED), records the event, sound $81, and leaps by the player's side.
 * HOW: As BreakWhenCameraReaches051B, then a speed from the table at $C14C and -4 upward.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void BreakAndLeapWhenCameraReaches051B(uint8_t slot)
{
    uint8_t column, item, y, stored, event, byte, row;
    ObjArm pieces;

    if (RD8(OBJ->x_hi[slot]) != 0) {
        return;
    }
    WR8(ZP->temp00, (uint8_t)(RD8(OBJ->start_arg[slot]) & 0x0F));
    column = (uint8_t)(RD8(OBJ->x_lo[slot]) >> 4);
    if (column >= RD8(ZP->temp00)) {
        return;
    }
    item = (uint8_t)(((RD8(OBJ->start_arg[slot]) & 0x70) >> 4) + 1);
    jsr_push(0xC112);
    (void)DrawTileScript(item, 0);
    jsr_pop();
    clear_slot((uint8_t)(slot + 1), 0xC118);
    CALL(0xC11B, pieces = StartFourPiecesWithCount(slot));
    y = pieces.second;                                    /* the last slot searched */
    jsr_push(0xC11E);
    if (RecordObjectEvent(slot, &stored, &event, &byte)) {
        y = byte;
    }
    jsr_pop();
    sound(0x81, slot, y, 0xC123);
    WR8(OBJ->hitbox_on[slot], 0x02);
    WR8(OBJ->loop_flags[slot], (uint8_t)(RD8(OBJ->loop_flags[slot]) | 0x40));
    row = (uint8_t)((side_of_player(slot, 0xC133) & 0x01) << 1);
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(BreakAndLeapWhenCameraReaches051BSpeeds + row)));
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(BreakAndLeapWhenCameraReaches051BSpeeds + 1 + row)));
    WR8(OBJ->vy_hi[slot], 0xFC);
    INC8(OBJ->substate[slot]);
}

void abi_BreakAndLeapWhenCameraReaches051B(void)
{
    BreakAndLeapWhenCameraReaches051B(cpu.x);
}

/*
 * @routine 051D:150 ListCStateTwoOnLanding051B
 * @run 71:C150
 * WHAT IT DOES: Steps list $0C and, on landing, goes to state 2 ($C15C).
 * HOW: StepListByNumber051B, StopOnLanding with height 4.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ListCStateTwoOnLanding051B(uint8_t slot)
{
    ListStep step;

    CALL(0xC155, step = StepListByNumber051B(slot, 0x0C));
    if (!stop_on_landing(slot, step.y, step.step == FRAME_CHANGED, 0xC15A)) {
        return;
    }
    StartState2_051B(slot);
}

void abi_ListCStateTwoOnLanding051B(void)
{
    ListCStateTwoOnLanding051B(cpu.x);
}

/*
 * @routine 051D:15C StartState2_051B
 * @run 71:C15C
 * WHAT IT DOES: Velocity by $C0A3 with OBJ_PIECE_PLACE 0, then state 2 from its start.
 * HOW: SpeedByPlayerSide051B and stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartState2_051B(uint8_t slot)
{
    WR8(OBJ->piece_place[slot], 0);
    CALL(0xC162, (void)SpeedByPlayerSide051B(slot));
    WR8(OBJ->state[slot], 0x02);
    WR8(OBJ->substate[slot], 0);
    restart_animation(slot);
}

void abi_StartState2_051B(void)
{
    StartState2_051B(cpu.x);
}

/*
 * @routine 051D:171 SetHitBoxByFrameTable051B
 * @run 71:C171
 * WHAT IT DOES: The hit box and OBJ_WORK_C and B from the tables, by the frame from $29.
 * HOW: A row index table, then six columns.
 * WAITS: no.
 * Entry: X the object. Exit: Y the frame's row (returned), A its OBJ_WORK_B byte.
 */
uint8_t SetHitBoxByFrameTable051B(uint8_t slot)
{
    uint8_t index, row;

    index = (uint8_t)(RD8(OBJ->frame[slot]) - 0x29);
    row = rd8((uint16_t)(SetHitBoxByFrameTable051BRows + index));
    WR8(OBJ->hitbox_dx[slot], rd8((uint16_t)(SetHitBoxByFrameTable051BDx + row)));
    WR8(OBJ->hitbox_dy[slot], rd8((uint16_t)(SetHitBoxByFrameTable051BDy + row)));
    WR8(OBJ->hitbox_half_w[slot], rd8((uint16_t)(SetHitBoxByFrameTable051BHalfW + row)));
    WR8(OBJ->hitbox_half_h[slot], rd8((uint16_t)(SetHitBoxByFrameTable051BHalfH + row)));
    WR8(OBJ->work_c[slot], rd8((uint16_t)(SetHitBoxByFrameTable051BWorkC + row)));
    WR8(OBJ->work_b[slot], rd8((uint16_t)(SetHitBoxByFrameTable051BWorkB + row)));
    return row;
}

void abi_SetHitBoxByFrameTable051B(void)
{
    uint8_t row = SetHitBoxByFrameTable051B(cpu.x);

    cpu.y = row;
    cpu.a = rd8((uint16_t)(SetHitBoxByFrameTable051BWorkB + row));
    abi_nz(cpu.a);
}

/*
 * @routine 051D:200 StepListByNumber051B
 * @run 71:C200
 * WHAT IT DOES: Steps the list the table at $C213 names for Y, then sets the hit box by the frame ($C171), keeping the step's flags.
 * HOW: PHP and PLP around the call.
 * WAITS: no.
 * Entry: X the object, Y the list's number (doubled). Exit: the step's flags (Z the list ended, C the frame changed:
 * the PLP), and Y the hit box row (returned), A that row's OBJ_WORK_B byte.
 */
ListStep StepListByNumber051B(uint8_t slot, uint8_t number)
{
    ListStep r;
    uint8_t y;

    WR8(ZP->temp10, rd8((uint16_t)(StepListByNumber051BLists + number)));
    WR8(ZP->temp11, rd8((uint16_t)(StepListByNumber051BLists + 1 + number)));
    y = number;
    jsr_push(0xC20D);
    r.step = StepObjectFrames(slot, &y);
    jsr_pop();
    step_frames_exit_shim(r.step, y);
    push8((uint8_t)(cpu.p | P_B));                        /* PHP: the step's flags across the hit box */
    jsr_push(0xC211);
    r.y = SetHitBoxByFrameTable051B(slot);
    jsr_pop();
    cpu.p = pull8();
    return r;
}

void abi_StepListByNumber051B(void)
{
    ListStep r = StepListByNumber051B(cpu.x, cpu.y);

    cpu.y = r.y;
    cpu.a = rd8((uint16_t)(SetHitBoxByFrameTable051BWorkB + r.y));
}
