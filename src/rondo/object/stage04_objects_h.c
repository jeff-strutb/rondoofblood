/*
 * Stage 04's objects, runs D029-D9DC.
 */
#include "stage_obj_ops.h"
#include "object_lift_c.h"
#include "stage_enemies_l7.h"
#include "stage04_objects_g.h"
#include "stage04_objects_h.h"
#include "calls_b.h"

enum {
    BatSwoop07DFList = 0xD08F,                  /* a frame list */
    BatSwoop07DFDives = 0xD098,                 /* VX word and VY word, eight dives */
    CandleBox07DFList = 0xD344,                 /* a frame list */
    StandWithBox07DFList = 0xD38E,              /* a frame list */
    ByState07DFD402States = 0xD414,
    LoadBreakable07DFWaits = 0xD3EE,            /* wait by argument */
    LoadBreakable07DFSizes = 0xD3F2,            /* half width and height by argument */
    LoadBreakable07DFOffsets = 0xD3F6,          /* X and Y offsets by argument */
    ByArgument07DFD465Handlers = 0xD3FA,        /* a handler per argument */
    BySubstate07DFD477Substates = 0xD489,
    StartBreakingByArgument07DFFrames = 0xD3EA, /* frame by argument */
    StartBreakingByArgument07DFWaits = 0xD3EC,  /* wait by argument */
    RiseThenBecomeByArgument07DFKinds = 0xD3F0, /* kind by argument */
    RiseThenBecomeByArgument07DFList = 0xD524,  /* a frame list */
    TakeHitByArgument07DFHandlers = 0xD3FE,     /* a handler per argument */
    ByState07DFD52DStates = 0xD53F,
    FlickeringTorch07E0List = 0xD8DF,           /* a frame list */
    FlickeringTorch07E0Scripts = 0xD8EA,        /* two scripts */
    ByState07E0D929States = 0xD93B,
    SLOT_4D_NEAR = 3,                           /* RightOfObject4DWithin's arm with C set: S4_RO_LT, enemies_stage04_temp.c */
    DOOR_PLAYER = 0x05,                         /* the slot whose kind 7 the door waits for */
};

/* JSR to a routine of this file. */
#define CALL(ret, call) do { jsr_push(ret); call; jsr_pop(); } while (0)

/*
 * @routine 07DF:029 BatSwoop07DF
 * @run 71:D029
 * WHAT IT DOES: Steps the list at $D08F, bobbing on the cosine and flying. Within $60 of the player, one time in 128, takes a
 * random dive speed (turned by facing) and goes on.
 * HOW: ScaleByCosine, NextRandom.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void BatSwoop07DF(uint8_t slot)
{
    uint8_t row, y = 0;

    (void)step_list_high_first(slot, BatSwoop07DFList, &y, 0xD034);
    WR8(ZP->temp00, 0x40);
    WR8(ZP->temp01, 0x00);
    scale_by(ScaleByCosine, RD8(OBJ->piece_next[slot]), 0xD042);
    WR8(OBJ->vy_hi[slot], RD8(ZP->plane_rows_left));
    WR8(OBJ->vy_lo[slot], RD8(ZP->sprite_flip_mask));
    move_y(slot, 0xD04F);
    INC8(OBJ->piece_next[slot]);
    move_x(slot, 0xD055);
    if (distance_x(slot, 0xD058).distance >= 0x60) {
        return;
    }
    if (random_byte(0xD05F) >= 0x02) {
        return;
    }
    row = (uint8_t)((random_byte(0xD066) & 0x07) << 2);
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(BatSwoop07DFDives + row)));
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(BatSwoop07DFDives + 1 + row)));
    WR8(OBJ->vy_lo[slot], rd8((uint16_t)(BatSwoop07DFDives + 2 + row)));
    WR8(OBJ->vy_hi[slot], rd8((uint16_t)(BatSwoop07DFDives + 3 + row)));
    if (RD8(OBJ->facing_left[slot]) != 0) {
        negate_x(slot, 0xD08B);
    }
    INC8(OBJ->state[slot]);
}

void abi_BatSwoop07DF(void)
{
    BatSwoop07DF(cpu.x);
}

/*
 * @routine 07DF:0B8 FallBurstAtLine07DF
 * @run 71:D0B8
 * WHAT IT DOES: Steps the list at $D08F and falls, bursting debris at Y $D0-$DF.
 * HOW: DebrisWithSound07DE, ApplyGravityUnlimited.
 * WAITS: no.
 * Entry: X the object, Y as the dispatch left it (the frame list's step keeps it when it holds, and the debris sound
 * takes it). Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FallBurstAtLine07DF(uint8_t slot, uint8_t y)
{
    (void)step_list_high_first(slot, BatSwoop07DFList, &y, 0xD0C3);
    if ((RD8(OBJ->y_lo[slot]) & 0xF0) == 0xD0) {
        CALL(0xD0CF, (void)DebrisWithSound07DE(slot, y));
    }
    (void)gravity_unlimited(slot, 0xD0D2);
    (void)ApplyVelocity(slot);
}

void abi_FallBurstAtLine07DF(void)
{
    FallBurstAtLine07DF(cpu.x, cpu.y);
}

/*
 * @routine 07DF:2E4 CandleBox07DF
 * @run 71:D2E4
 * WHAT IT DOES: State 0 loads the record as frame 1; later steps the list at $D344 and checks for breaking ($D2FD).
 * HOW: StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Past state 0 it runs on into
 * BreakWhenHitOrPassed07DF.
 */
