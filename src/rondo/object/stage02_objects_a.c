/*
 * Stage 02's objects, runs B000-BAFF.
 */
#include "stage_obj_ops.h"
#include "object_lift_c.h"
#include "stage_enemies_l7.h"
#include "stage02_objects_a.h"
#include "calls_b.h"

enum {
    BounceSpeeds051BTable = 0xB1C3,             /* eight rows: VX low, high, VY low, high */
    StepListThenFallOrLeave051BList = 0xB21E,
    CountCheckThenByState051BStates = 0xB2FF,
    TurnListThenState2_051BLists = 0xB498,      /* list addresses by OBJ_SWOOP_SPEED_HI xor OBJ_FACING_LEFT */
    LandThenBySubstate051BSubstates = 0xB50E,
    ThrowOnAnimation051BList = 0xB57A,
    ThrowOnAnimation051BKinds = 0xB59D,         /* the thrown kind by throw */
    ThrowOnAnimation051BSpeeds = 0xB5A5,        /* X high and Y high by throw */
    BySubstate051B678Substates = 0xB68A,
    HitThenByState051B730States = 0xB760,
    StepListB819List = 0xB819,
    LandWithSpeedsB7CFSpeeds = 0xB83A,          /* five rows: VX low, high, VY low, high */
    StepThenCountOutOrLand051BList = 0xB86C,
    CountBoxHitByState051B871States = 0xB88C,
    SwayThenState2_051BList = 0xB950,
    SwayThenState2_051BSpeeds = 0xB961,         /* the X speed high byte by direction */
    BySubstate051B963Substates = 0xB975,
    NextAttackFromList051BOrder = 0xB99D,       /* eight substates in turn */
    AnimateThenDropThree051BList = 0xBA06,
};

/* JSR to a routine of this file. */
#define CALL(ret, call) do { jsr_push(ret); call; jsr_pop(); } while (0)

/*
 * @routine 051B:195 BounceSpeeds051B
 * @run 70:B195
 * @stop B1C3
 * WHAT IT DOES: In state 0 loads the record, sets sprite set 4 and picks one of eight speed pairs at random; else goes on at $B203.
 * HOW: A table row of four bytes by NextRandom's low three bits.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void BounceSpeeds051B(uint8_t slot)
{
    uint8_t row;

    if (RD8(OBJ->state[slot]) != 0) {
        StepListThenFallOrLeave051B(slot);
        return;
    }
    load_record(slot, 0xB19D);
    WR8(OBJ->sprite_set[slot], 0x04);
    row = (uint8_t)((random_byte(0xB1A5) & 0x07) << 2);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(BounceSpeeds051BTable + 1 + row)));
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(BounceSpeeds051BTable + row)));
    WR8(OBJ->vy_hi[slot], rd8((uint16_t)(BounceSpeeds051BTable + 3 + row)));
    WR8(OBJ->vy_lo[slot], rd8((uint16_t)(BounceSpeeds051BTable + 2 + row)));
}

void abi_BounceSpeeds051B(void)
{
    BounceSpeeds051B(cpu.x);
}

/*
 * @routine 051B:203 StepListThenFallOrLeave051B
 * @run 70:B203
 * WHAT IT DOES: Steps the list at $B21E; on the first screen below its top (Y high 0 or negative) falls under gravity, else the slot is cleared.
 * HOW: StepObjectFrames, then ApplyGravityUnlimited and ApplyVelocity, or ClearObject.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StepListThenFallOrLeave051B(uint8_t slot)
{
    uint8_t high, y = 0;

    (void)step_list(slot, StepListThenFallOrLeave051BList, &y, 0xB20E);
    high = RD8(OBJ->y_hi[slot]);
    if (high != 0 && (high & 0x80) == 0) {
        ClearObject(slot);
        return;
    }
    (void)gravity_unlimited(slot, 0xB21B);
    (void)ApplyVelocity(slot);
}

void abi_StepListThenFallOrLeave051B(void)
{
    StepListThenFallOrLeave051B(cpu.x);
}

/*
 * @routine 051B:2E7 CountCheckThenByState051B
 * @run 70:B2E7
 * WHAT IT DOES: Counts OBJ_WORK_F up, runs the hit check at $B30D and goes to the state's handler.
 * HOW: A table of handlers at $B2FF.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void CountCheckThenByState051B(uint8_t slot)
{
    INC8(OBJ->swoop_speed_lo[slot]);
    CALL(0xB2ED, (void)StateSixOnStatusBit7(slot));
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, CountCheckThenByState051BStates);
}

void abi_CountCheckThenByState051B(void)
{
    CountCheckThenByState051B(cpu.x);
}

/*
 * @routine 051B:475 TurnListThenState2_051B
 * @run 70:B475
 * WHAT IT DOES: Runs $B4B0 for the hit box, steps the list picked by the swoop speed and facing, and when it ends sets the box and state 2.
 * HOW: A table of list addresses at $B498.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void TurnListThenState2_051B(uint8_t slot)
{
    uint8_t row;

    CALL(0xB478, SetHitBoxByFrame051B(slot));
    row = RD8(OBJ->swoop_speed_hi[slot]);
    row = (uint8_t)((row ^ RD8(OBJ->facing_left[slot])) << 1);
    WR8(ZP->temp10, rd8((uint16_t)(TurnListThenState2_051BLists + row)));
    WR8(ZP->temp11, rd8((uint16_t)(TurnListThenState2_051BLists + 1 + row)));
    jsr_push(0xB48D);
    if (StepObjectFrames(slot, &row) != FRAME_LIST_ENDED) {
        jsr_pop();
        return;
    }
    jsr_pop();
    CALL(0xB492, (void)SetHitBox0C18(slot));
    WR8(OBJ->state[slot], 0x02);
}

void abi_TurnListThenState2_051B(void)
{
    TurnListThenState2_051B(cpu.x);
}

/*
 * @routine 051B:4B0 SetHitBoxByFrame051B
 * @run 70:B4B0
 * WHAT IT DOES: Sets the hit box by the frame: $0A and $0B stretched ($B4CD), $0D crouched ($B4E2), else the standing box ($B4BF).
 * HOW: Compares, then goes to the arm.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; TurnListThenState2_051B reads no register after it. Otherwise it runs on into
 * SetHitBox0C18.
 */
