/*
 * Stage 02's objects, runs BA29-BDE4.
 */
#include "stage_obj_ops.h"
#include "object_lift_c.h"
#include "stage02_objects_b.h"
#include "calls_b.h"

enum {
    SoundAtStepNine051BList = 0xBA59,
    BySubstate051BBA7ASubstates = 0xBA8C,
    DripByWaveCounter051BTimes = 0xBB11,     /* eight values of the wave counter */
    DripByWaveCounter051BSpeeds = 0xBB19,    /* X high and Y high by row */
    ByState051BBB29States = 0xBB3B,
    FollowTwoBelowAndStep051BList = 0xBB67,
    WaterLevelByDistance051BLevels = 0xBBB1, /* water level words */
    ByState051BBBF1States = 0xBC03,
    LaunchByStartArgAngle051BAngles = 0xBC2B,
    FlyUntilTerrain051BList = 0xBC6C,
    StepThenClear051BBC75List = 0xBC86,
    StepThenByState051BBCD9States = 0xBCEE,
    StepListBCFE051BList = 0xBCFE,
    CountHitThenByState051BBD9EStates = 0xBDB6,
};

/*
 * @routine 051C:229 SoundThenNextSubstate051B
 * @run 70:BA29
 * WHAT IT DOES: Sound $1F when on the first screen, then the next substate.
 * HOW: SoundIfOnFirstScreen.
 * WAITS: no.
 * Entry: X the object, Y as the dispatch left it (it reaches the calls below). Exit: X kept; no caller reads more (it
 * ends an object's handler).
 */
void SoundThenNextSubstate051B(uint8_t slot, uint8_t y)
{
    sound_on_screen(0x1F, slot, y, 0xBA2E);
    INC8(OBJ->substate[slot]);
}

void abi_SoundThenNextSubstate051B(void)
{
    SoundThenNextSubstate051B(cpu.x, cpu.y);
}

/*
 * @routine 051C:232 SoundAtStepNine051B
 * @run 70:BA32
 * WHAT IT DOES: Steps the list at $BA59; at its end goes to state 1; at step 9 sounds $1A.
 * HOW: StepObjectFrames and a test of OBJ_ANIM_STEP.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SoundAtStepNine051B(uint8_t slot)
{
    FrameStep step;
    uint8_t y = 0;

    step = step_list(slot, SoundAtStepNine051BList, &y, 0xBA3D);
    if (step == FRAME_LIST_ENDED) {
        WR8(OBJ->work_e[slot], 0);
        WR8(OBJ->state[slot], 0x01);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    if (step == FRAME_HELD) {
        return;
    }
    if (RD8(OBJ->anim_step[slot]) != 0x09) {
        return;
    }
    (void)SoundCommand(0x1A, slot, y);
}

void abi_SoundAtStepNine051B(void)
{
    SoundAtStepNine051B(cpu.x);
}

/*
 * @routine 051C:27A BySubstate051BBA7A
 * @run 70:BA7A
 * WHAT IT DOES: Goes to the substate's handler.
 * HOW: A table of handlers at $BA8C.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void BySubstate051BBA7A(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, BySubstate051BBA7ASubstates);
}

void abi_BySubstate051BBA7A(void)
{
    BySubstate051BBA7A(cpu.x);
}

/*
 * @routine 051C:290 StartFortyCountAndCountNext051B
 * @run 70:BA90
 * WHAT IT DOES: No hit box, the animation from its start, a count of $40, the state of the slot two on counted up, next substate.
 * HOW: Stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartFortyCountAndCountNext051B(uint8_t slot)
{
    unsigned two = slot + 2u;                             /* OBJ_STATE+2,X: the object two slots on */

    WR8(OBJ->hitbox_on[slot], 0);
    restart_animation(slot);
    WR8(OBJ->work_d[slot], 0x40);
    INC8(OBJ->state[two]);
    INC8(OBJ->substate[slot]);
}

