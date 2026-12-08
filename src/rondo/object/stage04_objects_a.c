/*
 * Stage 04's objects, runs AA35-B300.
 */
#include "stage_obj_ops.h"
#include "object_lift_c.h"
#include "stage_enemies_l7.h"
#include "stage04_objects_a.h"
#include "calls_b.h"

enum {
    ByState07DAABDDStates = 0xABEF,
    FlickerThenShatter07DALevels = 0xAC60,      /* water level words */
    FlickerThenDrop07DALevels = 0xAC9F,         /* water level words */
    ThrowShards07DAShards = 0xACFE,             /* $18 rows: count, X, Y, VX high and low, VY high and low, wait */
    FallAfterWaitList07DALists = 0xADE7,        /* list addresses */
    FloatingLanterns07DAPlaces = 0xAF05,        /* X and Y by number */
    FloatingLanterns07DASpeeds = 0xAF0D,        /* eight bytes by number: VX word, VY word, VY limit, VY step, VX step */
    ByState07DAAF5DStates = 0xAF6F,
    LoadShard07DAFrames = 0xAFD7,               /* frame by argument */
    LoadShard07DASpeeds = 0xAFDB,               /* VX word, VY word by argument */
    FallWithListByArgument07DALists = 0xAFEB,   /* list addresses */
    TrailedOrbit07DAKicks = 0xB17E,             /* swing kick by side */
    AngleHistory07DA = 0xB1D0,                  /* 32 angles, newest first */
    LinkLoadThenFollow07DADrops = 0xB199,       /* VY high by link */
    LinkFollowChain07DADelays = 0xB1C8,         /* history position by link */
    ByState07DAB1F0States = 0xB202,
    BobOnList07DAList = 0xB234,                 /* a frame list */
    ByState07DAB261States = 0xB273,
    WaitForPlayerState07DAList = 0xB297,
    FadeCdAtListEnd07DAList = 0xB2CC,
    CountCheckThenByState07DAStates = 0xB303,
    SOUND_STOP = 0xFF,                          /* StopSound's command */
    STAGE_FADE = 0x0C,
};

/* JSR to a routine of this file. */
#define CALL(ret, call) do { jsr_push(ret); call; jsr_pop(); } while (0)

static AxisMove move_x_carry(uint8_t slot, uint16_t ret)
{
    AxisMove m;

    CALL(ret, m = ApplyVelocityX(slot));
    return m;
}

/* JSR StopSound's vector: StopSound sends command $FF, a jump into SoundCommand. */
static void stop_sound(uint8_t slot, uint8_t y, uint16_t ret)
{
    sound(SOUND_STOP, slot, y, ret);
}

/* The water level from a table of words by the count's low three bits. */
static void water_level(uint16_t levels, uint8_t count)
{
    uint8_t row = (uint8_t)((count & 0x07) << 1);

    WR8(LEVELW->y.lo, rd8((uint16_t)(levels + row)));
    WR8(LEVELW->y.hi, rd8((uint16_t)(levels + 1 + row)));
}

/* A step list chosen by a doubled number, then gravity and the move (the handlers end in JMP ApplyVelocity). */
static void fall_on_list(uint8_t slot, uint16_t lists, uint8_t number, uint16_t step_ret, uint16_t gravity_ret)
{
    uint8_t row = (uint8_t)(number << 1);
    uint8_t y = row;

    WR8(ZP->temp10, rd8((uint16_t)(lists + row)));
    WR8(ZP->temp11, rd8((uint16_t)(lists + 1 + row)));
    CALL(step_ret, (void)StepObjectFrames(slot, &y));
    (void)gravity_unlimited(slot, gravity_ret);
    (void)ApplyVelocity(slot);
}

void abi_VecStopSound(void);   /* system/vectors.c */

/*
 * @routine 07DA:235 BounceOffWallsHigh07DA
 * @run 70:AA35
 * WHAT IT DOES: Moves sideways; when the terrain ahead is solid at height 9 and height 2, turns back and moves again. Carry set when
 * it turned.
 * HOW: ApplyVelocityX, two ProbeTerrain on the side of the movement, the answers in TileHit.
 * WAITS: no.
 * Entry: X the object, Y the first probe's column, zProduct1 the probe height. Exit: true (C set) when it bounced off
 * a wall (its X speed turned round and moved again); X kept.
 */
