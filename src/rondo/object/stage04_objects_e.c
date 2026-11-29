/*
 * Stage 04's objects, runs C552-C828.
 */
#include "stage_obj_ops.h"
#include "object_lift_c.h"
#include "stage02_objects_b.h"
#include "stage04_objects_e.h"
#include "calls_b.h"

enum {
    SparkOnFirstScreen07DAList = 0xC573,        /* a frame list */
    EmitAfterWait07DAWaits = 0xC5E7,            /* wait words by number */
    StepThenByState07DDC5EBStates = 0xC600,
    StepList07DDC610List = 0xC610,              /* a frame list */
    HitThenByState07DDC6E1States = 0xC6F6,
    BreakChainOnHit07DAPowers = 0xC740,         /* OBJ_ATTACK_POWER by link */
    BySubstate07DDC770Substates = 0xC782,
    StopAtPlaceOfRider07DAPlaces = 0xC7A9,      /* X by argument */
    BounceToRest07DABounces = 0xC7E3,           /* VY words by bounce */
};

/* JSR to a routine of this file. */
#define CALL(ret, call) do { jsr_push(ret); call; jsr_pop(); } while (0)

/*
 * @routine 07DD:552 SparkOnFirstScreen07DD
 * @run 71:C552
 * WHAT IT DOES: Clears the object off the first screen or without an argument, and when the list at $C573 ends.
 * HOW: StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SparkOnFirstScreen07DD(uint8_t slot)
{
    uint8_t y = 0;

    if (RD8(OBJ->x_hi[slot]) != 0 || RD8(OBJ->start_arg[slot]) == 0) {
        ClearObject(slot);
        return;
    }
    if (step_list(slot, SparkOnFirstScreen07DAList, &y, 0xC56D) == FRAME_LIST_ENDED) {
        ClearObject(slot);
    }
}

void abi_SparkOnFirstScreen07DD(void)
{
    SparkOnFirstScreen07DD(cpu.x);
}

/*
 * @routine 07DD:586 EmitAfterWait07DD
 * @run 71:C586
 * WHAT IT DOES: State 0 loads the record with a wait of $40. When the 16-bit wait is out, starts a kind $31 object (number 0 in a
 * free slot, others in an empty one of $43-$4D) and picks the next wait.
 * HOW: A 16-bit countdown.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void EmitAfterWait07DD(uint8_t slot)
{
    uint8_t lo, hi, to, row;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xC58E);
        WR8(OBJ->piece_place[slot], 0x40);
        return;
    }
    lo = RD8(OBJ->piece_place[slot]);
    if ((lo | RD8(OBJ->piece_next[slot])) != 0) {
        lo = RD8(OBJ->piece_place[slot]);
        WR8(OBJ->piece_place[slot], (uint8_t)(lo - 1));
        hi = RD8(OBJ->piece_next[slot]);
        WR8(OBJ->piece_next[slot], (uint8_t)(hi - (lo == 0)));
        return;
    }
    if (RD8(OBJ->start_arg[slot]) != 0) {
        for (to = 0x43; to < 0x4E; to++) {
            if (RD8(OBJ->kind[to]) == 0) {
                break;
            }
        }
        if (to == 0x4E) {
            return;
        }
    } else if (!find_slot(FindFreeSlotFrom30, &to, 0xC5C3)) {
        return;
    }
    clear_slot(to, 0xC5C8);
    start_at_place(0x31, slot, to, 0xC5CD);
    WR8(OBJ->start_arg[to], RD8(OBJ->start_arg[slot]));
    row = (uint8_t)((RD8(OBJ->start_arg[slot]) & 0x03) << 1);
    WR8(OBJ->piece_place[slot], rd8((uint16_t)(EmitAfterWait07DAWaits + row)));
    WR8(OBJ->piece_next[slot], rd8((uint16_t)(EmitAfterWait07DAWaits + 1 + row)));
}

void abi_EmitAfterWait07DD(void)
{
    EmitAfterWait07DD(cpu.x);
}

/*
 * @routine 07DD:5EB StepThenByState07DDC5EB
 * @run 71:C5EB
 * WHAT IT DOES: Steps the list at $C610 ($C604) and goes to the state's handler.
 * HOW: A table of handlers at $C600.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void StepThenByState07DDC5EB(uint8_t slot)
{
    CALL(0xC5EE, (void)StepList07DDC610(slot));
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, StepThenByState07DDC5EBStates);
}

void abi_StepThenByState07DDC5EB(void)
{
    StepThenByState07DDC5EB(cpu.x);
}

/*
 * @routine 07DD:604 StepList07DDC610
 * @run 71:C604
 * WHAT IT DOES: Steps the list at $C610.
 * HOW: A tail jump to StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: as StepObjectFrames (a tail jump); StepThenByState07DDC5EB reads no register after it.
 */