void CandleBox07DF(uint8_t slot)
{
    uint8_t y = 0;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xD2EC);
        WR8(OBJ->frame[slot], 0x01);
        return;
    }
    (void)step_list_high_first(slot, CandleBox07DFList, &y, 0xD2FD);
    BreakWhenHitOrPassed07DF(slot);
}

void abi_CandleBox07DF(void)
{
    CandleBox07DF(cpu.x);
}

/*
 * @routine 07DF:2FD BreakWhenHitOrPassed07DF
 * @run 71:D2FD
 * WHAT IT DOES: Passed by the object in slot $4D within $50, or five hits taken: records the event, becomes the kind
 * OBJ_START_ARG holds, and starts in a free slot from $50 a kind $9C rising (kind $38) or a kind $9B.
 * HOW: RightOfObject4DWithin, FindFreeSlotFrom50.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void BreakWhenHitOrPassed07DF(uint8_t slot)
{
    ObjArm near;
    uint8_t to;

    CALL(0xD302, near = RightOfObject4DWithin(slot, 0x50));
    if (near.arm != SLOT_4D_NEAR && RD8(OBJ->hit_taken[slot]) < 0x05) {
        return;
    }
    record_event(slot, 0xD30E);
    WR8(ZP->temp00, RD8(OBJ->kind[slot]));
    WR8(OBJ->kind[slot], RD8(OBJ->start_arg[slot]));
    WR8(OBJ->invuln_timer[slot], 0x10);
    WR8(OBJ->state[slot], 0);
    if (!find_slot(FindFreeSlotFrom50, &to, 0xD324)) {
        return;
    }
    if (RD8(ZP->temp00) == 0x38) {
        (void)StartTypeAndLaunchUp(slot, to);
        return;
    }
    (void)StartObjectAtPlace(0x9B, slot, to);
}

void abi_BreakWhenHitOrPassed07DF(void)
{
    BreakWhenHitOrPassed07DF(cpu.x);
}

/*
 * @routine 07DF:36D StandWithBox07DF
 * @run 71:D36D
 * WHAT IT DOES: State 0 loads the record as sprite set 6, half height $14; later steps the list at $D38E and checks for
 * breaking ($D2FD).
 * HOW: StepObjectFrames, then into BreakWhenHitOrPassed07DF.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StandWithBox07DF(uint8_t slot)
{
    uint8_t y = 0;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xD375);
        WR8(OBJ->sprite_set[slot], 0x06);
        WR8(OBJ->hitbox_half_h[slot], 0x14);
        return;
    }
    (void)step_list_high_first(slot, StandWithBox07DFList, &y, 0xD38B);
    BreakWhenHitOrPassed07DF(slot);
}

void abi_StandWithBox07DF(void)
{
    StandWithBox07DF(cpu.x);
}

/*
 * @routine 07DF:402 ByState07DFD402
 * @run 71:D402
 * WHAT IT DOES: Goes to the state's handler.
 * HOW: A table of handlers at $D414.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void ByState07DFD402(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ByState07DFD402States);
}

void abi_ByState07DFD402(void)
{
    ByState07DFD402(cpu.x);
}

/*
 * @routine 07DF:41A LoadBreakable07DF
 * @run 71:D41A
 * WHAT IT DOES: Loads the record as frame 5, the hit box and wait the argument picks.
 * HOW: Tables by argument.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LoadBreakable07DF(uint8_t slot)
{
    uint8_t row, arg, wait;

    load_record(slot, 0xD41D);
    WR8(OBJ->frame[slot], 0x05);
    row = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
    WR8(OBJ->hitbox_half_w[slot], rd8((uint16_t)(LoadBreakable07DFSizes + row)));
    WR8(OBJ->hitbox_half_h[slot], rd8((uint16_t)(LoadBreakable07DFSizes + 1 + row)));
    WR8(OBJ->hitbox_dx[slot], rd8((uint16_t)(LoadBreakable07DFOffsets + row)));
    WR8(OBJ->hitbox_dy[slot], rd8((uint16_t)(LoadBreakable07DFOffsets + 1 + row)));
    arg = RD8(OBJ->start_arg[slot]);
    wait = rd8((uint16_t)(LoadBreakable07DFWaits + arg));
    WR8(OBJ->piece_next[slot], wait);
    WR8(OBJ->piece_place[slot], wait);
}

void abi_LoadBreakable07DF(void)
{
    LoadBreakable07DF(cpu.x);
}

/*
 * @routine 07DF:44C CountWhileHit07DF
 * @run 71:D44C
 * WHAT IT DOES: While hit ($D4E1), counts OBJ_PIECE_PLACE down and at zero goes on; otherwise reloads it.
 * HOW: TakeHitByArgument07DF.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CountWhileHit07DF(uint8_t slot)
{
    bool hit;

    CALL(0xD44F, hit = TakeHitByArgument07DF(slot));
    if (!hit) {
        WR8(OBJ->piece_place[slot], RD8(OBJ->piece_next[slot]));
        return;
    }
    if (RD8(OBJ->piece_place[slot]) != 0) {
        DEC8(OBJ->piece_place[slot]);
        return;
    }
    INC8(OBJ->state[slot]);
}

void abi_CountWhileHit07DF(void)
{
    CountWhileHit07DF(cpu.x);
}

/*
 * @routine 07DF:465 ByArgument07DFD465
 * @run 71:D465
 * WHAT IT DOES: Goes to the handler for OBJ_START_ARG.
 * HOW: A table of handlers at $D3FA.
 * WAITS: no.
 * Entry: X the object. Exit: as the argument's handler leaves them.
 */
