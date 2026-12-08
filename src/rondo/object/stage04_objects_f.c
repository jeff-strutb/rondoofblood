/*
 * Stage 04's objects, runs C829-CC78.
 */
#include "stage_obj_ops.h"
#include "object_lift_c.h"
#include "stage04_objects_e.h"
#include "stage04_objects_f.h"
#include "calls_b.h"

enum {
    RaiseSixSegments07DEList = 0xC8BC,          /* a frame list */
    HomingOnPlayer07DEList = 0xC922,            /* a frame list */
    ByState07DEC934States = 0xC946,
    SegmentWaitForBody07DEFrames = 0xC970,      /* frames by segment */
    SegmentSwing07DEPulls = 0xC9F6,             /* acceleration words by half */
    ByState07DECA31States = 0xCA43,
    EmitOneOfEight07DEKinds = 0xCAA9,           /* eight kinds */
    AscendHitThenByState07DEStates = 0xCADC,
    SetUpGhost07DELives = 0xCB72,               /* lives */
    RandomPlaceByScroll07DEX = 0xCB9C,          /* eight X */
    RandomPlaceByScroll07DEY = 0xCBA4,          /* four Y */
    ShiftByScrollDirection07DESteps = 0xCBC7,   /* X words by direction */
    GhostDrift07DELeaps = 0xCC79,               /* X speed words */
    GhostDrift07DEList = 0xCC89,                /* a frame list */
};

/* JSR to a routine of this file. */
#define CALL(ret, call) do { jsr_push(ret); call; jsr_pop(); } while (0)

/* zPlaneRowsLeft and SpriteFlipMask (the scale's high and low bytes) into a speed's high and low bytes. */
static void speed_from_scale(uint16_t hi_column, uint16_t lo_column, uint8_t slot)
{
    WR8_IDX(hi_column, slot, RD8(ZP->plane_rows_left));
    WR8_IDX(lo_column, slot, RD8(ZP->sprite_flip_mask));
}

/*
 * @routine 07DE:029 AdvanceWhenRiderHit07DE
 * @run 71:C829
 * WHAT IT DOES: On the first screen follows its rider ($C83D); once the object OBJ_START_ARG names is hit, goes on.
 * HOW: A read of that object's hit type.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void AdvanceWhenRiderHit07DE(uint8_t slot)
{
    uint8_t rider;

    if (RD8(OBJ->x_hi[slot]) != 0) {
        return;
    }
    CALL(0xC831, FollowCarrier07DE(slot));
    rider = RD8(OBJ->start_arg[slot]);
    if (RD8(OBJ->hit_taken[rider]) == 0) {
        return;
    }
    INC8(OBJ->state[slot]);
}

void abi_AdvanceWhenRiderHit07DE(void)
{
    AdvanceWhenRiderHit07DE(cpu.x);
}

/*
 * @routine 07DE:03D FollowCarrier07DE
 * @run 71:C83D
 * WHAT IT DOES: With an argument under $80, on the first screen: takes the place of the object it names and moves down 4.
 * HOW: CopyObjectPlaceBack and a tail jump to ApplyVelocityY.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers read no register after it.
 */
void FollowCarrier07DE(uint8_t slot)
{
    uint8_t high;

    if (RD8(OBJ->start_arg[slot]) & 0x80) {
        return;
    }
    high = RD8(OBJ->x_hi[slot]);
    if ((high | RD8(OBJ->y_hi[slot])) != 0) {
        return;
    }
    copy_place_back(RD8(OBJ->start_arg[slot]), slot, 0xC850);
    WR8(OBJ->vy_hi[slot], 0x04);
    (void)ApplyVelocityY(slot);
}

void abi_FollowCarrier07DE(void)
{
    FollowCarrier07DE(cpu.x);
}

