/*
 * Stage 05's objects, runs D81C-DDE0.
 */
#include "stage_obj_ops.h"
#include "object_lift_c.h"
#include "stage05_objects_a.h"
#include "stage05_objects_e.h"
#include "calls_b.h"

enum {
    BySubstate0940D81CHandlers = 0xD82E,        /* a handler per substate */
    StartMinion0940Kinds = 0xD86D,              /* two kinds */
    WaitWhileMinionLives0940Kinds = 0xD86D,     /* two kinds */
    SplashOfDrop0940List = 0xD904,              /* a frame list */
    SplashOfDrop0940Dx = 0xD925,                /* X offset by frame */
    TrailOfDrop0940List = 0xD963,               /* a frame list */
    TrailOfDrop0940Offsets = 0xD98C,            /* X and Y offset by frame */
    ByState0940D9ACHandlers = 0xD9BE,           /* a handler per state */
    DriftWithTheCurrent0940List = 0xDB15,       /* a frame list */
    DriftWithTheCurrent0940Ends = 0xDB1E,       /* end frame by argument */
    FishLeapOut0940Ys = 0xDD3E,                 /* four Y */
    FishLeapOut0940Xs = 0xDD42,                 /* eight X */
    FishFlight0940List = 0xDDAD,                /* a frame list */
    FishSink0940List = 0xDDD9,                  /* a frame list */
    STAGE_TRIGGER_OBJECT_B = 0x8AFC,            /* StageTriggerObjectB in the stage overlay loaded at $8000 */
};

/* JSR to a routine of this file or a typed callee. */
#define CALL(ret, call) do { jsr_push(ret); call; jsr_pop(); } while (0)