void SetHitBoxByFrame051B(uint8_t slot)
{
    uint8_t frame;

    frame = RD8(OBJ->frame[slot]);
    if (frame == 0x0A || frame == 0x0B) {
        SetHitBoxStretched051B(slot);
        return;
    }
    if (frame == 0x0D) {
        SetHitBoxCrouched051B(slot);
        return;
    }
    (void)SetHitBox0C18(slot);
}

void abi_SetHitBoxByFrame051B(void)
{
    SetHitBoxByFrame051B(cpu.x);
}

/*
 * @routine 051B:4CD SetHitBoxStretched051B
 * @run 70:B4CD
 * WHAT IT DOES: The stretched hit box: offset -8, 4; half size $14 by $14.
 * HOW: Four stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers read no register after it.
 */
void SetHitBoxStretched051B(uint8_t slot)
{
    WR8(OBJ->hitbox_dx[slot], 0xF8);
    WR8(OBJ->hitbox_dy[slot], 0x04);
    WR8(OBJ->hitbox_half_w[slot], 0x14);
    WR8(OBJ->hitbox_half_h[slot], 0x14);
}

void abi_SetHitBoxStretched051B(void)
{
    SetHitBoxStretched051B(cpu.x);
}

/*
 * @routine 051B:4E2 SetHitBoxCrouched051B
 * @run 70:B4E2
 * WHAT IT DOES: The crouched hit box: offset 9, 2; half size $0C by $17.
 * HOW: Four stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers read no register after it.
 */
void SetHitBoxCrouched051B(uint8_t slot)
{
    WR8(OBJ->hitbox_dx[slot], 0x09);
    WR8(OBJ->hitbox_dy[slot], 0x02);
    WR8(OBJ->hitbox_half_w[slot], 0x0C);
    WR8(OBJ->hitbox_half_h[slot], 0x17);
}

void abi_SetHitBoxCrouched051B(void)
{
    SetHitBoxCrouched051B(cpu.x);
}

/*
 * @routine 051B:4F7 LandThenBySubstate051B
 * @run 70:B4F7
 * WHAT IT DOES: Asks StopOnLanding with height 4, then goes to the substate's handler.
 * HOW: A table of handlers at $B50E.
 * WAITS: no.
 * Entry: X the object; Y and C as the dispatch left them (StopOnLanding's column and carry). Exit: as the substate's
 * handler leaves them.
 */
void LandThenBySubstate051B(uint8_t slot, uint8_t y, bool carry)
{
    (void)stop_on_landing(slot, y, carry, 0xB4FC);
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, LandThenBySubstate051BSubstates);
}