/*
 * @routine 07DE:059 RaiseSixSegments07DE
 * @run 71:C859
 * WHAT IT DOES: Follows its rider (argument $FF bobs first) and steps the list at $C8BC. At its end: next state with a wait of $F0,
 * a hit box and 3 health, and six kind $35 segments two slots on, with their numbers, waits $03 up by 8 and parent.
 * HOW: A loop of ClearObjectInY and StartObjectAtPlace.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void RaiseSixSegments07DE(uint8_t slot)
{
    uint8_t segment, y = 0;

    CALL(0xC85C, FollowCarrier07DE(slot));
    if (RD8(OBJ->start_arg[slot]) == 0xFF) {
        CALL(0xC866, BobSlowlyOnCosine07DD(slot));
    }
    if (step_list(slot, RaiseSixSegments07DEList, &y, 0xC871) != FRAME_LIST_ENDED) {
        return;
    }
    restart_animation(slot);
    INC8(OBJ->state[slot]);
    WR8(OBJ->piece_next[slot], 0xF0);
    WR8(OBJ->hitbox_on[slot], 0x02);
    WR8(OBJ->health[slot], 0x03);
    segment = (uint8_t)(slot + 2);
    WR8(ZP->temp00, 0x06);
    WR8(ZP->temp01, 0x03);
    WR8(ZP->temp02, 0);
    do {
        clear_slot(segment, 0xC89C);
        start_at_place(0x35, slot, segment, 0xC8A1);
        WR8(OBJ->work_l[segment], slot);
        y = RD8(ZP->temp01);
        WR8(OBJ->piece_next[segment], y);
        WR8(ZP->temp01, (uint8_t)(y + 0x08));
        WR8(OBJ->knock_forward[segment], RD8(ZP->temp02));
        INC8(ZP->temp02);
        segment++;
    } while (DEC8(ZP->temp00) != 0);
}

void abi_RaiseSixSegments07DE(void)
{
    RaiseSixSegments07DE(cpu.x);
}

/*
 * @routine 07DE:0C9 HomingOnPlayer07DE
 * @run 71:C8C9
 * WHAT IT DOES: Steps the list at $C922, turns its angle toward the player 32 dots up by one, and moves at a speed that pulses on
 * the cosine of OBJ_FALL_LO ($0140 plus).
 * HOW: AngleToPlayerOffset, TurnAngleToward, ScaleByCosine, SetVelocityFromAngle.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void HomingOnPlayer07DE(uint8_t slot)
{
    AngleExit aim;
    TurnAngleResult turn;
    uint8_t lo, y = 0;
    bool carry;

    (void)step_list(slot, HomingOnPlayer07DEList, &y, 0xC8D4);
    WR8(ZP->temp08, 0);
    WR8(ZP->temp09, 0);
    WR8(ZP->temp0a, 0xE0);
    WR8(ZP->temp0b, 0xFF);
    CALL(0xC8E3, aim = AngleToPlayerOffset(slot));
    WR8(ZP->temp02, aim.a);
    WR8(ZP->temp00, 0x01);
    WR8(ZP->temp01, RD8(OBJ->piece_next[slot]));
    CALL(0xC8F1, turn = TurnAngleToward());
    WR8(OBJ->piece_next[slot], turn.equal ? turn.angle : turn.last.value);
    WR8(ZP->temp00, 0xC0);
    WR8(ZP->temp01, 0x00);
    scale_by(ScaleByCosine, RD8(OBJ->fall_lo[slot]), 0xC902);
    WR8(OBJ->fall_lo[slot], (uint8_t)(RD8(OBJ->fall_lo[slot]) + 2));
    lo = RD8(ZP->sprite_flip_mask);
    carry = lo + 0x40u > 0xFF;
    WR8(ZP->temp00, (uint8_t)(lo + 0x40));
    WR8(ZP->temp01, (uint8_t)(RD8(ZP->plane_rows_left) + 1 + carry));
    velocity_from_angle(RD8(OBJ->piece_next[slot]), slot, 0xC91E);
    move(slot, 0xC921);
}

void abi_HomingOnPlayer07DE(void)
{
    HomingOnPlayer07DE(cpu.x);
}

/*
 * @routine 07DE:12B CountThenClear07DE
 * @run 71:C92B
 * WHAT IT DOES: Counts OBJ_PIECE_PLACE out and clears the object.
 * HOW: A countdown.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CountThenClear07DE(uint8_t slot)
{
    if (DEC8(OBJ->piece_place[slot]) == 0) {
        ClearObject(slot);
    }
}

void abi_CountThenClear07DE(void)
{
    CountThenClear07DE(cpu.x);
}

/*
 * @routine 07DE:134 ByState07DEC934
 * @run 71:C934
 * WHAT IT DOES: Goes to the state's handler.
 * HOW: A table of handlers at $C946.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void ByState07DEC934(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ByState07DEC934States);
}

void abi_ByState07DEC934(void)
{
    ByState07DEC934(cpu.x);
}

/*
 * @routine 07DE:14C SegmentWaitForBody07DE
 * @run 71:C94C
 * WHAT IT DOES: Follows its body; once the body is in state 3, counts OBJ_PIECE_NEXT out, takes its frame and a wait of $40.
 * HOW: The body's slot in OBJ_WORK_L.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SegmentWaitForBody07DE(uint8_t slot)
{
    uint8_t body, segment;

    body = RD8(OBJ->work_l[slot]);
    copy_place_back(body, slot, 0xC952);
    if (RD8(OBJ->state[body]) < 0x03) {
        return;
    }
    if (DEC8(OBJ->piece_next[slot]) != 0) {
        return;
    }
    segment = RD8(OBJ->knock_forward[slot]);
    WR8(OBJ->frame[slot], rd8((uint16_t)(SegmentWaitForBody07DEFrames + segment)));
    WR8(OBJ->piece_place[slot], 0x40);
    INC8(OBJ->state[slot]);
}

void abi_SegmentWaitForBody07DE(void)
{
    SegmentWaitForBody07DE(cpu.x);
}

/*
 * @routine 07DE:176 SegmentSwing07DE
 * @run 71:C976
 * WHAT IT DOES: Takes the body's attribute and its place along the chain ($C9FE); its attack power out, becomes kind $9B with
 * sound $10. Else swings: the radius grows to six steps, and the angle swings by a pendulum of two accelerations.
 * HOW: ScaleByCosine; a 16-bit angle and speed.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SegmentSwing07DE(uint8_t slot)
{
    uint8_t body, row, lo, add;
    unsigned sum;
    bool carry;

    body = RD8(OBJ->work_l[slot]);
    WR8(OBJ->sprite_attr[slot], RD8(OBJ->sprite_attr[body]));
    CALL(0xC982, PlaceAlongChain07DE(slot));
    if (RD8(OBJ->attack_power[slot]) != 0 && DEC8(OBJ->attack_power[slot]) == 0) {
        sound_on_screen(0x10, slot, 0, 0xC991);           /* SetVelocityFromAngle left Y 0 */
        WR8(OBJ->kind[slot], 0x9B);
        WR8(OBJ->state[slot], 0);
        return;
    }
    if (RD8(OBJ->work_j[slot]) < 0x06) {
        lo = RD8(OBJ->work_k[slot]);
        WR8(OBJ->work_k[slot], (uint8_t)(lo + 0x08));
        if (lo + 0x08u > 0xFF) {
            INC8(OBJ->work_j[slot]);
        }
    }
    WR8(ZP->temp01, 0x04);
    WR8(ZP->temp00, 0x00);
    scale_by(ScaleByCosine, RD8(OBJ->swoop_speed_hi[slot]), 0xC9BD);
    lo = RD8(OBJ->swoop_speed_lo[slot]);
    add = RD8(ZP->sprite_flip_mask);
    carry = lo + add > 0xFF;
    WR8(OBJ->swoop_speed_lo[slot], (uint8_t)(lo + add));
    lo = RD8(OBJ->piece_place[slot]);
    WR8(OBJ->piece_place[slot], (uint8_t)(lo + RD8(ZP->plane_rows_left) + carry));
    row = (uint8_t)((RD8(OBJ->rain_count[slot]) & 0x03) << 1);
    lo = RD8(OBJ->fall_lo[slot]);
    add = rd8((uint16_t)(SegmentSwing07DEPulls + row));
    carry = lo + add > 0xFF;
    WR8(OBJ->fall_lo[slot], (uint8_t)(lo + add));
    sum = (unsigned)RD8(OBJ->swoop_speed_hi[slot]) + rd8((uint16_t)(SegmentSwing07DEPulls + 1 + row)) + carry;
    WR8(OBJ->swoop_speed_hi[slot], (uint8_t)sum);
    if (sum <= 0xFF) {
        return;
    }
    WR8(OBJ->piece_place[slot], 0x40);
    WR8(OBJ->swoop_speed_lo[slot], 0);
    INC8(OBJ->rain_count[slot]);
}