/*
 * @routine 0940:01C BySubstate0940D81C
 * @run 71:D81C
 * WHAT IT DOES: Goes to the substate's handler.
 * HOW: A table of handlers at $D82E.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void BySubstate0940D81C(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, BySubstate0940D81CHandlers);
}

void abi_BySubstate0940D81C(void)
{
    BySubstate0940D81C(cpu.x);
}

/*
 * @routine 0940:034 PickMinionKind0940
 * @run 71:D834
 * WHAT IT DOES: Picks one of two kinds at random and goes to the next substate.
 * HOW: NextRandom.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void PickMinionKind0940(uint8_t slot)
{
    WR8(OBJ->piece_place[slot], (uint8_t)(random_byte(0xD837) & 0x01));
    INC8(OBJ->substate[slot]);
}

void abi_PickMinionKind0940(void)
{
    PickMinionKind0940(cpu.x);
}

/*
 * @routine 0940:040 StartMinion0940
 * @run 71:D840
 * @stop D86D
 * WHAT IT DOES: Starts the picked kind in an empty slot of $34-$37, facing this way, each keeping the other's slot; with none, state 2 ($D86F).
 * HOW: A walk of the kinds.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartMinion0940(uint8_t slot)
{
    uint8_t pick, to;

    pick = RD8(OBJ->piece_place[slot]);
    WR8(ZP->temp00, rd8((uint16_t)(StartMinion0940Kinds + pick)));
    for (to = 0x34; to < 0x38; to++) {
        if (RD8(OBJ->kind[to]) == 0) {
            break;
        }
    }
    if (to == 0x38) {
        EndSummon0940(slot);
        return;
    }
    start_at_place(RD8(ZP->temp00), slot, to, 0xD85B);
    WR8(OBJ->facing_left[to], RD8(OBJ->facing_left[slot]));
    WR8(OBJ->piece_next[to], slot);
    WR8(OBJ->swoop_speed_lo[slot], to);
    INC8(OBJ->substate[slot]);
}

void abi_StartMinion0940(void)
{
    StartMinion0940(cpu.x);
}

/*
 * @routine 0940:06F EndSummon0940
 * @run 71:D86F
 * WHAT IT DOES: State 2, substate 0.
 * HOW: Stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void EndSummon0940(uint8_t slot)
{
    WR8(OBJ->state[slot], 0x02);
    WR8(OBJ->substate[slot], 0);
}

void abi_EndSummon0940(void)
{
    EndSummon0940(cpu.x);
}

/*
 * @routine 0940:078 WaitWhileMinionLives0940
 * @run 71:D878
 * WHAT IT DOES: Once the minion's slot no longer holds its kind, state 2.
 * HOW: A compare of the kind.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void WaitWhileMinionLives0940(uint8_t slot)
{
    uint8_t pick, minion, kind;

    pick = RD8(OBJ->piece_place[slot]);
    WR8(ZP->temp00, rd8((uint16_t)(WaitWhileMinionLives0940Kinds + pick)));
    minion = RD8(OBJ->swoop_speed_lo[slot]);
    kind = RD8(OBJ->kind[minion]);
    if (kind != RD8(ZP->temp00)) {
        EndSummon0940(slot);
    }
}

void abi_WaitWhileMinionLives0940(void)
{
    WaitWhileMinionLives0940(cpu.x);
}

/*
 * @routine 0940:08B DripEmitter0940
 * @run 71:D88B
 * WHAT IT DOES: State 0 loads it off the right with a wait. Every wait starts a kind $3C drop with a random argument in an empty slot of $30-$33.
 * HOW: ClearObjectInY, StartObjectAtPlace, NextRandom.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void DripEmitter0940(uint8_t slot)
{
    uint8_t to;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xD893);
        WR8(OBJ->x_hi[slot], 0x01);
        WR8(OBJ->x_lo[slot], 0x20);
        WR8(OBJ->piece_next[slot], 0x20);
        return;
    }
    if (DEC8(OBJ->piece_next[slot]) != 0) {
        return;
    }
    WR8(OBJ->piece_next[slot], 0xE0);
    for (to = 0x30; to < 0x34; to++) {
        if (RD8(OBJ->kind[to]) == 0) {
            break;
        }
    }
    if (to == 0x34) {
        return;
    }
    clear_slot(to, 0xD8BD);
    start_at_place(0x3C, slot, to, 0xD8C2);
    WR8(OBJ->start_arg[to], (uint8_t)(random_byte(0xD8C5) & 0x07));
}

void abi_DripEmitter0940(void)
{
    DripEmitter0940(cpu.x);
}

/*
 * @routine 0940:0CB SplashOfDrop0940
 * @run 71:D8CB
 * WHAT IT DOES: State 0 loads it. While its drop (OBJ_WORK_D) is kind $3C, steps the list at $D904 with the frame's X offset; else cleared.
 * HOW: StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SplashOfDrop0940(uint8_t slot)
{
    uint8_t y = 0, drop, row;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xD8D3);
        WR8(OBJ->hitbox_dy[slot], 0x02);
        return;
    }
    drop = RD8(OBJ->piece_next[slot]);
    if (RD8(OBJ->kind[drop]) != 0x3C) {
        ClearObject(slot);
        return;
    }
    if (step_list(slot, SplashOfDrop0940List, &y, 0xD8F1) == FRAME_LIST_ENDED) {
        ClearObject(slot);
        return;
    }
    row = (uint8_t)(RD8(OBJ->frame[slot]) - 0x8A);
    WR8(OBJ->hitbox_dx[slot], rd8((uint16_t)(SplashOfDrop0940Dx + row)));
}

void abi_SplashOfDrop0940(void)
{
    SplashOfDrop0940(cpu.x);
}

/*
 * @routine 0940:129 TrailOfDrop0940
 * @run 71:D929
 * WHAT IT DOES: As SplashOfDrop0940 with the list at $D963 and both offsets.
 * HOW: StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void TrailOfDrop0940(uint8_t slot)
{
    uint8_t y = 0, drop, nz, row;
    bool carry;

    if (RD8(OBJ->state[slot]) == 0) {
        (void)LoadObjectRecord(slot, &nz, &carry);
        return;
    }
    drop = RD8(OBJ->piece_next[slot]);
    if (RD8(OBJ->kind[drop]) != 0x3C) {
        ClearObject(slot);
        return;
    }
    if (step_list(slot, TrailOfDrop0940List, &y, 0xD949) == FRAME_LIST_ENDED) {
        ClearObject(slot);
        return;
    }
    row = (uint8_t)((uint8_t)(RD8(OBJ->frame[slot]) - 0x8E) << 1);
    WR8(OBJ->hitbox_dx[slot], rd8((uint16_t)(TrailOfDrop0940Offsets + row)));
    WR8(OBJ->hitbox_dy[slot], rd8((uint16_t)(TrailOfDrop0940Offsets + 1 + row)));
}

void abi_TrailOfDrop0940(void)
{
    TrailOfDrop0940(cpu.x);
}

/*
 * @routine 0940:19C ReadyDoorThenExit0940
 * @run 71:D99C
 * WHAT IT DOES: Sets the door ready and runs ExitWhenDoorHit093A.
 * HOW: A store and a tail jump.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ReadyDoorThenExit0940(uint8_t slot)
{
    WR8(PVARS->door_ready, 0x01);
    ExitWhenDoorHit093A(slot);
}

void abi_ReadyDoorThenExit0940(void)
{
    ReadyDoorThenExit0940(cpu.x);
}

/*
 * @routine 0940:1A4 ReadyDoorThenTrigger0940
 * @run 71:D9A4
 * WHAT IT DOES: Sets the door ready and runs the stage trigger object ($8AFC).
 * HOW: A store and a tail jump.
 * WAITS: no.
 * Entry: X the object. Exit: as StageTriggerObjectB (a tail jump into the stage overlay at $8000, through
 * routine_at: two stage overlays hold that code, and its typed result is private to its file); no caller reads
 * more (it ends an object's handler).
 */