void abi_StartFortyCountAndCountNext051B(void)
{
    StartFortyCountAndCountNext051B(cpu.x);
}

/*
 * @routine 051C:2A5 SinkWhileCounting051B
 * @run 70:BAA5
 * WHAT IT DOES: Counts OBJ_WORK_D out and clears the object at zero. Until then draws it with attribute bit 4, moves it down, adds
 * 2 to its Y speed, moves it again and drops water drops ($BAD1).
 * HOW: ApplyVelocityY twice around the speed's increase.
 * WAITS: no.
 * Entry: X the object. Exit: X as DripByWaveCounter051B leaves it (the object, read back from zClimbStepBefore when a
 * drop started); no caller reads more (it ends an object's handler).
 */
uint8_t SinkWhileCounting051B(uint8_t slot)
{
    uint8_t lo, hi;
    bool carry;

    if (DEC8(OBJ->work_d[slot]) == 0) {
        clear_object(slot, 0xBAAD);
        return slot;
    }
    WR8(OBJ->sprite_attr[slot], (uint8_t)(RD8(OBJ->sprite_attr[slot]) | 0x10));
    move_y(slot, 0xBAB9);
    lo = RD8(OBJ->vy_lo[slot]);
    carry = lo + 2u > 0xFF;
    WR8(OBJ->vy_lo[slot], (uint8_t)(lo + 2));
    hi = RD8(OBJ->vy_hi[slot]);
    WR8(OBJ->vy_hi[slot], (uint8_t)(hi + carry));
    move_y(slot, 0xBACD);
    jsr_push(0xBAD0);
    slot = DripByWaveCounter051B(slot);
    jsr_pop();
    return slot;
}

void abi_SinkWhileCounting051B(void)
{
    cpu.x = SinkWhileCounting051B(cpu.x);
}

/*
 * @routine 051C:2D1 DripByWaveCounter051B
 * @run 70:BAD1
 * WHAT IT DOES: When the wave counter's low six bits match one of the eight values at $BB11, starts a kind $9E object in a free slot
 * from $30 with the speeds of that value's row, sound $15 on the first screen, and moves it one step.
 * HOW: A search of the table; X kept in zClimbStepBefore and the row in zBurstCount.
 * WAITS: no.
 * Entry: X the object. Exit: X the object, or, when a drop started, the byte read back from zClimbStepBefore (where it
 * was kept); SinkWhileCounting051B reads it as the object loop's X.
 */
uint8_t DripByWaveCounter051B(uint8_t slot)
{
    uint8_t row, drop, wave;

    for (row = 0; row < 8; row++) {
        wave = (uint8_t)(RD8(ZP->wave_counter) & 0x3F);
        if (wave == rd8((uint16_t)(DripByWaveCounter051BTimes + row))) {
            break;
        }
    }
    if (row == 8) {
        return slot;
    }
    WR8(ZP->climb_step_before, slot);
    WR8(ZP->burst_count, row);
    if (!find_slot(FindFreeSlotFrom30, &drop, 0xBAE8)) {
        return slot;
    }
    if (RD8(OBJ->x_hi[slot]) == 0) {
        sound_on_screen(0x15, slot, drop, 0xBAF4);
    }
    start_at_place(0x9E, slot, drop, 0xBAF9);
    row = (uint8_t)(RD8(ZP->burst_count) << 1);
    WR8(OBJ->vx_hi[drop], rd8((uint16_t)(DripByWaveCounter051BSpeeds + row)));
    WR8(OBJ->vy_hi[drop], rd8((uint16_t)(DripByWaveCounter051BSpeeds + 1 + row)));
    move(drop, 0xBB0D);
    return RD8(ZP->climb_step_before);
}

void abi_DripByWaveCounter051B(void)
{
    cpu.x = DripByWaveCounter051B(cpu.x);
}