void ByArgument07DFD465(uint8_t slot)
{
    jump_by_table(ByArgument07DFD465Handlers, RD8(OBJ->start_arg[slot]), slot);
}

void abi_ByArgument07DFD465(void)
{
    ByArgument07DFD465(cpu.x);
}

/*
 * @routine 07DF:477 BySubstate07DFD477
 * @run 71:D477
 * WHAT IT DOES: Goes to the substate's handler.
 * HOW: A table of handlers at $D489.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void BySubstate07DFD477(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, BySubstate07DFD477Substates);
}

void abi_BySubstate07DFD477(void)
{
    BySubstate07DFD477(cpu.x);
}

/*
 * @routine 07DF:48D StartBreakingByArgument07DF
 * @run 71:D48D
 * WHAT IT DOES: The frame and wait the argument picks, sound $3A, next substate.
 * HOW: Tables.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartBreakingByArgument07DF(uint8_t slot)
{
    uint8_t arg;

    arg = RD8(OBJ->start_arg[slot]);
    WR8(OBJ->frame[slot], rd8((uint16_t)(StartBreakingByArgument07DFFrames + arg)));
    WR8(OBJ->piece_place[slot], rd8((uint16_t)(StartBreakingByArgument07DFWaits + arg)));
    sound(0x3A, slot, arg, 0xD4A1);
    INC8(OBJ->substate[slot]);
}

void abi_StartBreakingByArgument07DF(void)
{
    StartBreakingByArgument07DF(cpu.x);
}

/*
 * @routine 07DF:4A5 RiseThenBecomeByArgument07DF
 * @run 71:D4A5
 * WHAT IT DOES: Kind $88 results step the list at $D524. Rises a dot a frame while the wait counts, then records the event and
 * becomes the kind the argument picks at rest.
 * HOW: A table of kinds.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void RiseThenBecomeByArgument07DF(uint8_t slot)
{
    uint8_t arg, y = 0;

    arg = RD8(OBJ->start_arg[slot]);
    if (rd8((uint16_t)(RiseThenBecomeByArgument07DFKinds + arg)) == 0x88) {
        (void)step_list_high_first(slot, RiseThenBecomeByArgument07DFList, &y, 0xD4BA);
    }
    DEC8(OBJ->y_lo[slot]);
    if (DEC8(OBJ->piece_place[slot]) != 0) {
        return;
    }
    record_event(slot, 0xD4C5);
    arg = RD8(OBJ->start_arg[slot]);
    WR8(OBJ->kind[slot], rd8((uint16_t)(RiseThenBecomeByArgument07DFKinds + arg)));
    WR8(OBJ->state[slot], 0);
    WR8(OBJ->substate[slot], 0);
    WR8(OBJ->hitbox_dx[slot], 0);
    WR8(OBJ->hitbox_dy[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
}

void abi_RiseThenBecomeByArgument07DF(void)
{
    RiseThenBecomeByArgument07DF(cpu.x);
}

/*
 * @routine 07DF:4E1 TakeHitByArgument07DF
 * @run 71:D4E1
 * WHAT IT DOES: Clears the invulnerability; a hit type of 1-4 goes to the handler for OBJ_START_ARG, else carry clear.
 * HOW: A table of handlers at $D3FE.
 * WAITS: no.
 * Entry: X the object. Exit: C clear when it took no hit of 1 to 4; else as the argument's handler leaves it (C its
 * answer), which CountWhileHit07DF tests.
 */