void ReadyDoorThenTrigger0940(uint8_t slot)
{
    WR8(PVARS->door_ready, 0x01);
    cpu.x = slot;                                         /* the trigger object takes the object in X */
    run_routine(STAGE_TRIGGER_OBJECT_B);
}

void abi_ReadyDoorThenTrigger0940(void)
{
    ReadyDoorThenTrigger0940(cpu.x);
}

/*
 * @routine 0940:1AC ByState0940D9AC
 * @run 71:D9AC
 * WHAT IT DOES: Goes to the state's handler.
 * HOW: A table of handlers at $D9BE.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void ByState0940D9AC(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ByState0940D9ACHandlers);
}

void abi_ByState0940D9AC(void)
{
    ByState0940D9AC(cpu.x);
}

/*
 * @routine 0940:1C6 ElevatorWaitForRider0940
 * @run 71:D9C6
 * WHAT IT DOES: A platform: frame 7 for odd numbers. Once the player stands on it ($30 by $16), starts a kind $33 below and: even numbers sink at $0140 with a wait; others at $DA19.
 * HOW: ContactWithPlayer.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). With a rider it runs on into
 * HoldPlayerForRide0940 with A $80, or goes to HoldPlayerForOtherRide0940 with the new object's slot.
 */
void ElevatorWaitForRider0940(uint8_t slot)
{
    bool touched;

    if ((RD8(OBJ->start_arg[slot]) & 0x01) != 0) {
        WR8(OBJ->frame[slot], 0x07);
    }
    WR8(ZP->temp08, 0x30);
    WR8(ZP->temp09, 0x16);
    CALL(0xD9DC, touched = ContactWithPlayer(slot).contact);
    if (!touched) {
        return;
    }
    clear_slot(0x10, 0xD9E3);
    start_at_place(0x33, slot, 0x10, 0xD9E8);
    if ((RD8(OBJ->start_arg[slot]) & 0x01) != 0) {
        HoldPlayerForOtherRide0940(slot, 0x10);
        return;
    }
    WR8(OBJ->vy_hi[slot], 0x01);
    WR8(OBJ->vy_lo[slot], 0x40);
    WR8(OBJ->piece_next[slot], 0x01);
    WR8(OBJ->piece_place[slot], 0x80);
    HoldPlayerForRide0940(slot, 0x80);
}

void abi_ElevatorWaitForRider0940(void)
{
    ElevatorWaitForRider0940(cpu.x);
}