/*
 * @routine 051C:329 ByState051BBB29
 * @run 70:BB29
 * WHAT IT DOES: Goes to the state's handler.
 * HOW: A table of handlers at $BB3B.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void ByState051BBB29(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ByState051BBB29States);
}

void abi_ByState051BBB29(void)
{
    ByState051BBB29(cpu.x);
}

/*
 * @routine 051C:341 LoadWithBoxAndCount051BBB41
 * @run 70:BB41
 * WHAT IT DOES: Loads the record; a count of $40 and the hit box offset -4, $20.
 * HOW: LoadObjectRecord and stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LoadWithBoxAndCount051BBB41(uint8_t slot)
{
    load_record(slot, 0xBB44);
    WR8(OBJ->work_d[slot], 0x40);
    WR8(OBJ->hitbox_dx[slot], 0xFC);
    WR8(OBJ->hitbox_dy[slot], 0x20);
}

void abi_LoadWithBoxAndCount051BBB41(void)
{
    LoadWithBoxAndCount051BBB41(cpu.x);
}

/*
 * @routine 051C:354 FollowTwoBelowAndStep051B
 * @run 70:BB54
 * WHAT IT DOES: Takes the place of the object two slots down and steps the list at $BB67.
 * HOW: CopyObjectPlaceBack and StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FollowTwoBelowAndStep051B(uint8_t slot)
{
    uint8_t y;

    copy_place_back((uint8_t)(slot - 2), slot, 0xBB5B);
    y = (uint8_t)(slot - 2);
    (void)step_list(slot, FollowTwoBelowAndStep051BList, &y, 0xBB66);
}

void abi_FollowTwoBelowAndStep051B(void)
{
    FollowTwoBelowAndStep051B(cpu.x);
}

/*
 * @routine 051C:378 RiseAndExpire051B
 * @run 70:BB78
 * WHAT IT DOES: No hit box; moves by $BB91, draws with attribute bit 4 and clears the object when its count runs out.
 * HOW: A call and a countdown of OBJ_WORK_D.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void RiseAndExpire051B(uint8_t slot)
{
    WR8(OBJ->hitbox_on[slot], 0);
    jsr_push(0xBB7E);
    WaterLevelByDistance051B(slot);
    jsr_pop();
    WR8(OBJ->sprite_attr[slot], (uint8_t)(RD8(OBJ->sprite_attr[slot]) | 0x10));
    if (DEC8(OBJ->work_d[slot]) == 0) {
        ClearObject(slot);
    }
}

void abi_RiseAndExpire051B(void)
{
    RiseAndExpire051B(cpu.x);
}

/*
 * @routine 051C:391 WaterLevelByDistance051B
 * @run 70:BB91
 * WHAT IT DOES: Sets the water level from the table at $BBB1, by the player's distance and the count in OBJ_WORK_J.
 * HOW: A word table indexed by distance / 4 in steps of 16, plus the count's low bits doubled.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; RiseAndExpire051B reads no register after it.
 */
void WaterLevelByDistance051B(uint8_t slot)
{
    uint8_t row;

    WR8(ZP->temp00, (uint8_t)((RD8(OBJ->work_j[slot]) & 0x07) << 1));
    row = (uint8_t)((distance_x(slot, 0xBB9C).distance >> 2) & 0xF0);
    row = (uint8_t)(row + RD8(ZP->temp00));
    WR8(LEVELW->y.lo, rd8((uint16_t)(WaterLevelByDistance051BLevels + row)));
    WR8(LEVELW->y.hi, rd8((uint16_t)(WaterLevelByDistance051BLevels + 1 + row)));
}

void abi_WaterLevelByDistance051B(void)
{
    WaterLevelByDistance051B(cpu.x);
}