bool BounceOffWallsHigh07DA(uint8_t slot, uint8_t y)
{
    AxisMove moved;
    uint8_t side, next, hits, speed;

    moved = move_x_carry(slot, 0xAA38);
    (void)probe_terrain(0x09, slot, y, move_carry(moved), 0xAA3D);
    speed = RD8(OBJ->vx_hi[slot]);
    side = (uint8_t)((speed >> 7) ^ 0x01);
    next = (uint8_t)(side + 1);
    if ((RD8(LEVEL->tile_hit[next]) & 0x01) != 0) {      /* clear: BEQ straight to the turn */
        (void)probe_terrain(0x02, slot, side, (speed & 0x40) != 0, 0xAA53);   /* C: bit 6, from the second ROL */
        side = (uint8_t)(((RD8(OBJ->vx_hi[slot]) >> 7) ^ 0x01) << 1);
        next = (uint8_t)(side + 1);
        hits = RD8(LEVEL->tile_hit[side]);
        hits = (uint8_t)(hits | RD8(LEVEL->tile_hit[next]));
        if ((hits & 0x02) == 0) {
            return false;
        }
    }
    negate_x(slot, 0xAA6D);
    move_x(slot, 0xAA70);
    return true;
}

void abi_BounceOffWallsHigh07DA(void)
{
    abi_flag(P_C, BounceOffWallsHigh07DA(cpu.x, cpu.y));
}

/*
 * @routine 07DA:3DD ByState07DAABDD
 * @run 70:ABDD
 * WHAT IT DOES: Goes to the state's handler.
 * HOW: A table of handlers at $ABEF.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void ByState07DAABDD(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ByState07DAABDDStates);
}

void abi_ByState07DAABDD(void)
{
    ByState07DAABDD(cpu.x);
}

/*
 * @routine 07DA:3F7 LoadAndLockPlayer07DA
 * @run 70:ABF7
 * WHAT IT DOES: Loads the record and records the event; zField92 cleared, a wait of $40, and the player's piece place $10, start
 * pose 2, swoop count 0 and attack flags 2.
 * HOW: Stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LoadAndLockPlayer07DA(uint8_t slot)
{
    load_record(slot, 0xABFA);
    record_event(slot, 0xABFD);
    WR8(ZP->field92, 0);
    WR8(OBJ->piece_next[slot], 0x40);
    WR8(OBJ->piece_place[0], 0x10);
    WR8(PVARS2->start_pose, 0x02);
    WR8(OBJ->swoop_speed_lo[0], 0);
    wr8(HitAttackFlags, 0x02);
}

void abi_LoadAndLockPlayer07DA(void)
{
    LoadAndLockPlayer07DA(cpu.x);
}

/*
 * @routine 07DA:417 StopSoundWhenTimeRuns07DA
 * @run 70:AC17
 * WHAT IT DOES: Keeps the player's piece place at $10 while time is slowed; once not, at $C0 stops the sound, plays $56, clears
 * the attack flags and goes on.
 * HOW: StopSound and SoundCommand.
 * WAITS: no.
 * Entry: X the object, Y as the dispatch left it (it reaches the calls below). Exit: X kept; no caller reads more (it
 * ends an object's handler).
 */
void StopSoundWhenTimeRuns07DA(uint8_t slot, uint8_t y)
{
    WR8(OBJ->piece_place[0], 0x10);
    if (RD8(PVARS->time_slow_mode) != 0) {
        return;
    }
    WR8(OBJ->piece_place[0], 0xC0);
    stop_sound(slot, y, 0xAC29);
    sound(0x56, slot, y, 0xAC2E);
    wr8(HitAttackFlags, 0);
    INC8(OBJ->state[slot]);
}

void abi_StopSoundWhenTimeRuns07DA(void)
{
    StopSoundWhenTimeRuns07DA(cpu.x, cpu.y);
}

/*
 * @routine 07DA:435 FlickerThenShatter07DA
 * @run 70:AC35
 * WHAT IT DOES: Counts the wait down, flickering the water level from the table at $AC60; at zero draws tile script 3, throws the
 * shards ($ACAF) and waits $80.
 * HOW: DrawTileScript and a call.
 * WAITS: no.
 * Entry: X the object. Exit: X as ThrowShards07DA leaves it (read back from zClimbStepBefore); no caller reads more
 * (it ends an object's handler).
 */
uint8_t FlickerThenShatter07DA(uint8_t slot)
{
    if (DEC8(OBJ->piece_next[slot]) != 0) {
        water_level(FlickerThenShatter07DALevels, RD8(OBJ->piece_next[slot]));
        return slot;
    }
    CALL(0xAC40, (void)DrawTileScript(0x03, 0));
    CALL(0xAC43, slot = ThrowShards07DA(slot));
    WR8(OBJ->piece_next[slot], 0x80);
    INC8(OBJ->state[slot]);
    return slot;
}

void abi_FlickerThenShatter07DA(void)
{
    cpu.x = FlickerThenShatter07DA(cpu.x);
}