void abi_SegmentSwing07DE(void)
{
    SegmentSwing07DE(cpu.x);
}

/*
 * @routine 07DE:1FE PlaceAlongChain07DE
 * @run 71:C9FE
 * WHAT IT DOES: Places itself at radius OBJ_WORK_J-K and angle OBJ_PIECE_PLACE from the segment before: the first from two slots
 * before and 4 down, others from the one before.
 * HOW: CopyObjectPlaceBack, SetVelocityFromAngle, ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept, Y 0 (SetVelocityFromAngle's, which ApplyVelocity keeps); SegmentSwing07DE's sound
 * takes that Y.
 */
void PlaceAlongChain07DE(uint8_t slot)
{
    uint8_t lo;

    if (RD8(OBJ->knock_forward[slot]) != 0) {
        copy_place_back((uint8_t)(slot - 1), slot, 0xCA09);
    } else {
        copy_place_back((uint8_t)(slot - 2), slot, 0xCA0F);
        lo = RD8(OBJ->y_lo[slot]);
        WR8(OBJ->y_lo[slot], (uint8_t)(lo + 0x04));
        if (lo + 0x04u > 0xFF) {
            INC8(OBJ->y_hi[slot]);
        }
    }
    WR8(ZP->temp00, RD8(OBJ->work_k[slot]));
    WR8(ZP->temp01, RD8(OBJ->work_j[slot]));
    velocity_from_angle(RD8(OBJ->piece_place[slot]), slot, 0xCA2D);
    move(slot, 0xCA30);
}