bool TakeHitByArgument07DF(uint8_t slot)
{
    uint8_t hit;

    WR8(OBJ->invuln_timer[slot], 0);
    hit = RD8(OBJ->hit_taken[slot]);
    if (hit == 0 || hit >= 0x05) {
        return false;
    }
    jump_by_table(TakeHitByArgument07DFHandlers, RD8(OBJ->start_arg[slot]), slot);
    return (cpu.p & P_C) != 0;                            /* the argument's handler answers in C */
}

void abi_TakeHitByArgument07DF(void)
{
    abi_flag(P_C, TakeHitByArgument07DF(cpu.x));
}

/*
 * @routine 07DF:501 PlayerInState2_07DF
 * @run 71:D501
 * WHAT IT DOES: Carry set when the player is in state 2.
 * HOW: A compare of slot 0's state.
 * WAITS: no.
 * Entry: X the object. Exit: true (C set) when the player is in state 2.
 */
bool PlayerInState2_07DF(uint8_t slot)
{
    (void)slot;
    return RD8(OBJ->state[0]) == 0x02;
}

void abi_PlayerInState2_07DF(void)
{
    abi_flag(P_C, PlayerInState2_07DF(cpu.x));
}

/*
 * @routine 07DF:52D ByState07DFD52D
 * @run 71:D52D
 * WHAT IT DOES: Goes to the state's handler.
 * HOW: A table of handlers at $D53F.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void ByState07DFD52D(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ByState07DFD52DStates);
}

void abi_ByState07DFD52D(void)
{
    ByState07DFD52D(cpu.x);
}

/*
 * @routine 07DF:549 LeaveWhenClearedAtEnd07DF
 * @run 71:D549
 * WHAT IT DOES: With the door ready, the camera past $06B0 and no object of kind $25 in slots $10-$57: sub-step 3, attack flags
 * 2, and on.
 * HOW: A walk of the kinds.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LeaveWhenClearedAtEnd07DF(uint8_t slot)
{
    uint8_t high, other;

    if (RD8(PVARS->door_ready) == 0) {
        return;
    }
    high = RD8(SCROLL->x_hi[0]);
    if (high < 0x06) {
        return;
    }
    if (high == 0x06 && RD8(SCROLL->x_lo[0]) < 0xB0) {
        return;
    }
    for (other = 0x10; other < 0x58; other++) {
        if (RD8(OBJ->kind[other]) == 0x25) {
            return;
        }
    }
    WR8(ZP->sub_step, 0x03);
    wr8(HitAttackFlags, 0x02);
    INC8(OBJ->state[slot]);
}

void abi_LeaveWhenClearedAtEnd07DF(void)
{
    LeaveWhenClearedAtEnd07DF(cpu.x);
}

/*
 * @routine 07E0:065 FallingSpikeTrap07E0
 * @run 71:D865
 * WHAT IT DOES: State 0 loads the record. State 1 waits for the camera, then counts $20-$3F; state 2 counts and starts script
 * $82 in the slot OBJ_START_ARG names with a count of $10; state 3 counts back to state 1 with sound $4F.
 * HOW: Branches by state.
 * WAITS: no.
 * Entry: X the object, Y as the dispatch left it (the last sound's Y). Exit: X kept; no caller reads more (it ends an
 * object's handler).
 */