/*
 * @routine 07DA:470 FlickerThenDrop07DA
 * @run 70:AC70
 * WHAT IT DOES: Counts the wait down, flickering the water level; at zero clears the water level and the time slowing, clears slot
 * $4B, starts a kind $AA object here and clears this one.
 * HOW: ClearObjectInY, StartObjectAtPlace.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FlickerThenDrop07DA(uint8_t slot)
{
    if (DEC8(OBJ->piece_next[slot]) != 0) {
        water_level(FlickerThenDrop07DALevels, RD8(OBJ->piece_next[slot]));
        return;
    }
    WR8(LEVELW->y.lo, 0);
    WR8(LEVELW->y.hi, 0);
    WR8(PVARS->time_slow_mode, 0);
    clear_slot(0x4B, 0xAC97);
    start_at_place(0xAA, slot, 0x4B, 0xAC9C);
    ClearObject(slot);
}

void abi_FlickerThenDrop07DA(void)
{
    FlickerThenDrop07DA(cpu.x);
}

/*
 * @routine 07DA:4AF ThrowShards07DA
 * @run 70:ACAF
 * WHAT IT DOES: Starts a kind $3F shard in each of up to $18 free slots from $20, its place, speeds and counts from the table at
 * $ACFE, eight bytes each.
 * HOW: FindFreeSlotFrom20; the row in zBurstCount, X kept in zClimbStepBefore.
 * WAITS: no.
 * Entry: X the object. Exit: X the byte read back from zClimbStepBefore after each shard (where it was kept), which
 * FlickerThenShatter07DA goes on with.
 */
uint8_t ThrowShards07DA(uint8_t slot)
{
    uint8_t shard, to, row;

    shard = 0;
    do {
        WR8(ZP->burst_count, shard);
        if (!find_slot(FindFreeSlotFrom20, &to, 0xACB5)) {
            return slot;
        }
        WR8(OBJ->kind[to], 0x3F);
        WR8(ZP->climb_step_before, slot);
        row = (uint8_t)(RD8(ZP->burst_count) << 3);
        WR8(OBJ->piece_next[to], rd8((uint16_t)(ThrowShards07DAShards + row)));
        WR8(OBJ->x_lo[to], rd8((uint16_t)(ThrowShards07DAShards + 1 + row)));
        WR8(OBJ->y_lo[to], rd8((uint16_t)(ThrowShards07DAShards + 2 + row)));
        WR8(OBJ->vx_hi[to], rd8((uint16_t)(ThrowShards07DAShards + 3 + row)));
        WR8(OBJ->vx_lo[to], rd8((uint16_t)(ThrowShards07DAShards + 4 + row)));
        WR8(OBJ->vy_hi[to], rd8((uint16_t)(ThrowShards07DAShards + 5 + row)));
        WR8(OBJ->vy_lo[to], rd8((uint16_t)(ThrowShards07DAShards + 6 + row)));
        WR8(OBJ->piece_place[to], rd8((uint16_t)(ThrowShards07DAShards + 7 + row)));
        slot = RD8(ZP->climb_step_before);
        shard = (uint8_t)(RD8(ZP->burst_count) + 1);
    } while (shard < 0x18);
    return slot;
}

void abi_ThrowShards07DA(void)
{
    cpu.x = ThrowShards07DA(cpu.x);
}