/*
 * @routine 0940:202 HoldPlayerForRide0940
 * @run 71:DA02
 * WHAT IT DOES: The player's piece place A, start pose 2 and swoop count 0; loop flag bit 0, then on ($DA15).
 * HOW: Stores.
 * WAITS: no.
 * Entry: A the player's piece place, X the object. Exit: X and Y kept; HoldPlayerForOtherRide0940 reads Y after it
 * (it keeps the new object's slot). It runs on into NextStateOfPlatform0940.
 */
void HoldPlayerForRide0940(uint8_t slot, uint8_t place)
{
    WR8(OBJ->piece_place[0], place);
    WR8(PVARS2->start_pose, 0x02);
    WR8(OBJ->swoop_speed_lo[0], 0);
    WR8(OBJ->loop_flags[slot], (uint8_t)(RD8(OBJ->loop_flags[slot]) | 0x01));
    NextStateOfPlatform0940(slot);
}

void abi_HoldPlayerForRide0940(void)
{
    HoldPlayerForRide0940(cpu.x, cpu.a);
}

/*
 * @routine 0940:215 NextStateOfPlatform0940
 * @run 71:DA15
 * WHAT IT DOES: Goes on.
 * HOW: An increment.
 * WAITS: no.
 * Entry: X the object. Exit: X and Y kept; its callers read no other register after it.
 */
void NextStateOfPlatform0940(uint8_t slot)
{
    INC8(OBJ->state[slot]);
}

void abi_NextStateOfPlatform0940(void)
{
    NextStateOfPlatform0940(cpu.x);
}

/*
 * @routine 0940:219 HoldPlayerForOtherRide0940
 * @run 71:DA19
 * WHAT IT DOES: Holds the player with $40 ($DA02), marks the other object's argument and goes on.
 * HOW: HoldPlayerForRide0940.
 * WAITS: no.
 * Entry: X the object, Y the other object's slot. Exit: X kept; no caller reads more (it ends an object's handler).
 * The state goes on twice: once in HoldPlayerForRide0940, which runs on into NextStateOfPlatform0940 before it
 * returns, and once more after, as the bytes do.
 */
void HoldPlayerForOtherRide0940(uint8_t slot, uint8_t other)
{
    CALL(0xDA1D, HoldPlayerForRide0940(slot, 0x40));
    WR8(OBJ->start_arg[other], 0x01);
    NextStateOfPlatform0940(slot);
}

void abi_HoldPlayerForOtherRide0940(void)
{
    HoldPlayerForOtherRide0940(cpu.x, cpu.y);
}