FrameStep StepList07DDC610(uint8_t slot)
{
    uint8_t y = 0;

    WR8(ZP->temp10, (uint8_t)StepList07DDC610List);
    WR8(ZP->temp11, (uint8_t)(StepList07DDC610List >> 8));
    return StepObjectFrames(slot, &y);
}

void abi_StepList07DDC610(void)
{
    uint8_t y = cpu.y;
    FrameStep step;

    WR8(ZP->temp10, (uint8_t)StepList07DDC610List);
    WR8(ZP->temp11, (uint8_t)(StepList07DDC610List >> 8));
    step = StepObjectFrames(cpu.x, &y);
    step_frames_exit_shim(step, y);
}

/*
 * @routine 07DD:619 ScrollShortOfRightEnd07DD
 * @run 71:C619
 * WHAT IT DOES: As ScrollShortOfRightEnd051B: carry set when the camera is two screens or more short of the right end, or one
 * short with its low byte under $E0.
 * HOW: The same instructions at this address.
 * WAITS: no.
 * Entry: none. Exit: C the answer, A the difference or ScrollXLo.
 */
bool ScrollShortOfRightEnd07DD(uint8_t *last, uint8_t *compared)
{
    return ScrollShortOfRightEnd051B(last, compared);
}

void abi_ScrollShortOfRightEnd07DD(void)
{
    abi_ScrollShortOfRightEnd051B();
}

/*
 * @routine 07DD:633 EnterBySideOrFloat07DD
 * @run 71:C633
 * WHAT IT DOES: With an argument: placed off the right ($C696), then hidden at a random height ($48-$96) with loop flags $20.
 * Without: placed at the right or the left of the screen by the player's side, as EnterFromEdgeBySide051B.
 * HOW: LoadObjectRecord, two NextRandom, ScrollShortOfRightEnd07DD.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void EnterBySideOrFloat07DD(uint8_t slot)
{
    uint8_t player_x, last, compared, offset;
    bool short_of_end;

    load_record(slot, 0xC636);
    if (RD8(OBJ->start_arg[slot]) != 0) {
        CALL(0xC63E, PlaceRightWalkingLeft07DD(slot));
        WR8(OBJ->hitbox_on[slot], 0);
        WR8(OBJ->sprite_flip[slot], 0x80);
        WR8(OBJ->y_hi[slot], 0);
        WR8(ZP->temp00, (uint8_t)((random_byte(0xC64C) & 0x3F) + 0x48));
        offset = (uint8_t)(random_byte(0xC656) & 0x0F);
        WR8(OBJ->y_lo[slot], (uint8_t)(offset + RD8(ZP->temp00)));
        WR8(OBJ->loop_flags[slot], 0x20);
        WR8(OBJ->hit_reaction[slot], 0);
        return;
    }
    player_x = RD8(OBJ->x_lo[0]);
    if (player_x < 0x40) {
        PlaceRightWalkingLeft07DD(slot);
        return;
    }
    if (player_x < 0xC0) {
        CALL(0xC674, short_of_end = ScrollShortOfRightEnd07DD(&last, &compared));
        if (short_of_end && RD8(OBJ->facing_left[0]) == 0) {
            PlaceRightWalkingLeft07DD(slot);
            return;
        }
    }
    WR8(OBJ->facing_left[slot], 0x01);
    WR8(OBJ->x_hi[slot], 0xFF);
    WR8(OBJ->x_lo[slot], 0xF0);
    WR8(OBJ->vx_hi[slot], 0x01);
    WR8(OBJ->vx_lo[slot], 0x40);
    PlaceAbovePlayer07DD(slot);
}

void abi_EnterBySideOrFloat07DD(void)
{
    EnterBySideOrFloat07DD(cpu.x);
}

/*
 * @routine 07DD:696 PlaceRightWalkingLeft07DD
 * @run 71:C696
 * WHAT IT DOES: At X $0110 with X speed $FEC0, then Y from the player's ($C6AA).
 * HOW: Stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers read no register after it. It runs on into PlaceAbovePlayer07DD.
 */