/*
 * @routine 07DA:5BE FallAfterWaitList07DA
 * @run 70:ADBE
 * WHAT IT DOES: State 0 loads the record; then waits out OBJ_PIECE_PLACE, then steps the list OBJ_PIECE_NEXT picks and falls.
 * HOW: StepObjectFrames, ApplyGravityUnlimited, ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FallAfterWaitList07DA(uint8_t slot)
{
    uint8_t nz;
    bool carry;

    if (RD8(OBJ->state[slot]) == 0) {
        (void)LoadObjectRecord(slot, &nz, &carry);
        return;
    }
    if (RD8(OBJ->piece_place[slot]) != 0) {
        DEC8(OBJ->piece_place[slot]);
        return;
    }
    fall_on_list(slot, FallAfterWaitList07DALists, RD8(OBJ->piece_next[slot]), 0xADE1, 0xADE4);
}

void abi_FallAfterWaitList07DA(void)
{
    FallAfterWaitList07DA(cpu.x);
}

/*
 * @routine 07DA:649 FloatingLanterns07DA
 * @run 70:AE49
 * WHAT IT DOES: State 0 sets it from the table by OBJ_START_ARG: speeds, entry place and, on later sections, the flip. Then it
 * flickers every fourth frame by its number, slows by the table, moves and returns to its place when low.
 * HOW: Eight-byte rows of speeds; a place word per number.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FloatingLanterns07DA(uint8_t slot)
{
    uint8_t row, limit, lo, step;
    bool carry;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xAE51);
        record_event(slot, 0xAE54);
        row = (uint8_t)(RD8(OBJ->start_arg[slot]) << 3);
        WR8(OBJ->piece_next[slot], row);
        WR8(OBJ->vx_hi[slot], rd8((uint16_t)(FloatingLanterns07DASpeeds + 1 + row)));
        WR8(OBJ->vx_lo[slot], rd8((uint16_t)(FloatingLanterns07DASpeeds + row)));
        WR8(OBJ->vy_hi[slot], rd8((uint16_t)(FloatingLanterns07DASpeeds + 3 + row)));
        WR8(OBJ->vy_lo[slot], rd8((uint16_t)(FloatingLanterns07DASpeeds + 2 + row)));
        WR8(OBJ->x_hi[slot], 0);
        WR8(OBJ->y_hi[slot], 0xFF);
        row = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
        lo = rd8((uint16_t)(FloatingLanterns07DAPlaces + row));
        WR8(OBJ->x_lo[slot], lo);
        WR8(OBJ->piece_place[slot], lo);
        lo = rd8((uint16_t)(FloatingLanterns07DAPlaces + 1 + row));
        WR8(OBJ->y_lo[slot], lo);
        WR8(OBJ->swoop_speed_lo[slot], lo);
        if (RD8(ZP->field83) != 0) {
            WR8(OBJ->sprite_flip[slot], 0x80);
        }
        return;
    }
    WR8(OBJ->frame[slot], 0x29);
    lo = (uint8_t)(RD8(ZP->wave_counter) & 0x03);
    if (lo == RD8(OBJ->start_arg[slot])) {
        WR8(OBJ->frame[slot], 0);
    }
    row = RD8(OBJ->piece_next[slot]);
    limit = RD8(OBJ->vy_hi[slot]);
    if (limit < rd8((uint16_t)(FloatingLanterns07DASpeeds + 6 + row))) {
        lo = RD8(OBJ->vy_lo[slot]);
        step = rd8((uint16_t)(FloatingLanterns07DASpeeds + 4 + row));
        carry = lo + step > 0xFF;
        WR8(OBJ->vy_lo[slot], (uint8_t)(lo + step));
        WR8(OBJ->vy_hi[slot], (uint8_t)(RD8(OBJ->vy_hi[slot]) + carry));
        lo = RD8(OBJ->vx_lo[slot]);
        step = rd8((uint16_t)(FloatingLanterns07DASpeeds + 5 + row));
        carry = lo >= step;
        WR8(OBJ->vx_lo[slot], (uint8_t)(lo - step));
        WR8(OBJ->vx_hi[slot], (uint8_t)(RD8(OBJ->vx_hi[slot]) - !carry));
    }
    move(slot, 0xAEE2);
    if (RD8(OBJ->y_hi[slot]) != 0x01 || RD8(OBJ->y_lo[slot]) < 0x20) {
        return;
    }
    WR8(OBJ->x_hi[slot], 0);
    WR8(OBJ->y_hi[slot], 0xFF);
    WR8(OBJ->x_lo[slot], RD8(OBJ->piece_place[slot]));
    WR8(OBJ->y_lo[slot], RD8(OBJ->swoop_speed_lo[slot]));
}

void abi_FloatingLanterns07DA(void)
{
    FloatingLanterns07DA(cpu.x);
}

/*
 * @routine 07DA:72D PaletteSwapEveryThird07DA
 * @run 70:AF2D
 * WHAT IT DOES: State 0 sets a count of 3. Then each frame starts script $80 or $81 in slot 4 and swaps which every third frame.
 * HOW: StartScriptSlotKind4.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void PaletteSwapEveryThird07DA(uint8_t slot)
{
    uint8_t script;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xAF35);
        WR8(OBJ->piece_next[slot], 0x03);
        return;
    }
    push8(slot);
    script = (uint8_t)((RD8(OBJ->piece_place[slot]) & 0x01) + 0x80);
    CALL(0xAF49, (void)StartScriptSlotKind4(script, 0x04));
    slot = pull8();
    if (DEC8(OBJ->piece_next[slot]) != 0) {
        return;
    }
    WR8(OBJ->piece_next[slot], 0x03);
    WR8(OBJ->piece_place[slot], (uint8_t)(RD8(OBJ->piece_place[slot]) ^ 0x01));
}

void abi_PaletteSwapEveryThird07DA(void)
{
    PaletteSwapEveryThird07DA(cpu.x);
}

/*
 * @routine 07DA:75D ByState07DAAF5D
 * @run 70:AF5D
 * WHAT IT DOES: Goes to the state's handler.
 * HOW: A table of handlers at $AF6F.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void ByState07DAAF5D(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ByState07DAAF5DStates);
}

void abi_ByState07DAAF5D(void)
{
    ByState07DAAF5D(cpu.x);
}

/*
 * @routine 07DA:775 LoadShard07DA
 * @run 70:AF75
 * WHAT IT DOES: Loads the record with the frame and speeds OBJ_START_ARG picks and a wait of $28.
 * HOW: Tables by argument.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LoadShard07DA(uint8_t slot)
{
    uint8_t arg, row;

    load_record(slot, 0xAF78);
    arg = RD8(OBJ->start_arg[slot]);
    WR8(OBJ->frame[slot], rd8((uint16_t)(LoadShard07DAFrames + arg)));
    WR8(OBJ->piece_next[slot], 0x28);
    row = (uint8_t)(RD8(OBJ->start_arg[slot]) << 2);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(LoadShard07DASpeeds + 1 + row)));
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(LoadShard07DASpeeds + row)));
    WR8(OBJ->vy_hi[slot], rd8((uint16_t)(LoadShard07DASpeeds + 3 + row)));
    WR8(OBJ->vy_lo[slot], rd8((uint16_t)(LoadShard07DASpeeds + 2 + row)));
}

void abi_LoadShard07DA(void)
{
    LoadShard07DA(cpu.x);
}

/*
 * @routine 07DA:7A5 CountOutWhenFlagged07DA
 * @run 70:AFA5
 * WHAT IT DOES: Once zField92 is clear, counts the wait out, records the event and goes on, with sound $4E for number 0.
 * HOW: RecordObjectEvent.
 * WAITS: no.
 * Entry: X the object, Y as the dispatch left it (the sound's Y unless the event is marked). Exit: X kept; no caller
 * reads more (it ends an object's handler).
 */