/*
 * @routine 0940:224 FloatThenNext0940
 * @run 71:DA24
 * WHAT IT DOES: With the player's weight, floats to Y $9C; the wait over, on.
 * HOW: FloatToLine0940.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FloatThenNext0940(uint8_t slot)
{
    WR8(ZP->temp08, 0x30);
    WR8(ZP->temp09, 0x16);
    CALL(0xDA2F, (void)ContactWithPlayer(slot));
    CALL(0xDA34, FloatToLine0940(0x9C, slot));
    if (DEC8(OBJ->piece_place[slot]) == 0) {
        INC8(OBJ->state[slot]);
    }
}

void abi_FloatThenNext0940(void)
{
    FloatThenNext0940(cpu.x);
}

/*
 * @routine 0940:23D RideAndCarryPlayer0940
 * @run 71:DA3D
 * WHAT IT DOES: Follows the scroll bands ($DB20), floats to Y $9C and drifts ($DAC6). After its wait, a standing player is pushed along, with a dip as they step on.
 * HOW: ContactWithPlayer and zPlayerPush.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void RideAndCarryPlayer0940(uint8_t slot)
{
    bool touched;

    CALL(0xDA40, MoveAgainstScrollBand0940(slot));
    CALL(0xDA45, FloatToLine0940(0x9C, slot));
    CALL(0xDA48, DriftWithTheCurrent0940(slot));
    if (RD8(OBJ->piece_place[slot]) != 0) {
        DEC8(OBJ->piece_place[slot]);
        return;
    }
    WR8(ZP->temp08, 0x30);
    WR8(ZP->temp09, 0x16);
    CALL(0xDA5C, touched = ContactWithPlayer(slot).contact);
    if (!touched) {
        if (RD8(OBJ->piece_next[slot]) != 0) {
            WR8(OBJ->piece_place[slot], 0x08);
        }
        WR8(OBJ->piece_next[slot], 0);
        return;
    }
    WR8(ZP->player_push, (uint8_t)((RD8(ZP->player_push) | 0x10) & 0xF9));
    WR8(ZP->push_x.lo, RD8(OBJ->vx_lo[slot]));
    WR8(ZP->push_x.hi, RD8(OBJ->vx_hi[slot]));
    if (RD8(OBJ->piece_next[slot]) == 0 && RD8(OBJ->y_lo[slot]) == 0x9C) {
        WR8(OBJ->vy_hi[slot], 0x01);
        WR8(OBJ->vy_lo[slot], 0x40);
    }
    WR8(OBJ->piece_next[slot], 0x01);
}

void abi_RideAndCarryPlayer0940(void)
{
    RideAndCarryPlayer0940(cpu.x);
}

/*
 * @routine 0940:2C6 DriftWithTheCurrent0940
 * @run 71:DAC6
 * WHAT IT DOES: Steps the list at $DB15 (odd numbers' frames 6 on). At the argument's end frame turns back at -$0190; else eases toward rest from the left, and moves sideways.
 * HOW: ApplyVelocityX.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; RideAndCarryPlayer0940 reads no register after it.
 */
void DriftWithTheCurrent0940(uint8_t slot)
{
    uint8_t y = 0, arg, frame, speed;
    bool turned = false;

    if (step_list_high_first(slot, DriftWithTheCurrent0940List, &y, 0xDAD1) == FRAME_CHANGED) {
        arg = RD8(OBJ->start_arg[slot]);
        if (arg != 0) {
            WR8(OBJ->frame[slot], (uint8_t)(RD8(OBJ->frame[slot]) + 0x06));
        }
        frame = RD8(OBJ->frame[slot]);
        if (frame == rd8((uint16_t)(DriftWithTheCurrent0940Ends + arg))) {
            INC8(OBJ->swoop_speed_lo[slot]);
            WR8(OBJ->vx_hi[slot], 0xFE);
            WR8(OBJ->vx_lo[slot], 0x70);
            turned = true;
        }
    }
    if (!turned) {
        speed = RD8(OBJ->vx_lo[slot]);
        WR8(OBJ->vx_lo[slot], (uint8_t)(speed + 0x04));
        speed = (uint8_t)(RD8(OBJ->vx_hi[slot]) + (speed >= 0xFC));
        WR8(OBJ->vx_hi[slot], speed);
        if ((speed & 0x80) == 0) {
            WR8(OBJ->vx_hi[slot], 0);
            WR8(OBJ->vx_lo[slot], 0);
        }
    }
    move_x(slot, 0xDB14);
}

void abi_DriftWithTheCurrent0940(void)
{
    DriftWithTheCurrent0940(cpu.x);
}

/*
 * @routine 0940:320 MoveAgainstScrollBand0940
 * @run 71:DB20
 * WHAT IT DOES: Moves the object against its scroll band's movement this frame, in X and Y.
 * HOW: The band's scroll less the main one, subtracted from the position.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; RideAndCarryPlayer0940 reads no register after it.
 */