void PlaceRightWalkingLeft07DD(uint8_t slot)
{
    WR8(OBJ->x_hi[slot], 0x01);
    WR8(OBJ->x_lo[slot], 0x10);
    WR8(OBJ->vx_hi[slot], 0xFE);
    WR8(OBJ->vx_lo[slot], 0xC0);
    PlaceAbovePlayer07DD(slot);
}

void abi_PlaceRightWalkingLeft07DD(void)
{
    PlaceRightWalkingLeft07DD(cpu.x);
}

/*
 * @routine 07DD:6AA PlaceAbovePlayer07DD
 * @run 71:C6AA
 * WHAT IT DOES: Y the player's less $10.
 * HOW: A 16-bit subtraction.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers read no register after it.
 */
void PlaceAbovePlayer07DD(uint8_t slot)
{
    uint8_t lo;

    lo = RD8(OBJ->y_lo[0]);
    WR8(OBJ->y_lo[slot], (uint8_t)(lo - 0x10));
    WR8(OBJ->y_hi[slot], (uint8_t)(RD8(OBJ->y_hi[0]) - (lo < 0x10)));
}

void abi_PlaceAbovePlayer07DD(void)
{
    PlaceAbovePlayer07DD(cpu.x);
}

/*
 * @routine 07DD:6BC BobOnCosine07DD
 * @run 71:C6BC
 * WHAT IT DOES: As BobOnCosine051B: Y speed from the cosine of OBJ_WORK_D, magnitude 1.0; moves, and advances the angle by 2.
 * HOW: ScaleByCosine and ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void BobOnCosine07DD(uint8_t slot)
{
    WR8(ZP->temp00, 0x00);
    WR8(ZP->temp01, 0x01);
    scale_by(ScaleByCosine, RD8(OBJ->piece_next[slot]), 0xC6CA);
    WR8(OBJ->vy_hi[slot], RD8(ZP->plane_rows_left));
    WR8(OBJ->vy_lo[slot], RD8(ZP->sprite_flip_mask));
    move(slot, 0xC6D7);
    WR8(OBJ->piece_next[slot], (uint8_t)(RD8(OBJ->piece_next[slot]) + 2));
}

void abi_BobOnCosine07DD(void)
{
    BobOnCosine07DD(cpu.x);
}

/*
 * @routine 07DD:6E1 HitThenByState07DDC6E1
 * @run 71:C6E1
 * WHAT IT DOES: Breaks the chain on a hit ($C702) and goes to the state's handler.
 * HOW: A table of handlers at $C6F6.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void HitThenByState07DDC6E1(uint8_t slot)
{
    CALL(0xC6E4, BreakChainOnHit07DD(slot));
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, HitThenByState07DDC6E1States);
}

void abi_HitThenByState07DDC6E1(void)
{
    HitThenByState07DDC6E1(cpu.x);
}

/*
 * @routine 07DD:702 BreakChainOnHit07DD
 * @run 71:C702
 * WHAT IT DOES: A hit outside state 4: the next slot becomes kind $9C, the six after it lose their hit boxes and pace bits and
 * take attack powers from the table; this one goes to state 4 without a hit box or picture.
 * HOW: A loop over slots X+2 to X+7.
 * WAITS: no.
 * Entry: X the object. Exit: X kept (pushed and pulled); HitThenByState07DDC6E1 reads no register after it.
 */