void abi_PlaceAlongChain07DE(void)
{
    PlaceAlongChain07DE(cpu.x);
}

/*
 * @routine 07DE:231 ByState07DECA31
 * @run 71:CA31
 * WHAT IT DOES: Goes to the state's handler.
 * HOW: A table of handlers at $CA43.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void ByState07DECA31(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ByState07DECA31States);
}

void abi_ByState07DECA31(void)
{
    ByState07DECA31(cpu.x);
}

/*
 * @routine 07DE:247 FaceFrameTowardPlayer07DE
 * @run 71:CA47
 * WHAT IT DOES: Takes the attribute and place of the slot below and the frame for the angle to the player.
 * HOW: AngleToPlayer in eighths from frame $85.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FaceFrameTowardPlayer07DE(uint8_t slot)
{
    uint8_t before = (uint8_t)(slot - 1);
    AngleExit angle;

    WR8(OBJ->sprite_attr[slot], rd8((uint16_t)(OBJ_SPRITE_ATTR - 1 + slot)));   /* OBJ_SPRITE_ATTR-1,X */
    jsr_push(0xCA54);
    (void)CopyObjectPlace(before, slot);
    jsr_pop();
    CALL(0xCA58, angle = AngleToPlayer(slot));
    WR8(OBJ->frame[slot], (uint8_t)(((uint8_t)(angle.a + 0x10) >> 5) + 0x85));
}

void abi_FaceFrameTowardPlayer07DE(void)
{
    FaceFrameTowardPlayer07DE(cpu.x);
}