void MoveAgainstScrollBand0940(uint8_t slot)
{
    uint8_t band, value, step, place;
    bool borrow;

    band = (uint8_t)(RD8(OBJ->scroll_band[slot]) & 0x7F);
    value = RD8(SCROLL->x_frac[band]);
    step = RD8(BANDS->band_first[band]);
    WR8(ZP->temp00, (uint8_t)(value - step));
    borrow = value < step;
    value = RD8(SCROLL->x_lo[band]);
    step = RD8(BANDS->bgx_lo[band]);
    WR8(ZP->temp01, (uint8_t)(value - step - borrow));
    value = RD8(SCROLL->y_frac[band]);
    step = RD8(BANDS->band_fourth[band]);
    borrow = value < step;
    value = (uint8_t)(value - step);
    WR8(ZP->temp02, value);
    wr8((uint16_t)(ScrollBandYFracStep + band), value);
    value = RD8(SCROLL->y_lo[band]);
    step = RD8(BANDS->bgy_lo[band]);
    WR8(ZP->temp03, (uint8_t)(value - step - borrow));
    WR8(ZP->temp10, 0);
    if ((RD8(ZP->temp01) & 0x80) != 0) {
        DEC8(ZP->temp10);
    }
    place = RD8(OBJ->x_frac[slot]);
    step = RD8(ZP->temp00);
    WR8(OBJ->x_frac[slot], (uint8_t)(place - step));
    borrow = place < step;
    place = RD8(OBJ->x_lo[slot]);
    step = RD8(ZP->temp01);
    WR8(OBJ->x_lo[slot], (uint8_t)(place - step - borrow));
    borrow = place < step + borrow;
    place = RD8(OBJ->x_hi[slot]);
    step = RD8(ZP->temp10);
    WR8(OBJ->x_hi[slot], (uint8_t)(place - step - borrow));
    WR8(ZP->temp10, 0);
    if ((RD8(ZP->temp03) & 0x80) != 0) {
        DEC8(ZP->temp10);
    }
    place = RD8(OBJ->y_frac[slot]);
    step = RD8(ZP->temp02);
    WR8(OBJ->y_frac[slot], (uint8_t)(place - step));
    place = RD8(OBJ->y_lo[slot]);
    step = RD8(ZP->temp03);
    WR8(OBJ->y_lo[slot], (uint8_t)(place - step));
    borrow = place < step;
    place = RD8(OBJ->y_hi[slot]);
    step = RD8(ZP->temp10);
    WR8(OBJ->y_hi[slot], (uint8_t)(place - step - borrow));
}

void abi_MoveAgainstScrollBand0940(void)
{
    MoveAgainstScrollBand0940(cpu.x);
}

/*
 * @routine 0940:4C6 SpawnAtScreensEnds0940
 * @run 71:DCC6
 * WHAT IT DOES: On map screens other than 0 and 3, every wait starts a kind $46 object in a free slot from $20; the next wait is this one's argument, or $20 before screen 3.
 * HOW: FindFreeSlotFrom20.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SpawnAtScreensEnds0940(uint8_t slot)
{
    uint8_t screen, to, nz;
    bool carry;

    if (RD8(OBJ->state[slot]) == 0) {
        (void)LoadObjectRecord(slot, &nz, &carry);
        return;
    }
    screen = RD8(SCROLLE->x_hi_screen[0]);
    if (screen == 0 || screen == 0x03) {
        return;
    }
    if (RD8(OBJ->piece_next[slot]) != 0) {
        DEC8(OBJ->piece_next[slot]);
        return;
    }
    if (!find_slot(FindFreeSlotFrom20, &to, 0xDCE3)) {
        return;
    }
    WR8(OBJ->kind[to], 0x46);
    WR8(OBJ->piece_next[slot], RD8(OBJ->start_arg[slot]));
    if (RD8(SCROLLE->x_hi_screen[0]) >= 0x03) {
        return;
    }
    WR8(OBJ->piece_next[slot], 0x20);
}

void abi_SpawnAtScreensEnds0940(void)
{
    SpawnAtScreensEnds0940(cpu.x);
}

/*
 * @routine 0940:4FD FishLeapOut0940
 * @run 71:DCFD
 * @stop DD3E
 * WHAT IT DOES: State 0: loads it with attribute $8F at a random place, facing the player, leaping at -$0A with sound $98. Later at $DD4A.
 * HOW: Position tables.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Later states go to
 * FishFlight0940 with the state. Y at SoundCommand (a tail jump) is passed as 0: it only pushes and pulls it back
 * (Jeff, 2026-11-28).
 */