void BreakChainOnHit07DD(uint8_t slot)
{
    uint8_t link, i;

    if ((RD8(OBJ->hit_status[slot]) & 0x80) == 0) {
        return;
    }
    if (RD8(OBJ->state[slot]) == 0x04) {
        return;
    }
    push8(slot);
    link = (uint8_t)(slot + 1);
    WR8(OBJ->kind[link], 0x9C);
    WR8(OBJ->state[link], 0);
    link++;
    for (i = 0; i < 0x06; i++, link++) {
        WR8(OBJ->attack_power[link], rd8((uint16_t)(BreakChainOnHit07DAPowers + i)));
        WR8(OBJ->hitbox_on[link], 0);
        WR8(OBJ->pace[link], (uint8_t)(RD8(OBJ->pace[link]) & 0x87));
    }
    slot = pull8();
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->frame[slot], 0);
    WR8(OBJ->state[slot], 0x04);
}

void abi_BreakChainOnHit07DD(void)
{
    BreakChainOnHit07DD(cpu.x);
}

/*
 * @routine 07DD:746 LoadWithRider07DD
 * @run 71:C746
 * WHAT IT DOES: Loads the record with a wait of $60 and starts a kind $34 object in the next slot; argument bit 7 goes to state 5,
 * and $FF to substate 2.
 * HOW: ClearObjectInY and StartObjectAtPlace.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LoadWithRider07DD(uint8_t slot)
{
    uint8_t rider = (uint8_t)(slot + 1);

    load_record(slot, 0xC749);
    WR8(OBJ->piece_place[slot], 0x60);
    clear_slot(rider, 0xC754);
    start_at_place(0x34, slot, rider, 0xC759);
    if ((RD8(OBJ->start_arg[slot]) & 0x80) == 0) {
        return;
    }
    WR8(OBJ->state[slot], 0x05);
    if (RD8(OBJ->start_arg[slot]) != 0xFF) {
        return;
    }
    WR8(OBJ->substate[slot], 0x02);
}

void abi_LoadWithRider07DD(void)
{
    LoadWithRider07DD(cpu.x);
}

/*
 * @routine 07DD:770 BySubstate07DDC770
 * @run 71:C770
 * WHAT IT DOES: Goes to the substate's handler.
 * HOW: A table of handlers at $C782.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void BySubstate07DDC770(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, BySubstate07DDC770Substates);
}

void abi_BySubstate07DDC770(void)
{
    BySubstate07DDC770(cpu.x);
}

/*
 * @routine 07DD:788 StopAtPlaceOfRider07DD
 * @run 71:C788
 * WHAT IT DOES: On the first screen, once left of the X the table gives for slot Y's argument, slows to $0020 and goes on.
 * HOW: Y is the caller's; the argument's low seven bits index the table.
 * WAITS: no.
 * Entry: X the object, Y as the dispatch left it (the slot whose OBJ_START_ARG it reads, as the bytes index it). Exit:
 * X kept; no caller reads more (it ends an object's handler).
 */
void StopAtPlaceOfRider07DD(uint8_t slot, uint8_t y)
{
    uint8_t arg;

    if (RD8(OBJ->x_hi[slot]) != 0) {
        return;
    }
    arg = (uint8_t)(RD8(OBJ->start_arg[y]) & 0x7F);
    if (RD8(OBJ->x_lo[slot]) >= rd8((uint16_t)(StopAtPlaceOfRider07DAPlaces + arg))) {
        return;
    }
    WR8(OBJ->vx_hi[slot], 0x00);
    WR8(OBJ->vx_lo[slot], 0x20);
    INC8(OBJ->substate[slot]);
}