/*
 * @routine 051C:3F1 ByState051BBBF1
 * @run 70:BBF1
 * WHAT IT DOES: Goes to the state's handler.
 * HOW: A table of handlers at $BC03.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void ByState051BBBF1(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ByState051BBBF1States);
}

void abi_ByState051BBBF1(void)
{
    ByState051BBBF1(cpu.x);
}

/*
 * @routine 051C:409 LaunchByStartArgAngle051B
 * @run 70:BC09
 * WHAT IT DOES: Loads the record, moves one step by speed high bytes $F4, $DA, then sets the velocity from the angle the table at
 * $BC2B holds for OBJ_START_ARG, magnitude $0200.
 * HOW: ApplyVelocity and SetVelocityFromAngle.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LaunchByStartArgAngle051B(uint8_t slot)
{
    uint8_t arg;

    load_record(slot, 0xBC0C);
    WR8(OBJ->vx_hi[slot], 0xF4);
    WR8(OBJ->vy_hi[slot], 0xDA);
    move(slot, 0xBC19);
    WR8(ZP->temp00, 0x00);
    WR8(ZP->temp01, 0x02);
    arg = RD8(OBJ->start_arg[slot]);
    velocity_from_angle(rd8((uint16_t)(LaunchByStartArgAngle051BAngles + arg)), slot, 0xBC2A);
}

void abi_LaunchByStartArgAngle051B(void)
{
    LaunchByStartArgAngle051B(cpu.x);
}

/*
 * @routine 051C:42E FlyUntilTerrain051B
 * @run 70:BC2E
 * WHAT IT DOES: Steps the list at $BC6C and moves; on terrain stops the sideways move, rises at -1 and goes to the next state as
 * sprite set 3.
 * HOW: ProbeTerrain request $2B with SpriteFlipMask 8.
 * WAITS: no.
 * Entry: X the object, Y as the dispatch left it (the probe's column when the frame list does not step). Exit: X kept;
 * no caller reads more (it ends an object's handler).
 */
void FlyUntilTerrain051B(uint8_t slot, uint8_t y)
{
    AxisMove moved;
    Probe probe;

    (void)step_list(slot, FlyUntilTerrain051BList, &y, 0xBC39);
    moved = move_both(slot, 0xBC3C);
    WR8(ZP->sprite_flip_mask, 0x08);
    probe = probe_terrain(0x2B, slot, y, move_carry(moved), 0xBC45);
    if ((probe.answer & 0x03) == 0) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0xFF);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->sprite_set[slot], 0x03);
    WR8(OBJ->frame[slot], 0);
    restart_animation(slot);
    INC8(OBJ->state[slot]);
}

void abi_FlyUntilTerrain051B(void)
{
    FlyUntilTerrain051B(cpu.x, cpu.y);
}

/*
 * @routine 051C:475 StepThenClear051BBC75
 * @run 70:BC75
 * WHAT IT DOES: Steps the list at $BC86 and clears the object when it ends.
 * HOW: StepObjectFrames, ClearObject.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StepThenClear051BBC75(uint8_t slot)
{
    uint8_t y = 0;

    if (step_list(slot, StepThenClear051BBC75List, &y, 0xBC80) == FRAME_LIST_ENDED) {
        ClearObject(slot);
    }
}

void abi_StepThenClear051BBC75(void)
{
    StepThenClear051BBC75(cpu.x);
}

/*
 * @routine 051C:495 SpawnWhileSlot16Absent051B
 * @run 70:BC95
 * WHAT IT DOES: State 0 loads the record. Then, unless the object in slot $10 is kind $24, counts the 16-bit wait in
 * OBJ_PIECE_NEXT:PIECE_PLACE down and at zero starts a kind $46 object in a free slot from $30, waiting $C0 again.
 * HOW: A 16-bit decrement and FindFreeSlotFrom30.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SpawnWhileSlot16Absent051B(uint8_t slot)
{
    uint8_t lo, hi, spawned, nz;
    bool carry;

    if (RD8(OBJ->state[slot]) == 0) {
        (void)LoadObjectRecord(slot, &nz, &carry);
        return;
    }
    if (RD8(OBJ->kind[0x10]) == 0x24) {
        return;
    }
    lo = RD8(OBJ->work_e[slot]);
    if ((lo | RD8(OBJ->work_d[slot])) != 0) {
        lo = RD8(OBJ->work_e[slot]);
        WR8(OBJ->work_e[slot], (uint8_t)(lo - 1));
        hi = RD8(OBJ->work_d[slot]);
        WR8(OBJ->work_d[slot], (uint8_t)(hi - (lo == 0)));
        return;
    }
    if (!find_slot(FindFreeSlotFrom30, &spawned, 0xBCC1)) {
        return;
    }
    start_at_place(0x46, slot, spawned, 0xBCC8);
    WR8(OBJ->work_d[slot], 0);
    WR8(OBJ->work_e[slot], 0xC0);
}

void abi_SpawnWhileSlot16Absent051B(void)
{
    SpawnWhileSlot16Absent051B(cpu.x);
}

/*
 * @routine 051C:4D9 StepThenByState051BBCD9
 * @run 70:BCD9
 * WHAT IT DOES: Steps the list at $BCFE ($BCF2) and goes to the state's handler.
 * HOW: A table of handlers at $BCEE.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void StepThenByState051BBCD9(uint8_t slot)
{
    jsr_push(0xBCDC);
    StepListBCFE051B(slot);
    jsr_pop();
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, StepThenByState051BBCD9States);
}

void abi_StepThenByState051BBCD9(void)
{
    StepThenByState051BBCD9(cpu.x);
}

/*
 * @routine 051C:4F2 StepListBCFE051B
 * @run 70:BCF2
 * WHAT IT DOES: Steps the list at $BCFE.
 * HOW: StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; StepThenByState051BBCD9 reads no register after it.
 */