void abi_LandThenBySubstate051B(void)
{
    LandThenBySubstate051B(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 051B:52F ThrowOnAnimation051B
 * @run 70:B52F
 * WHAT IT DOES: Steps the list at $B57A and clears the object when it ends; at frame $1D or later starts a thrown object in a free slot
 * from $30, its kind and speeds by OBJ_FALL_LO, which counts the throws.
 * HOW: FindFreeSlotFrom30, StartObjectAtPlace, speeds from a table, one step of movement for the new object.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ThrowOnAnimation051B(uint8_t slot)
{
    FrameStep step;
    uint8_t to, throw_number, kind, row, y = 0;

    step = step_list(slot, ThrowOnAnimation051BList, &y, 0xB53A);
    if (step == FRAME_LIST_ENDED) {
        ClearObject(slot);
        return;
    }
    if (step == FRAME_HELD || RD8(OBJ->frame[slot]) < 0x1D) {
        return;
    }
    if (!find_slot(FindFreeSlotFrom30, &to, 0xB54B)) {
        return;
    }
    sound(0x15, slot, to, 0xB552);
    push8(to);
    throw_number = RD8(OBJ->fall_lo[slot]);
    kind = rd8((uint16_t)(ThrowOnAnimation051BKinds + throw_number));
    to = pull8();
    start_at_place(kind, slot, to, 0xB55E);
    push8(slot);
    row = (uint8_t)(RD8(OBJ->fall_lo[slot]) << 1);
    WR8(OBJ->vx_hi[to], rd8((uint16_t)(ThrowOnAnimation051BSpeeds + row)));
    WR8(OBJ->vy_hi[to], rd8((uint16_t)(ThrowOnAnimation051BSpeeds + 1 + row)));
    slot = pull8();
    move(to, 0xB575);
    INC8(OBJ->fall_lo[slot]);
}

void abi_ThrowOnAnimation051B(void)
{
    ThrowOnAnimation051B(cpu.x);
}

/*
 * @routine 051B:678 BySubstate051B678
 * @run 70:B678
 * WHAT IT DOES: Goes to the substate's handler.
 * HOW: A table of handlers at $B68A.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void BySubstate051B678(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, BySubstate051B678Substates);
}

void abi_BySubstate051B678(void)
{
    BySubstate051B678(cpu.x);
}

/*
 * @routine 051B:6A1 BreakWhenCameraReaches051B
 * @run 70:B6A1
 * WHAT IT DOES: On the first screen, once its X reaches the column in OBJ_START_ARG's low digit: draws the tile script the high digit
 * names, clears the next slot, starts four pieces ($B6ED), records the event, sound $81, and goes on as the broken thing.
 * HOW: A compare of X high and X low / 16, then the calls in turn.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void BreakWhenCameraReaches051B(uint8_t slot)
{
    uint8_t column, item, y, stored, event, byte;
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
    CALL(0xB6C6, (void)DrawTileScript(item, 0));
    clear_slot((uint8_t)(slot + 1), 0xB6CC);
    CALL(0xB6CF, pieces = StartFourPiecesWithCount(slot));
    y = pieces.second;                                    /* the last slot searched */
    jsr_push(0xB6D2);
    if (RecordObjectEvent(slot, &stored, &event, &byte)) {
        y = byte;
    }
    jsr_pop();
    sound(0x81, slot, y, 0xB6D7);
    WR8(OBJ->hitbox_on[slot], 0x02);
    WR8(OBJ->loop_flags[slot], (uint8_t)(RD8(OBJ->loop_flags[slot]) | 0x40));
    WR8(OBJ->frame[slot], 0x0E);
    INC8(OBJ->substate[slot]);
}

void abi_BreakWhenCameraReaches051B(void)
{
    BreakWhenCameraReaches051B(cpu.x);
}

/*
 * @routine 051B:730 HitThenByState051B730
 * @run 70:B730
 * WHAT IT DOES: Under state 4, a hit (OBJ_HIT_STATUS bit 7) restarts the animation, sets OBJ_PIECE_PLACE $20 and state 4; then goes
 * to the state's handler.
 * HOW: A table of handlers at $B760.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void HitThenByState051B730(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) < 0x04 && (RD8(OBJ->hit_status[slot]) & 0x80) != 0) {
        restart_animation(slot);
        WR8(OBJ->piece_place[slot], 0x20);
        WR8(OBJ->state[slot], 0x04);
    }
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, HitThenByState051B730States);
}

void abi_HitThenByState051B730(void)
{
    HitThenByState051B730(cpu.x);
}

/*
 * @routine 051B:7C4 StepListB819
 * @run 70:B7C4
 * WHAT IT DOES: Steps the list at $B819 and goes on at $B7CF.
 * HOW: StepObjectFrames, then into LandWithSpeedsB7CF.
 * WAITS: no.
 * Entry: X the object, Y as the dispatch left it (the frame list's step keeps it when it holds). Exit: X kept; no
 * caller reads more (it ends an object's handler). It runs on into LandWithSpeedsB7CF.
 */
void StepListB819(uint8_t slot, uint8_t y)
{
    FrameStep step;

    step = step_list(slot, StepListB819List, &y, 0xB7CF);
    LandWithSpeedsB7CF(slot, y, step == FRAME_CHANGED);
}

void abi_StepListB819(void)
{
    StepListB819(cpu.x, cpu.y);
}

/*
 * @routine 051B:7CF LandWithSpeedsB7CF
 * @run 70:B7CF
 * WHAT IT DOES: Asks StopOnLanding with height 6. Against a wall sets OBJ_HIT_STATUS bit 7. On landing takes speeds from the row of
 * four at $B83A that OBJ_WORK_D picks and, while it is under 5, counts it up, with sound $2C the first time.
 * HOW: StopOnLanding with its flags kept by PHP and PLP across the wall test.
 * WAITS: no.
 * Entry: X the object; Y and C as the frame list's step left them (StopOnLanding's column and carry). Exit: X kept; no
 * caller reads more (it ends an object's handler).
 */
void LandWithSpeedsB7CF(uint8_t slot, uint8_t y, bool carry)
{
    Mover m;
    uint8_t row;
    bool landed;

    jsr_push(0xB7D4);
    m = StopOnLanding(0x06, slot, y, carry);
    jsr_pop();
    mover_exit_shim(m, 0x01);
    push8((uint8_t)(cpu.p | P_B));                        /* PHP: the landing's flags across the AND */
    if ((m.hits & 0x02) != 0) {
        cpu.p = pull8();
        WR8(OBJ->hit_status[slot], (uint8_t)(RD8(OBJ->hit_status[slot]) | 0x80));
        return;
    }
    cpu.p = pull8();
    landed = (m.hits & 0x01) != 0;
    if (!landed) {
        return;
    }
    row = (uint8_t)(RD8(OBJ->piece_next[slot]) << 2);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(LandWithSpeedsB7CFSpeeds + 1 + row)));
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(LandWithSpeedsB7CFSpeeds + row)));
    WR8(OBJ->vy_hi[slot], rd8((uint16_t)(LandWithSpeedsB7CFSpeeds + 3 + row)));
    WR8(OBJ->vy_lo[slot], rd8((uint16_t)(LandWithSpeedsB7CFSpeeds + 2 + row)));
    if (RD8(OBJ->piece_next[slot]) >= 0x05) {
        return;
    }
    if (RD8(OBJ->piece_next[slot]) == 0) {
        sound(0x2C, slot, row, 0xB815);
    }
    INC8(OBJ->piece_next[slot]);
}