void abi_StopAtPlaceOfRider07DD(void)
{
    StopAtPlaceOfRider07DD(cpu.x, cpu.y);
}

/*
 * @routine 07DD:7AD BounceToRest07DD
 * @run 71:C7AD
 * WHAT IT DOES: Falls; landing at Y $B8 on the first screen, bounces up to three times by the table, then goes to state 2.
 * HOW: ApplyGravity and ApplyVelocity; OBJ_WORK_J counts the bounces.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void BounceToRest07DD(uint8_t slot)
{
    uint8_t bounce, row;

    gravity(slot, 0xC7B0);
    move(slot, 0xC7B3);
    if (RD8(OBJ->y_hi[slot]) != 0 || RD8(OBJ->y_lo[slot]) < 0xB8) {
        return;
    }
    WR8(OBJ->y_lo[slot], 0xB8);
    bounce = RD8(OBJ->work_j[slot]);
    if (bounce >= 0x03) {
        StartState2_07DD(slot);
        return;
    }
    row = (uint8_t)(bounce << 1);
    WR8(OBJ->vy_lo[slot], rd8((uint16_t)(BounceToRest07DABounces + row)));
    WR8(OBJ->vy_hi[slot], rd8((uint16_t)(BounceToRest07DABounces + 1 + row)));
    INC8(OBJ->work_j[slot]);
}

void abi_BounceToRest07DD(void)
{
    BounceToRest07DD(cpu.x);
}

/*
 * @routine 07DD:7DD StartState2_07DD
 * @run 71:C7DD
 * WHAT IT DOES: Goes to state 2.
 * HOW: A store.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartState2_07DD(uint8_t slot)
{
    WR8(OBJ->state[slot], 0x02);
}

void abi_StartState2_07DD(void)
{
    StartState2_07DD(cpu.x);
}

/*
 * @routine 07DD:7EB DriftAwayWhenFar07DD
 * @run 71:C7EB
 * WHAT IT DOES: Within $30 of the player, state 2; else drifts left at $FFC0 and bobs ($C7FF).
 * HOW: DistanceXToPlayer, ApplyVelocityX.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). It runs on into
 * BobSlowlyOnCosine07DD.
 */
void DriftAwayWhenFar07DD(uint8_t slot)
{
    if (distance_x(slot, 0xC7EE).distance < 0x30) {
        StartState2_07DD(slot);
        return;
    }
    WR8(OBJ->vx_hi[slot], 0xFF);
    WR8(OBJ->vx_lo[slot], 0xC0);
    move_x(slot, 0xC7FF);
    BobSlowlyOnCosine07DD(slot);
}

void abi_DriftAwayWhenFar07DD(void)
{
    DriftAwayWhenFar07DD(cpu.x);
}

/*
 * @routine 07DD:7FF BobSlowlyOnCosine07DD
 * @run 71:C7FF
 * WHAT IT DOES: Y speed from the cosine of OBJ_WORK_D at $20, moves down it and advances the angle by 2; each turn resets Y to $CE.
 * HOW: ScaleByCosine and ApplyVelocityY.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void BobSlowlyOnCosine07DD(uint8_t slot)
{
    uint8_t angle;

    WR8(ZP->temp00, 0x20);
    WR8(ZP->temp01, 0);
    scale_by(ScaleByCosine, RD8(OBJ->piece_next[slot]), 0xC80B);
    WR8(OBJ->vy_lo[slot], RD8(ZP->sprite_flip_mask));
    WR8(OBJ->vy_hi[slot], RD8(ZP->plane_rows_left));
    move_y(slot, 0xC818);
    angle = RD8(OBJ->piece_next[slot]);
    WR8(OBJ->piece_next[slot], (uint8_t)(angle + 2));
    if (angle + 2u <= 0xFF) {
        return;
    }
    WR8(OBJ->y_lo[slot], 0xCE);
}

void abi_BobSlowlyOnCosine07DD(void)
{
    BobSlowlyOnCosine07DD(cpu.x);
}