void StepListBCFE051B(uint8_t slot)
{
    uint8_t y = 0;

    (void)step_list(slot, StepListBCFE051BList, &y, 0xBCFD);
}

void abi_StepListBCFE051B(void)
{
    StepListBCFE051B(cpu.x);
}

/*
 * @routine 051C:507 ScrollShortOfRightEnd051B
 * @run 70:BD07
 * WHAT IT DOES: Carry set when the camera is two screens or more short of the right end, or one short with its low byte under ;
 * clear otherwise.
 * HOW: ScrollXMaxHi less ScrollXHiScreen, and ScrollXLo.
 * WAITS: no.
 * Entry: nothing. Exit: true (C set) when the camera is two screens or more short of the right end, or one short with
 * its low byte under $E0; *last the A it leaves (the difference or ScrollXLo), N and Z from its compare with
 * *compared.
 */
bool ScrollShortOfRightEnd051B(uint8_t *last, uint8_t *compared)
{
    uint8_t diff, lo;

    diff = (uint8_t)(RD8(SCROLLLIM->x_max.hi) - RD8(SCROLLE->x_hi_screen[0]));
    if (diff >= 0x02) {
        *last = diff;
        *compared = 0x02;
        return true;
    }
    if (diff == 0) {
        *last = diff;
        *compared = 0x00;
        return false;
    }
    lo = RD8(SCROLL->x_lo[0]);
    *last = lo;
    *compared = 0xE0;
    return lo < 0xE0;
}

void abi_ScrollShortOfRightEnd051B(void)
{
    uint8_t last, compared;
    bool c = ScrollShortOfRightEnd051B(&last, &compared);

    cpu.a = last;
    abi_nz((uint8_t)(last - compared));
    abi_flag(P_C, c);
}