void FallingSpikeTrap07E0(uint8_t slot, uint8_t y)
{
    uint8_t state, nz;
    bool carry;

    state = RD8(OBJ->state[slot]);
    if (state == 0) {
        (void)LoadObjectRecord(slot, &nz, &carry);
        return;
    }
    if (state == 1) {
        if (RD8(OBJ->x_lo[slot]) != 0) {
            return;
        }
        WR8(OBJ->piece_next[slot], (uint8_t)((RD8(ZP->wave_counter) & 0x1F) + 0x20));
        INC8(OBJ->state[slot]);
        return;
    }
    if (state == 2) {
        if (DEC8(OBJ->piece_next[slot]) != 0) {
            return;
        }
        push8(slot);
        state = RD8(OBJ->start_arg[slot]);                /* the script slot, into X before the JSR */
        CALL(0xD895, (void)StartScriptSlotKind1(0x82, state));
        slot = pull8();
        WR8(OBJ->piece_next[slot], 0x10);
        INC8(OBJ->state[slot]);
        return;
    }
    if (DEC8(OBJ->piece_next[slot]) != 0) {
        return;
    }
    WR8(OBJ->state[slot], 0x01);
    (void)SoundCommand(0x4F, slot, y);
}

void abi_FallingSpikeTrap07E0(void)
{
    FallingSpikeTrap07E0(cpu.x, cpu.y);
}

/*
 * @routine 07E0:0AE FlickeringTorch07E0
 * @run 71:D8AE
 * WHAT IT DOES: State 0 loads the record as sprite set 6. Then keeps the script of its slot running (one of two by the wave
 * counter) and steps the list at $D8DF.
 * HOW: StartScriptSlotKind1 when the slot is empty.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FlickeringTorch07E0(uint8_t slot)
{
    uint8_t script_slot, row, y = 0;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xD8B6);
        WR8(OBJ->sprite_set[slot], 0x06);
        return;
    }
    push8(slot);
    script_slot = RD8(OBJ->start_arg[slot]);
    if (RD8(SLOTS->kind[script_slot]) == 0) {
        row = (uint8_t)((RD8(ZP->wave_counter) >> 2) & 0x01);
        row = rd8((uint16_t)(FlickeringTorch07E0Scripts + row));
        CALL(0xD8D3, (void)StartScriptSlotKind1(row, script_slot));
    }
    slot = pull8();
    WR8(ZP->temp11, (uint8_t)(FlickeringTorch07E0List >> 8));
    WR8(ZP->temp10, (uint8_t)FlickeringTorch07E0List);
    (void)StepObjectFrames(slot, &y);
}

void abi_FlickeringTorch07E0(void)
{
    FlickeringTorch07E0(cpu.x);
}

/*
 * @routine 07E0:0EC RaisedWhenFlag07E0
 * @run 71:D8EC
 * WHAT IT DOES: State 0 loads the record as sprite set 6, frame $1D. Once zField8C is set, rises 2 a frame until off the top.
 * HOW: Branches by state.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void RaisedWhenFlag07E0(uint8_t slot)
{
    uint8_t state;

    state = RD8(OBJ->state[slot]);
    if (state == 0) {
        load_record(slot, 0xD8F4);
        WR8(OBJ->sprite_set[slot], 0x06);
        WR8(OBJ->frame[slot], 0x1D);
        return;
    }
    if (state == 1) {
        if (RD8(ZP->field8c) == 0) {
            return;
        }
        INC8(OBJ->state[slot]);
        return;
    }
    DEC8(OBJ->y_lo[slot]);
    if ((DEC8(OBJ->y_lo[slot]) & 0x80) == 0) {
        return;
    }
    ClearObject(slot);
}

void abi_RaisedWhenFlag07E0(void)
{
    RaisedWhenFlag07E0(cpu.x);
}

/*
 * @routine 07E0:115 PictureByArgument07E0
 * @run 71:D915
 * WHAT IT DOES: State 0 loads the record with the frame OBJ_START_ARG, sprite set 6.
 * HOW: Stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void PictureByArgument07E0(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) != 0) {
        return;
    }
    load_record(slot, 0xD91D);
    WR8(OBJ->frame[slot], RD8(OBJ->start_arg[slot]));
    WR8(OBJ->sprite_set[slot], 0x06);
}

void abi_PictureByArgument07E0(void)
{
    PictureByArgument07E0(cpu.x);
}

/*
 * @routine 07E0:129 ByState07E0D929
 * @run 71:D929
 * WHAT IT DOES: Goes to the state's handler.
 * HOW: A table of handlers at $D93B.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void ByState07E0D929(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ByState07E0D929States);
}

void abi_ByState07E0D929(void)
{
    ByState07E0D929(cpu.x);
}

/*
 * @routine 07E0:147 ExitDoorWhenHit07E0
 * @run 71:D947
 * WHAT IT DOES: A first hit with kind 7 in slot 5 marks it caught. With the door ready and not held, a hit of 1 or 2 takes the
 * exit OBJ_START_ARG's low digit plus one: sub-step 3, sound $90, a count of 4.
 * HOW: Tests of the door and hit.
 * WAITS: no.
 * Entry: X the object, Y as the dispatch left it (the sound's Y). Exit: X kept; no caller reads more (it ends an
 * object's handler).
 */