void CountOutWhenFlagged07DA(uint8_t slot, uint8_t entry_y)
{
    uint8_t stored, event, byte, y;

    if (RD8(ZP->field92) != 0) {
        return;
    }
    if (DEC8(OBJ->piece_next[slot]) != 0) {
        return;
    }
    y = entry_y;
    jsr_push(0xAFB1);
    if (RecordObjectEvent(slot, &stored, &event, &byte)) {
        y = byte;
    }
    jsr_pop();
    INC8(OBJ->state[slot]);
    if (RD8(OBJ->start_arg[slot]) != 0) {
        return;
    }
    sound(0x4E, slot, y, 0xAFBE);
}

void abi_CountOutWhenFlagged07DA(void)
{
    CountOutWhenFlagged07DA(cpu.x, cpu.y);
}

/*
 * @routine 07DA:7BF FallWithListByArgument07DA
 * @run 70:AFBF
 * WHAT IT DOES: Steps the list OBJ_START_ARG picks from the table at $AFEB and falls.
 * HOW: StepObjectFrames, ApplyGravityUnlimited, ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FallWithListByArgument07DA(uint8_t slot)
{
    fall_on_list(slot, FallWithListByArgument07DALists, RD8(OBJ->start_arg[slot]), 0xAFD1, 0xAFD4);
}

void abi_FallWithListByArgument07DA(void)
{
    FallWithListByArgument07DA(cpu.x);
}

/*
 * @routine 07DB:010 TrailedOrbit07DB
 * @run 70:B010
 * WHAT IT DOES: State 0: loads the record, fills the angle history with $40 and starts seven kind $C8 links in the slots below,
 * numbered. Then follows the object in the slot below, orbiting it: a hit turns the swing, which eases back.
 * HOW: The angle history at $B1D0, shifted each frame; a 16-bit swing.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void TrailedOrbit07DB(uint8_t slot)
{
    uint8_t i, link, side, lo, add;
    bool carry;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xB018);
        WR8(OBJ->piece_next[slot], 0x40);
        for (i = 0; i < 0x20; i++) {
            wr8((uint16_t)(AngleHistory07DA + i), 0x40);
        }
        link = (uint8_t)(slot - 0x07);
        WR8(ZP->temp00, 0x07);
        WR8(ZP->temp01, 0);
        do {
            clear_slot(link, 0xB036);
            start_at_place(0xC8, slot, link, 0xB03B);
            WR8(OBJ->piece_place[link], RD8(ZP->temp01));
            link++;
            INC8(ZP->temp01);
        } while (DEC8(ZP->temp00) != 0);
        return;
    }
    copy_place_back((uint8_t)(slot - 1), slot, 0xB04E);
    WR8(OBJ->vy_hi[slot], 0x08);
    move_y(slot, 0xB056);
    WR8(ZP->temp00, 0);
    WR8(ZP->temp01, 0x08);
    velocity_from_angle(RD8(OBJ->piece_next[slot]), slot, 0xB062);
    move(slot, 0xB065);
    if (RD8(OBJ->hit_taken[slot]) != 0) {
        sound(0x12, slot, 0, 0xB06F);                     /* SetVelocityFromAngle leaves Y 0 */
        WR8(OBJ->invuln_timer[slot], 0x20);
        side = (uint8_t)(side_of_player(slot, 0xB077) & 0x01);
        lo = RD8(OBJ->swoop_speed_lo[slot]);
        WR8(OBJ->swoop_speed_lo[slot], (uint8_t)(lo + rd8((uint16_t)(TrailedOrbit07DAKicks + side))));
        WR8(OBJ->rain_count[slot], 0x0A);
    }
    CALL(0xB08C, ShiftAngleHistory07DB(slot));
    CALL(0xB08F, DampSwingAtTurn07DB(slot));
    CALL(0xB092, DampSwingAtBottom07DB(slot));
    WR8(OBJ->fall_lo[slot], RD8(OBJ->swoop_speed_lo[slot]));
    lo = RD8(OBJ->piece_place[slot]);
    add = RD8(OBJ->swoop_speed_hi[slot]);
    carry = lo + add > 0xFF;
    WR8(OBJ->piece_place[slot], (uint8_t)(lo + add));
    lo = RD8(OBJ->piece_next[slot]);
    WR8(OBJ->piece_next[slot], (uint8_t)(lo + RD8(OBJ->swoop_speed_lo[slot]) + carry));
    CALL(0xB0AE, ClampSwingAngle07DB(slot));
    if (RD8(OBJ->piece_next[slot]) >= 0x40) {
        lo = RD8(OBJ->swoop_speed_hi[slot]);
        add = RD8(OBJ->rain_count[slot]);
        carry = lo >= add;
        WR8(OBJ->swoop_speed_hi[slot], (uint8_t)(lo - add));
        WR8(OBJ->swoop_speed_lo[slot], (uint8_t)(RD8(OBJ->swoop_speed_lo[slot]) - !carry));
        return;
    }
    lo = RD8(OBJ->swoop_speed_hi[slot]);
    add = RD8(OBJ->rain_count[slot]);
    carry = lo + add > 0xFF;
    WR8(OBJ->swoop_speed_hi[slot], (uint8_t)(lo + add));
    WR8(OBJ->swoop_speed_lo[slot], (uint8_t)(RD8(OBJ->swoop_speed_lo[slot]) + carry));
}