/*
 * @routine 07DE:267 EmitFourThenWait07DE
 * @run 71:CA67
 * WHAT IT DOES: State 0: loads the record, sets raster effect $19 with argument $C8 and emits four times ($CA8C). Later counts
 * OBJ_PIECE_NEXT out between emissions.
 * HOW: A loop with Y on the stack.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void EmitFourThenWait07DE(uint8_t slot)
{
    uint8_t i;

    if (RD8(OBJ->state[slot]) != 0) {
        if (RD8(OBJ->piece_next[slot]) == 0) {
            EmitOneOfEight07DE(slot);
            return;
        }
        DEC8(OBJ->piece_next[slot]);
        return;
    }
    load_record(slot, 0xCA6F);
    WR8(ZP->raster_effect, 0x19);
    WR8(ZP->raster_arg, 0xC8);
    i = 0;
    do {
        push8(i);
        CALL(0xCA7C, EmitOneOfEight07DE(slot));
        i = (uint8_t)(pull8() + 1);
    } while (i < 0x04);
}

void abi_EmitFourThenWait07DE(void)
{
    EmitFourThenWait07DE(cpu.x);
}

/*
 * @routine 07DE:28C EmitOneOfEight07DE
 * @run 71:CA8C
 * WHAT IT DOES: Counts OBJ_PIECE_PLACE up and, a slot of $20-$27 free, starts the kind the table gives there with the wait
 * OBJ_START_ARG.
 * HOW: FindEmptyOf20to27_07DE.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers read no register after it.
 */
void EmitOneOfEight07DE(uint8_t slot)
{
    uint8_t to, kind, index;
    bool found;

    INC8(OBJ->piece_place[slot]);
    CALL(0xCA92, found = FindEmptyOf20to27_07DE(&to));
    if (!found) {
        return;
    }
    push8(to);
    index = (uint8_t)(RD8(OBJ->piece_place[slot]) & 0x07);
    kind = rd8((uint16_t)(EmitOneOfEight07DEKinds + index));
    to = pull8();
    start_at_place(kind, slot, to, 0xCAA2);
    WR8(OBJ->piece_next[slot], RD8(OBJ->start_arg[slot]));
}

void abi_EmitOneOfEight07DE(void)
{
    EmitOneOfEight07DE(cpu.x);
}

/*
 * @routine 07DE:2B1 FindEmptyOf20to27_07DE
 * @run 71:CAB1
 * WHAT IT DOES: Clears and gives in Y the first empty slot of $20-$27, carry set; carry clear when none is.
 * HOW: A walk of the kinds, then ClearObjectInY.
 * WAITS: no.
 * Entry: nothing. Exit: true (C set) with Y the first empty slot of $20 to $27, cleared; else C clear, Y $28.
 */
bool FindEmptyOf20to27_07DE(uint8_t *found)
{
    uint8_t slot;

    for (slot = 0x20; slot < 0x28; slot++) {
        if (RD8(OBJ->kind[slot]) == 0) {
            *found = slot;
            clear_slot(slot, 0xCAC2);
            return true;
        }
    }
    *found = slot;
    return false;
}

void abi_FindEmptyOf20to27_07DE(void)
{
    uint8_t found;
    bool empty = FindEmptyOf20to27_07DE(&found);

    cpu.y = found;
    abi_flag(P_C, empty);
}

/*
 * @routine 07DE:2C4 AscendHitThenByState07DE
 * @run 71:CAC4
 * WHAT IT DOES: Counts the rise down ($CAF0), takes a hit ($CB13) and goes to the state's handler.
 * HOW: A table of handlers at $CADC.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void AscendHitThenByState07DE(uint8_t slot)
{
    CALL(0xCAC7, CountRiseTime07DE(slot));
    CALL(0xCACA, DieWhenHit07DE(slot));
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, AscendHitThenByState07DEStates);
}

void abi_AscendHitThenByState07DE(void)
{
    AscendHitThenByState07DE(cpu.x);
}

/*
 * @routine 07DE:2F0 CountRiseTime07DE
 * @run 71:CAF0
 * WHAT IT DOES: In state 5 counts the 16-bit OBJ_SWOOP_SPEED out and goes to state 8.
 * HOW: A 16-bit decrement.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; AscendHitThenByState07DE reads no register after it.
 */
void CountRiseTime07DE(uint8_t slot)
{
    uint8_t lo, hi;

    if (RD8(OBJ->state[slot]) != 0x05) {
        return;
    }
    lo = RD8(OBJ->swoop_speed_hi[slot]);
    WR8(OBJ->swoop_speed_hi[slot], (uint8_t)(lo - 1));
    hi = (uint8_t)(RD8(OBJ->swoop_speed_lo[slot]) - (lo == 0));
    WR8(OBJ->swoop_speed_lo[slot], hi);
    if ((hi | RD8(OBJ->swoop_speed_hi[slot])) != 0) {
        return;
    }
    WR8(OBJ->state[slot], 0x08);
}