void ExitDoorWhenHit07E0(uint8_t slot, uint8_t y)
{
    uint8_t open, hit;

    if (RD8(OBJ->swoop_speed_lo[slot]) == 0) {
        if (RD8(OBJ->hit_taken[slot]) == 0 || RD8(OBJ->kind[DOOR_PLAYER]) != 0x07) {
            return;
        }
        WR8(PVARS2->kind7_caught, 0x01);
        INC8(OBJ->swoop_speed_lo[slot]);
    }
    open = (uint8_t)(rd8(StageDoorHeld) ^ 0x01);
    if ((open & RD8(PVARS->door_ready)) == 0) {
        return;
    }
    hit = RD8(OBJ->hit_taken[slot]);
    if (hit == 0 || hit >= 0x03) {
        return;
    }
    WR8(ZP->field8c, (uint8_t)((RD8(OBJ->start_arg[slot]) & 0x0F) + 1));
    WR8(ZP->sub_step, 0x03);
    sound(0x90, slot, y, 0xD984);
    INC8(OBJ->state[slot]);
    WR8(OBJ->piece_place[slot], 0);
    WR8(OBJ->piece_next[slot], 0x04);
}

void abi_ExitDoorWhenHit07E0(void)
{
    ExitDoorWhenHit07E0(cpu.x, cpu.y);
}

/*
 * @routine 07E0:190 NextWhenPart2_07E0
 * @run 71:D990
 * WHAT IT DOES: Goes on once zField85 is 2.
 * HOW: A compare.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void NextWhenPart2_07E0(uint8_t slot)
{
    if (RD8(ZP->field85) != 0x02) {
        return;
    }
    INC8(OBJ->state[slot]);
}

void abi_NextWhenPart2_07E0(void)
{
    NextWhenPart2_07E0(cpu.x);
}

/*
 * @routine 07E0:19A FlagAfterFourWaits07E0
 * @run 71:D99A
 * WHAT IT DOES: After four waits of OBJ_PIECE_NEXT, goes on and sets zField8C bit 7.
 * HOW: A count in OBJ_PIECE_PLACE.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FlagAfterFourWaits07E0(uint8_t slot)
{
    if (DEC8(OBJ->piece_next[slot]) != 0) {
        return;
    }
    INC8(OBJ->piece_place[slot]);
    if (RD8(OBJ->piece_place[slot]) != 0x04) {
        WR8(OBJ->piece_next[slot], 0x04);
        return;
    }
    INC8(OBJ->state[slot]);
    WR8(ZP->field8c, (uint8_t)(RD8(ZP->field8c) | 0x80));
}

void abi_FlagAfterFourWaits07E0(void)
{
    FlagAfterFourWaits07E0(cpu.x);
}

/*
 * @routine 07E0:1B9 SetExitWhenFlagCleared07E0
 * @run 71:D9B9
 * WHAT IT DOES: Once zField8C bit 7 is clear, goes on; Richter's progress bit 0 sets this argument's high digit to $A. zField8C
 * becomes the argument plus one.
 * HOW: Reads of ProgressCharacter.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SetExitWhenFlagCleared07E0(uint8_t slot)
{
    if (RD8(ZP->field8c) & 0x80) {
        return;
    }
    INC8(OBJ->state[slot]);
    WR8(OBJ->piece_next[slot], 0x04);
    if ((rd8(ProgressCharacter) & 0x01) != 0) {
        WR8(OBJ->start_arg[slot], (uint8_t)((RD8(OBJ->start_arg[slot]) & 0x0F) | 0xA0));
    }
    WR8(ZP->field8c, (uint8_t)(RD8(OBJ->start_arg[slot]) + 1));
}

void abi_SetExitWhenFlagCleared07E0(void)
{
    SetExitWhenFlagCleared07E0(cpu.x);
}