void abi_TrailedOrbit07DB(void)
{
    TrailedOrbit07DB(cpu.x);
}

/*
 * @routine 07DB:0DB ShiftAngleHistory07DB
 * @run 70:B0DB
 * WHAT IT DOES: Shifts the 32-angle history along and puts this object's angle first.
 * HOW: A copy from the end.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; TrailedOrbit07DB reads no register after it.
 */
void ShiftAngleHistory07DB(uint8_t slot)
{
    uint8_t i;

    for (i = 0x1F; i != 0; i--) {
        wr8((uint16_t)(AngleHistory07DA + i), rd8((uint16_t)(AngleHistory07DA - 1 + i)));
    }
    wr8(AngleHistory07DA, RD8(OBJ->piece_next[slot]));
}

void abi_ShiftAngleHistory07DB(void)
{
    ShiftAngleHistory07DB(cpu.x);
}

/*
 * @routine 07DB:0ED DampSwingAtTurn07DB
 * @run 70:B0ED
 * WHAT IT DOES: When the swing speed changes sign, takes one from the easing, down to 1.
 * HOW: An EOR of the old and new high bytes.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; TrailedOrbit07DB reads no register after it.
 */
void DampSwingAtTurn07DB(uint8_t slot)
{
    uint8_t speed;

    speed = RD8(OBJ->swoop_speed_lo[slot]);
    if (((speed ^ RD8(OBJ->fall_lo[slot])) & 0x80) == 0) {
        return;
    }
    if (RD8(OBJ->rain_count[slot]) == 0x01) {
        return;
    }
    DEC8(OBJ->rain_count[slot]);
}

void abi_DampSwingAtTurn07DB(void)
{
    DampSwingAtTurn07DB(cpu.x);
}

/*
 * @routine 07DB:100 DampSwingAtBottom07DB
 * @run 70:B100
 * WHAT IT DOES: Each time the angle passes the bottom ($40), takes a quarter off the swing speed, stopping the easing at zero.
 * HOW: A signed 16-bit divide by four; OBJ_WORK_J the half passed.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; TrailedOrbit07DB reads no register after it.
 */
void DampSwingAtBottom07DB(uint8_t slot)
{
    uint8_t i, lo, cut;
    bool carry;

    if (RD8(OBJ->work_j[slot]) != 0) {
        if (RD8(OBJ->piece_next[slot]) < 0x40) {
            return;
        }
    } else if (RD8(OBJ->piece_next[slot]) >= 0x40) {
        return;
    }
    WR8(OBJ->work_j[slot], (uint8_t)(RD8(OBJ->work_j[slot]) ^ 0x01));
    WR8(ZP->temp01, RD8(OBJ->swoop_speed_lo[slot]));
    WR8(ZP->temp00, RD8(OBJ->swoop_speed_hi[slot]));
    for (i = 0; i < 2; i++) {                             /* the swing word over 4, its sign kept */
        carry = (RD8(ZP->temp01) & 0x80) != 0;
        carry = ROR8(ZP->temp01, carry);
        (void)ROR8(ZP->temp00, carry);
    }
    lo = RD8(OBJ->swoop_speed_hi[slot]);
    cut = RD8(ZP->temp00);
    carry = lo >= cut;
    WR8(OBJ->swoop_speed_hi[slot], (uint8_t)(lo - cut));
    lo = RD8(OBJ->swoop_speed_lo[slot]);
    WR8(OBJ->swoop_speed_lo[slot], (uint8_t)(lo - RD8(ZP->temp01) - !carry));
    lo = RD8(OBJ->swoop_speed_lo[slot]);
    if ((lo | RD8(OBJ->swoop_speed_hi[slot])) != 0) {
        return;
    }
    WR8(OBJ->rain_count[slot], 0);
}