void abi_CountRiseTime07DE(void)
{
    CountRiseTime07DE(cpu.x);
}

/*
 * @routine 07DE:313 DieWhenHit07DE
 * @run 71:CB13
 * WHAT IT DOES: A hit under state 9 turns it into sprite set 3 rising slowly, without a hit box, in state 9.
 * HOW: Stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; AscendHitThenByState07DE reads no register after it.
 */
void DieWhenHit07DE(uint8_t slot)
{
    if ((RD8(OBJ->hit_status[slot]) & 0x80) == 0) {
        return;
    }
    if (RD8(OBJ->state[slot]) >= 0x09) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0);
    restart_animation(slot);
    WR8(OBJ->sprite_set[slot], 0x03);
    WR8(OBJ->frame[slot], 0);
    WR8(OBJ->vy_hi[slot], 0xFE);
    WR8(OBJ->vy_lo[slot], 0xFE);
    WR8(OBJ->state[slot], 0x09);
}

void abi_DieWhenHit07DE(void)
{
    DieWhenHit07DE(cpu.x);
}

/*
 * @routine 07DE:342 SetUpGhost07DE
 * @run 71:CB42
 * WHAT IT DOES: Loads the record with attribute $8F, a random place ($CB7A), random bob phase and life, facing the player, rising
 * at -0.75.
 * HOW: NextRandom and a table.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SetUpGhost07DE(uint8_t slot)
{
    uint8_t row;

    load_record(slot, 0xCB45);
    WR8(OBJ->sprite_attr[slot], 0x8F);
    CALL(0xCB4D, RandomPlaceByScroll07DE(slot));
    WR8(OBJ->work_j[slot], random_byte(0xCB50));
    row = (uint8_t)(random_byte(0xCB56) & 0x03);
    WR8(OBJ->swoop_speed_hi[slot], rd8((uint16_t)(SetUpGhost07DELives + row)));
    WR8(OBJ->facing_left[slot], (uint8_t)(side_of_player(slot, 0xCB62) & 0x01));
    WR8(OBJ->vy_hi[slot], 0xFF);
    WR8(OBJ->vy_lo[slot], 0x40);
}

void abi_SetUpGhost07DE(void)
{
    SetUpGhost07DE(cpu.x);
}

/*
 * @routine 07DE:37A RandomPlaceByScroll07DE
 * @run 71:CB7A
 * WHAT IT DOES: Puts the object at a random X and Y from the tables, shifted to the screen edge the camera moves toward.
 * HOW: Two NextRandom and ShiftByScrollDirection07DE.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; SetUpGhost07DE reads no register after it.
 */
void RandomPlaceByScroll07DE(uint8_t slot)
{
    uint8_t row;

    WR8(OBJ->x_hi[slot], 0);
    WR8(OBJ->y_hi[slot], 0);
    row = (uint8_t)(random_byte(0xCB83) & 0x07);
    WR8(OBJ->x_lo[slot], rd8((uint16_t)(RandomPlaceByScroll07DEX + row)));
    CALL(0xCB8F, ShiftByScrollDirection07DE(slot));
    row = (uint8_t)(random_byte(0xCB92) & 0x03);
    WR8(OBJ->y_lo[slot], rd8((uint16_t)(RandomPlaceByScroll07DEY + row)));
}

void abi_RandomPlaceByScroll07DE(void)
{
    RandomPlaceByScroll07DE(cpu.x);
}

/*
 * @routine 07DE:3A8 ShiftByScrollDirection07DE
 * @run 71:CBA8
 * WHAT IT DOES: When the camera scrolls sideways, moves X by the table's step for its direction.
 * HOW: The sign of ScrollSpeedX.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; RandomPlaceByScroll07DE reads no register after it.
 */