void abi_LandWithSpeedsB7CF(void)
{
    LandWithSpeedsB7CF(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 051C:052 StepThenCountOutOrLand051B
 * @run 70:B852
 * WHAT IT DOES: Steps the list at $B86C; counts OBJ_PIECE_PLACE down and clears the object at zero, else goes on at $B7CF.
 * HOW: No hit box meanwhile.
 * WAITS: no.
 * Entry: X the object, Y as the dispatch left it (the frame list's step keeps it when it holds, and it reaches the
 * calls after). Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StepThenCountOutOrLand051B(uint8_t slot, uint8_t y)
{
    FrameStep step;

    WR8(OBJ->hitbox_on[slot], 0);
    step = step_list(slot, StepThenCountOutOrLand051BList, &y, 0xB860);
    if (DEC8(OBJ->piece_place[slot]) == 0) {
        ClearObject(slot);
        return;
    }
    LandWithSpeedsB7CF(slot, y, step == FRAME_CHANGED);
}

void abi_StepThenCountOutOrLand051B(void)
{
    StepThenCountOutOrLand051B(cpu.x, cpu.y);
}

/*
 * @routine 051C:071 CountBoxHitByState051B871
 * @run 70:B871
 * WHAT IT DOES: Counts OBJ_WORK_J up, sets the hit box ($B894), checks for a hit ($B8E7) and goes to the state's handler.
 * HOW: A table of handlers at $B88C.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void CountBoxHitByState051B871(uint8_t slot)
{
    INC8(OBJ->work_j[slot]);
    CALL(0xB877, SetHitBoxByFrame051B894(slot));
    CALL(0xB87A, State3WhenHit051B(slot));
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, CountBoxHitByState051B871States);
}

void abi_CountBoxHitByState051B871(void)
{
    CountBoxHitByState051B871(cpu.x);
}

/*
 * @routine 051C:094 SetHitBoxByFrame051B894
 * @run 70:B894
 * WHAT IT DOES: The hit box by the frame: none at frame 0, a long one at 5 and a longer one at 6, else the standing one.
 * HOW: Compares and stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; CountBoxHitByState051B871 reads no register after it.
 */
void SetHitBoxByFrame051B894(uint8_t slot)
{
    uint8_t frame;

    frame = RD8(OBJ->frame[slot]);
    if (frame == 0) {
        WR8(OBJ->hitbox_half_w[slot], 0);
        WR8(OBJ->hitbox_half_h[slot], 0);
        return;
    }
    if (frame == 0x05) {
        WR8(OBJ->hitbox_dx[slot], 0xD4);
        WR8(OBJ->hitbox_dy[slot], 0xF8);
        WR8(OBJ->hitbox_half_w[slot], 0x3C);
        WR8(OBJ->hitbox_half_h[slot], 0x10);
        return;
    }
    if (frame == 0x06) {
        WR8(OBJ->hitbox_dx[slot], 0xC8);
        WR8(OBJ->hitbox_dy[slot], 0xF8);
        WR8(OBJ->hitbox_half_w[slot], 0x48);
        WR8(OBJ->hitbox_half_h[slot], 0x10);
        return;
    }
    WR8(OBJ->hitbox_dx[slot], 0xF4);
    WR8(OBJ->hitbox_dy[slot], 0xF0);
    WR8(OBJ->hitbox_half_w[slot], 0x1C);
    WR8(OBJ->hitbox_half_h[slot], 0x28);
}

void abi_SetHitBoxByFrame051B894(void)
{
    SetHitBoxByFrame051B894(cpu.x);
}

/*
 * @routine 051C:0E7 State3WhenHit051B
 * @run 70:B8E7
 * WHAT IT DOES: Under state 3, a hit (OBJ_HIT_STATUS bit 7) goes to state 3, substate 0.
 * HOW: Two tests.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; CountBoxHitByState051B871 reads no register after it.
 */
void State3WhenHit051B(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) >= 0x03) {
        return;
    }
    if ((RD8(OBJ->hit_status[slot]) & 0x80) == 0) {
        return;
    }
    WR8(OBJ->state[slot], 0x03);
    WR8(OBJ->substate[slot], 0);
}