void abi_DampSwingAtBottom07DB(void)
{
    DampSwingAtBottom07DB(cpu.x);
}

/*
 * @routine 07DB:151 ClampSwingAngle07DB
 * @run 70:B151
 * WHAT IT DOES: Keeps the angle between $C0 and $80 round the top: past $80 it stops there, and below 0 it stops at 0.
 * HOW: Compares; a stop clears the swing speed.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; TrailedOrbit07DB reads no register after it.
 */
void ClampSwingAngle07DB(uint8_t slot)
{
    uint8_t angle;

    angle = RD8(OBJ->piece_next[slot]);
    if (angle < 0xC0 && angle >= 0x40) {
        if (RD8(OBJ->piece_next[slot]) < 0x80) {
            return;
        }
        WR8(OBJ->piece_next[slot], 0x80);
        WR8(OBJ->swoop_speed_lo[slot], 0);
        WR8(OBJ->swoop_speed_hi[slot], 0);
        return;
    }
    if ((RD8(OBJ->piece_next[slot]) & 0x80) == 0) {
        return;
    }
    WR8(OBJ->piece_next[slot], 0);
    WR8(OBJ->swoop_speed_lo[slot], 0);
    WR8(OBJ->swoop_speed_hi[slot], 0);
}

void abi_ClampSwingAngle07DB(void)
{
    ClampSwingAngle07DB(cpu.x);
}