void FishLeapOut0940(uint8_t slot)
{
    uint8_t state, pick;

    state = RD8(OBJ->state[slot]);
    if (state != 0) {
        FishFlight0940(slot, state);
        return;
    }
    load_record(slot, 0xDD05);
    WR8(OBJ->sprite_attr[slot], 0x8F);
    pick = (uint8_t)(random_byte(0xDD0D) & 0x03);
    WR8(OBJ->y_lo[slot], rd8((uint16_t)(FishLeapOut0940Ys + pick)));
    pick = (uint8_t)(random_byte(0xDD19) & 0x07);
    WR8(OBJ->x_lo[slot], rd8((uint16_t)(FishLeapOut0940Xs + pick)));
    WR8(OBJ->facing_left[slot], (uint8_t)(side_of_player(slot, 0xDD25) & 0x01));
    WR8(OBJ->vy_hi[slot], 0xF6);
    WR8(OBJ->vy_lo[slot], 0x80);
    WR8(OBJ->fall_lo[slot], 0x40);
    (void)SoundCommand(0x98, slot, 0);
}

void abi_FishLeapOut0940(void)
{
    FishLeapOut0940(cpu.x);
}

/*
 * @routine 0940:54A FishFlight0940
 * @run 71:DD4A
 * @stop DDAD
 * WHAT IT DOES: State 1: a hit turns it into sprite set 3 rising slowly; else its paling counts out, at Y $A0-$AF bursting debris, moving and falling while the list at $DDAD steps. Later at $DDC0.
 * HOW: StartDebrisBurst.
 * WAITS: no.
 * Entry: A the state (not 0), X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at
 * SoundCommand and StartDebrisBurst is passed as 0: each only pushes and pulls it back, and nothing reads it after
 * (Jeff, 2026-11-28).
 */
void FishFlight0940(uint8_t slot, uint8_t state)
{
    uint8_t y = 0, pale;

    if (state != 1) {
        FishSink0940(slot);
        return;
    }
    if ((RD8(OBJ->hit_status[slot]) & 0x80) != 0) {
        restart_animation(slot);
        WR8(OBJ->hitbox_on[slot], 0);
        WR8(OBJ->sprite_set[slot], 0x03);
        WR8(OBJ->frame[slot], 0);
        WR8(OBJ->vy_hi[slot], 0xFE);
        WR8(OBJ->vy_lo[slot], 0x80);
        INC8(OBJ->state[slot]);
        return;
    }
    pale = RD8(OBJ->fall_lo[slot]);
    if (pale != 0) {
        WR8(OBJ->sprite_attr[slot], (uint8_t)((pale >> 4) + 0x8C));
        DEC8(OBJ->fall_lo[slot]);
    }
    if ((RD8(OBJ->y_lo[slot]) & 0xF0) == 0xA0) {
        sound(0x23, slot, 0, 0xDD93);
        CALL(0xDD97, (void)StartDebrisBurst(slot, 0x00, 0));
        WR8(OBJ->sprite_attr[slot], 0x8F);
    }
    move(slot, 0xDD9F);
    gravity(slot, 0xDDA2);
    WR8(ZP->temp10, (uint8_t)FishFlight0940List);
    WR8(ZP->temp11, (uint8_t)(FishFlight0940List >> 8));
    (void)StepObjectFrames(slot, &y);
}

void abi_FishFlight0940(void)
{
    FishFlight0940(cpu.x, cpu.a);
}

/*
 * @routine 0940:5C0 FishSink0940
 * @run 71:DDC0
 * WHAT IT DOES: Palette $8B, moves down and is cleared when the list at $DDD9 ends.
 * HOW: ApplyVelocityY.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FishSink0940(uint8_t slot)
{
    uint8_t y = 0;

    WR8(OBJ->sprite_attr[slot], 0x8B);
    move_y(slot, 0xDDC8);
    if (step_list(slot, FishSink0940List, &y, 0xDDD3) == FRAME_LIST_ENDED) {
        ClearObject(slot);
    }
}

void abi_FishSink0940(void)
{
    FishSink0940(cpu.x);
}