/*
 * @routine 051C:521 EnterFromEdgeBySide051B
 * @run 70:BD21
 * WHAT IT DOES: Loads the record and places the object at X $FFE0 with X speed $0140 and OBJ_FACING_LEFT 1, or at X $0120 with
 * speed $FEC0: the former when the player's X low is $C0 or more, or between $40 and $C0 with the camera near its
 * right end or the player facing left. Y is the player's less $10.
 * HOW: The player's X low and facing; ScrollShortOfRightEnd051B.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void EnterFromEdgeBySide051B(uint8_t slot)
{
    bool from_left;
    uint8_t player_x, last, compared, lo, hi;

    load_record(slot, 0xBD24);
    player_x = RD8(OBJ->x_lo[0]);
    if (player_x < 0x40) {
        from_left = false;
    } else if (player_x >= 0xC0) {
        from_left = true;
    } else {
        bool short_of_end;

        jsr_push(0xBD31);
        short_of_end = ScrollShortOfRightEnd051B(&last, &compared);
        jsr_pop();
        from_left = !short_of_end || RD8(OBJ->facing_left[0]) != 0;
    }
    if (from_left) {
        WR8(OBJ->facing_left[slot], 0x01);
        WR8(OBJ->x_hi[slot], 0xFF);
        WR8(OBJ->x_lo[slot], 0xE0);
        WR8(OBJ->vx_hi[slot], 0x01);
        WR8(OBJ->vx_lo[slot], 0x40);
    } else {
        WR8(OBJ->x_hi[slot], 0x01);
        WR8(OBJ->x_lo[slot], 0x20);
        WR8(OBJ->vx_hi[slot], 0xFE);
        WR8(OBJ->vx_lo[slot], 0xC0);
    }
    lo = RD8(OBJ->y_lo[0]);
    WR8(OBJ->y_lo[slot], (uint8_t)(lo - 0x10));
    hi = RD8(OBJ->y_hi[0]);
    WR8(OBJ->y_hi[slot], (uint8_t)(hi - (lo < 0x10)));
}

void abi_EnterFromEdgeBySide051B(void)
{
    EnterFromEdgeBySide051B(cpu.x);
}

/*
 * @routine 051C:579 BobOnCosine051B
 * @run 70:BD79
 * WHAT IT DOES: Y speed from the cosine of OBJ_WORK_D, magnitude 1.0; moves, and advances the angle by 2.
 * HOW: ScaleByCosine and ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void BobOnCosine051B(uint8_t slot)
{
    WR8(ZP->temp00, 0x00);
    WR8(ZP->temp01, 0x01);
    scale_by(ScaleByCosine, RD8(OBJ->work_d[slot]), 0xBD86);
    WR8(OBJ->vy_hi[slot], RD8(ZP->plane_rows_left));
    WR8(OBJ->vy_lo[slot], RD8(ZP->sprite_flip_mask));
    move(slot, 0xBD94);
    WR8(OBJ->work_d[slot], (uint8_t)(RD8(OBJ->work_d[slot]) + 2));
}

void abi_BobOnCosine051B(void)
{
    BobOnCosine051B(cpu.x);
}

/*
 * @routine 051C:59E CountHitThenByState051BBD9E
 * @run 70:BD9E
 * WHAT IT DOES: Counts OBJ_WORK_D up, checks for a hit ($BDCE) and goes to the state's handler.
 * HOW: A table of handlers at $BDB6.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void CountHitThenByState051BBD9E(uint8_t slot)
{
    INC8(OBJ->work_d[slot]);
    jsr_push(0xBDA4);
    State11WhenHit051BBDCE(slot);
    jsr_pop();
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, CountHitThenByState051BBD9EStates);
}

void abi_CountHitThenByState051BBD9E(void)
{
    CountHitThenByState051BBD9E(cpu.x);
}

/*
 * @routine 051C:5CE State11WhenHit051BBDCE
 * @run 70:BDCE
 * WHAT IT DOES: Under state $0B, a hit (OBJ_HIT_STATUS bit 7) goes to state $0B, substate 0.
 * HOW: Two tests.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; CountHitThenByState051BBD9E reads no register after it.
 */
void State11WhenHit051BBDCE(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) >= 0x0B) {
        return;
    }
    if ((RD8(OBJ->hit_status[slot]) & 0x80) == 0) {
        return;
    }
    WR8(OBJ->state[slot], 0x0B);
    WR8(OBJ->substate[slot], 0);
}

void abi_State11WhenHit051BBDCE(void)
{
    State11WhenHit051BBDCE(cpu.x);
}