/*
 * @routine 07DB:184 LinkLoadThenFollow07DB
 * @run 70:B184
 * @stop B199
 * WHAT IT DOES: State 0 loads the record and drops by the link's number; later follows the chain ($B1A0).
 * HOW: ApplyVelocityY.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LinkLoadThenFollow07DB(uint8_t slot)
{
    uint8_t link;

    if (RD8(OBJ->state[slot]) != 0) {
        LinkFollowChain07DB(slot);
        return;
    }
    load_record(slot, 0xB18C);
    link = RD8(OBJ->piece_place[slot]);
    WR8(OBJ->vy_hi[slot], rd8((uint16_t)(LinkLoadThenFollow07DADrops + link)));
    move_y(slot, 0xB198);
}

void abi_LinkLoadThenFollow07DB(void)
{
    LinkLoadThenFollow07DB(cpu.x);
}

/*
 * @routine 07DB:1A0 LinkFollowChain07DB
 * @run 70:B1A0
 * WHAT IT DOES: Takes the angle from the history by the link's number and places itself at that angle from the link below.
 * HOW: CopyObjectPlaceBack and SetVelocityFromAngle with magnitude $0800.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LinkFollowChain07DB(uint8_t slot)
{
    uint8_t link, delay;

    link = RD8(OBJ->piece_place[slot]);
    delay = rd8((uint16_t)(LinkFollowChain07DADelays + link));
    WR8(OBJ->piece_next[slot], rd8((uint16_t)(AngleHistory07DA + delay)));
    if (RD8(OBJ->piece_place[slot]) == 0) {
        return;
    }
    copy_place_back((uint8_t)(slot - 1), slot, 0xB1B8);
    WR8(ZP->temp00, 0);
    WR8(ZP->temp01, 0x08);
    velocity_from_angle(RD8(OBJ->piece_next[slot]), slot, 0xB1C4);
    move(slot, 0xB1C7);
}

void abi_LinkFollowChain07DB(void)
{
    LinkFollowChain07DB(cpu.x);
}

/*
 * @routine 07DB:1F0 ByState07DAB1F0
 * @run 70:B1F0
 * WHAT IT DOES: Goes to the state's handler.
 * HOW: A table of handlers at $B202.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void ByState07DAB1F0(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ByState07DAB1F0States);
}

void abi_ByState07DAB1F0(void)
{
    ByState07DAB1F0(cpu.x);
}

/*
 * @routine 07DB:20A BobOnList07DAB234
 * @run 70:B20A
 * WHAT IT DOES: Steps the list at $B234, bobbing on the cosine of a stepping angle at half speed.
 * HOW: ScaleByCosine, ApplyVelocityY.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void BobOnList07DAB234(uint8_t slot)
{
    uint8_t y = 0;

    (void)step_list(slot, BobOnList07DAList, &y, 0xB215);
    WR8(ZP->temp00, 0x80);
    WR8(ZP->temp01, 0x00);
    scale_by(ScaleByCosine, RD8(OBJ->piece_next[slot]), 0xB223);
    WR8(OBJ->vy_hi[slot], RD8(ZP->plane_rows_left));
    WR8(OBJ->vy_lo[slot], RD8(ZP->sprite_flip_mask));
    move_y(slot, 0xB230);
    INC8(OBJ->piece_next[slot]);
}

void abi_BobOnList07DAB234(void)
{
    BobOnList07DAB234(cpu.x);
}

/*
 * @routine 07DB:239 SinkToLineBC07DB
 * @run 70:B239
 * WHAT IT DOES: Steps the list at $B234 and sinks at $0140 to Y $BC, then goes on.
 * HOW: ApplyVelocityY.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SinkToLineBC07DB(uint8_t slot)
{
    uint8_t y = 0;

    (void)step_list(slot, BobOnList07DAList, &y, 0xB244);
    WR8(OBJ->vy_hi[slot], 0x01);
    WR8(OBJ->vy_lo[slot], 0x40);
    move_y(slot, 0xB251);
    if (RD8(OBJ->y_lo[slot]) < 0xBC) {
        return;
    }
    WR8(OBJ->y_lo[slot], 0xBC);
    INC8(OBJ->state[slot]);
}

void abi_SinkToLineBC07DB(void)
{
    SinkToLineBC07DB(cpu.x);
}

/*
 * @routine 07DB:261 ByState07DAB261
 * @run 70:B261
 * WHAT IT DOES: Goes to the state's handler.
 * HOW: A table of handlers at $B273.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void ByState07DAB261(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ByState07DAB261States);
}

void abi_ByState07DAB261(void)
{
    ByState07DAB261(cpu.x);
}

/*
 * @routine 07DB:27B WaitForPlayerState07DB
 * @run 70:B27B
 * WHAT IT DOES: Steps the list at $B297; once the player is in substate 1, restarts the animation and goes on.
 * HOW: The player's substate.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void WaitForPlayerState07DB(uint8_t slot)
{
    uint8_t y = 0;

    (void)step_list(slot, WaitForPlayerState07DAList, &y, 0xB286);
    if (RD8(OBJ->substate[0]) != 0x01) {
        return;
    }
    restart_animation(slot);
    INC8(OBJ->state[slot]);
}

void abi_WaitForPlayerState07DB(void)
{
    WaitForPlayerState07DB(cpu.x);
}

/*
 * @routine 07DB:2A2 FadeCdAtListEnd07DB
 * @run 70:B2A2
 * WHAT IT DOES: Steps the list at $B2CC; at its end fades the CD out ($0C) and goes on.
 * HOW: cd_fade.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FadeCdAtListEnd07DB(uint8_t slot)
{
    uint8_t y = 0;

    if (step_list(slot, FadeCdAtListEnd07DAList, &y, 0xB2AD) != FRAME_LIST_ENDED) {
        return;
    }
    push8(slot);
    CALL(0xB2B5, (void)vec_cd_fade(STAGE_FADE));
    slot = pull8();
    INC8(OBJ->state[slot]);
}

void abi_FadeCdAtListEnd07DB(void)
{
    FadeCdAtListEnd07DB(cpu.x);
}

/*
 * @routine 07DB:2BA EndStageAfterCount07DB
 * @run 70:B2BA
 * WHAT IT DOES: Counts the wait down by two; at zero raises mode event bit 1, sets zFieldA3 to 9 and clears the object.
 * HOW: Stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void EndStageAfterCount07DB(uint8_t slot)
{
    DEC8(OBJ->piece_next[slot]);
    if (DEC8(OBJ->piece_next[slot]) != 0) {
        return;
    }
    RMW8(ZP->mode_events, was, (uint8_t)(was | 0x02));
    WR8(ZP->fielda3, 0x09);
    ClearObject(slot);
}

void abi_EndStageAfterCount07DB(void)
{
    EndStageAfterCount07DB(cpu.x);
}

/*
 * @routine 07DB:2DB ExpandListsForPart3_07DB
 * @run 70:B2DB
 * WHAT IT DOES: Expands the stage lists of part 3 and goes back to part 2, then clears the object.
 * HOW: ExpandStageListsE with zField82 set around it.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ExpandListsForPart3_07DB(uint8_t slot)
{
    WR8(ZP->field82, 0x03);
    push8(slot);
    CALL(0xB2E3, (void)ExpandStageListsE());
    slot = pull8();
    WR8(ZP->field82, 0x02);
    ClearObject(slot);
}

void abi_ExpandListsForPart3_07DB(void)
{
    ExpandListsForPart3_07DB(cpu.x);
}

/*
 * @routine 07DB:2EB CountCheckThenByState07DB
 * @run 70:B2EB
 * WHAT IT DOES: Counts OBJ_FALL_LO, bursts when hit and flagged ($B311) and goes to the state's handler.
 * HOW: A table of handlers at $B303.
 * WAITS: no.
 * Entry: X the object, Y as the dispatch left it (BurstWhenFlaggedHit's sound takes it). Exit: as the handler leaves
 * them.
 */
void CountCheckThenByState07DB(uint8_t slot, uint8_t y)
{
    INC8(OBJ->fall_lo[slot]);
    CALL(0xB2F1, (void)BurstWhenFlaggedHit(slot, y));
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, CountCheckThenByState07DAStates);
}

void abi_CountCheckThenByState07DB(void)
{
    CountCheckThenByState07DB(cpu.x, cpu.y);
}