void abi_State3WhenHit051B(void)
{
    State3WhenHit051B(cpu.x);
}

/*
 * @routine 051C:0FE LoadThenPartTwoSlotsOn051B
 * @run 70:B8FE
 * WHAT IT DOES: Loads the record, clears the slot two on and starts a kind $25 object there at this one's place.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LoadThenPartTwoSlotsOn051B(uint8_t slot)
{
    uint8_t part = (uint8_t)(slot + 2);

    load_record(slot, 0xB901);
    clear_slot(part, 0xB908);
    start_at_place(0x25, slot, part, 0xB90D);
}

void abi_LoadThenPartTwoSlotsOn051B(void)
{
    LoadThenPartTwoSlotsOn051B(cpu.x);
}

/*
 * @routine 051C:10E SwayThenState2_051B
 * @run 70:B90E
 * WHAT IT DOES: Every $40 counts of OBJ_WORK_J goes to state 2. Meanwhile steps the list at $B950 and, on frames that step, moves
 * sideways by the speed OBJ_FALL_LO picks, turning every $20 moves.
 * HOW: StepObjectFrames, ApplyVelocityX, a count in OBJ_SWOOP_SPEED_HI.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SwayThenState2_051B(uint8_t slot)
{
    uint8_t direction, count, y = 0;

    if ((RD8(OBJ->work_j[slot]) & 0x3F) == 0) {
        WR8(OBJ->state[slot], 0x02);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    if (step_list(slot, SwayThenState2_051BList, &y, 0xB929) != FRAME_CHANGED) {
        return;
    }
    direction = RD8(OBJ->fall_lo[slot]);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(SwayThenState2_051BSpeeds + direction)));
    WR8(OBJ->vx_lo[slot], 0);
    move_x(slot, 0xB93A);
    INC8(OBJ->swoop_speed_hi[slot]);
    count = RD8(OBJ->swoop_speed_hi[slot]);
    if (count < 0x20) {
        return;
    }
    WR8(OBJ->fall_lo[slot], (uint8_t)(RD8(OBJ->fall_lo[slot]) ^ 0x01));
    WR8(OBJ->swoop_speed_hi[slot], 0);
}

void abi_SwayThenState2_051B(void)
{
    SwayThenState2_051B(cpu.x);
}

/*
 * @routine 051C:163 BySubstate051B963
 * @run 70:B963
 * WHAT IT DOES: Goes to the substate's handler.
 * HOW: A table of handlers at $B975.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void BySubstate051B963(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, BySubstate051B963Substates);
}

void abi_BySubstate051B963(void)
{
    BySubstate051B963(cpu.x);
}

/*
 * @routine 051C:17F NextAttackFromList051B
 * @run 70:B97F
 * WHAT IT DOES: Takes the next substate from the eight at $B99D, counted by OBJ_SWOOP_SPEED_LO; substate 0 means state 1.
 * HOW: A table read; the animation restarts for another substate.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void NextAttackFromList051B(uint8_t slot)
{
    uint8_t turn, substate;

    turn = (uint8_t)(RD8(OBJ->swoop_speed_lo[slot]) & 0x07);
    INC8(OBJ->swoop_speed_lo[slot]);
    substate = rd8((uint16_t)(NextAttackFromList051BOrder + turn));
    WR8(OBJ->substate[slot], substate);
    if (substate == 0) {
        WR8(OBJ->state[slot], 0x01);
        return;
    }
    restart_animation(slot);
}

void abi_NextAttackFromList051B(void)
{
    NextAttackFromList051B(cpu.x);
}

/*
 * @routine 051C:1A5 SubstateThreeIfNear051B
 * @run 70:B9A5
 * WHAT IT DOES: Half the time, with the player within $70, goes to substate 3; else to the next substate.
 * HOW: NextRandom bit 0, DistanceXToPlayer.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SubstateThreeIfNear051B(uint8_t slot)
{
    if ((random_byte(0xB9A8) & 0x01) != 0 && distance_x(slot, 0xB9AF).distance < 0x70) {
        WR8(OBJ->substate[slot], 0x03);
        return;
    }
    INC8(OBJ->substate[slot]);
}

void abi_SubstateThreeIfNear051B(void)
{
    SubstateThreeIfNear051B(cpu.x);
}

/*
 * @routine 051C:1BD AnimateThenDropThree051B
 * @run 70:B9BD
 * WHAT IT DOES: Steps the list at $BA06. At its end goes to state 1. At step $0F sounds $25 and starts up to three kind $43 objects
 * in free slots from $51, numbered 0 to 2 in OBJ_START_ARG.
 * HOW: A walk over slots $51-$56 for empty ones.
 * WAITS: no.
 * Entry: X the object, Y as the dispatch left it (the sound's Y when the frame list holds). Exit: X kept; no caller
 * reads more (it ends an object's handler).
 */
void AnimateThenDropThree051B(uint8_t slot, uint8_t y)
{
    FrameStep step;
    uint8_t piece;

    step = step_list(slot, AnimateThenDropThree051BList, &y, 0xB9C8);
    if (step == FRAME_LIST_ENDED) {
        WR8(OBJ->piece_place[slot], 0);
        WR8(OBJ->state[slot], 0x01);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    if (RD8(OBJ->anim_step[slot]) != 0x0F) {
        return;
    }
    sound(0x25, slot, y, 0xB9D6);
    WR8(ZP->temp00, 0);
    for (piece = 0x51; piece < 0x57; piece++) {
        if (RD8(OBJ->kind[piece]) != 0) {
            continue;
        }
        clear_slot(piece, 0xB9E2);
        start_at_place(0x43, slot, piece, 0xB9E7);
        WR8(OBJ->start_arg[piece], RD8(ZP->temp00));
        INC8(ZP->temp00);
        if (RD8(ZP->temp00) == 0x03) {
            return;
        }
    }
}

void abi_AnimateThenDropThree051B(void)
{
    AnimateThenDropThree051B(cpu.x, cpu.y);
}