void ShiftByScrollDirection07DE(uint8_t slot)
{
    uint8_t speed, row, lo, add;
    bool carry;

    speed = RD8(SCROLLE->speed_x[0]);
    if (speed == 0) {
        return;
    }
    row = (uint8_t)((speed >> 7) << 1);                    /* ROL, ROL, AND #1: the sign */
    lo = RD8(OBJ->x_lo[slot]);
    add = rd8((uint16_t)(ShiftByScrollDirection07DESteps + row));
    carry = lo + add > 0xFF;
    WR8(OBJ->x_lo[slot], (uint8_t)(lo + add));
    lo = RD8(OBJ->x_hi[slot]);
    WR8(OBJ->x_hi[slot], (uint8_t)(lo + rd8((uint16_t)(ShiftByScrollDirection07DESteps + 1 + row)) + carry));
}

void abi_ShiftByScrollDirection07DE(void)
{
    ShiftByScrollDirection07DE(cpu.x);
}

/*
 * @routine 07DE:3CB SwayAndRise07DE
 * @run 71:CBCB
 * WHAT IT DOES: Sways sideways on the cosine of OBJ_WORK_J and rises; above Y $E0 on the first screen goes on.
 * HOW: ScaleByCosine, ApplyVelocityX and ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SwayAndRise07DE(uint8_t slot)
{
    WR8(ZP->temp00, 0xA0);
    WR8(ZP->temp01, 0x00);
    scale_by(ScaleByCosine, RD8(OBJ->work_j[slot]), 0xCBD9);
    speed_from_scale(COL(OBJ->vx_hi), COL(OBJ->vx_lo), slot);
    move_x(slot, 0xCBE6);
    INC8(OBJ->work_j[slot]);
    move(slot, 0xCBEC);
    if (RD8(OBJ->y_hi[slot]) != 0 || RD8(OBJ->y_lo[slot]) >= 0xE0) {
        return;
    }
    INC8(OBJ->state[slot]);
}

void abi_SwayAndRise07DE(void)
{
    SwayAndRise07DE(cpu.x);
}

/*
 * @routine 07DE:3FC GhostDrift07DE
 * @run 71:CBFC
 * WHAT IT DOES: Steps the list at $CC89, wandering on a sine and cosine and counting its life. While the life lasts, once $38 or
 * more from the player, leaps with a random speed, sound $8F, and goes on.
 * HOW: ScaleBySine and ScaleByCosine.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void GhostDrift07DE(uint8_t slot)
{
    uint8_t row, y = 0;

    (void)step_list(slot, GhostDrift07DEList, &y, 0xCC07);
    WR8(ZP->temp00, 0x80);
    WR8(ZP->temp01, 0x00);
    scale_by(ScaleBySine, RD8(OBJ->rain_count[slot]), 0xCC15);
    speed_from_scale(COL(OBJ->vy_hi), COL(OBJ->vy_lo), slot);
    move_y(slot, 0xCC22);
    WR8(ZP->temp00, 0xA0);
    WR8(ZP->temp01, 0x00);
    scale_by(ScaleByCosine, RD8(OBJ->work_j[slot]), 0xCC30);
    speed_from_scale(COL(OBJ->vx_hi), COL(OBJ->vx_lo), slot);
    move_x(slot, 0xCC3D);
    INC8(OBJ->rain_count[slot]);
    INC8(OBJ->work_j[slot]);
    if (DEC8(OBJ->swoop_speed_hi[slot]) == 0) {
        return;
    }
    if (distance_x(slot, 0xCC4B).distance < 0x38) {
        return;
    }
    WR8(OBJ->vy_hi[slot], 0xF6);
    WR8(OBJ->vy_lo[slot], 0x80);
    WR8(OBJ->fall_lo[slot], 0x40);
    row = (uint8_t)(random_byte(0xCC61) & 0x0E);
    WR8(OBJ->swoop_speed_lo[slot], rd8((uint16_t)(GhostDrift07DELeaps + 1 + row)));
    WR8(OBJ->swoop_speed_hi[slot], rd8((uint16_t)(GhostDrift07DELeaps + row)));
    sound_on_screen(0x8F, slot, row, 0xCC75);
    INC8(OBJ->state[slot]);
}

void abi_GhostDrift07DE(void)
{
    GhostDrift07DE(cpu.x);
}
