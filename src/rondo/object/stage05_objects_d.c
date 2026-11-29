/*
 * Stage 05's objects, runs D083-D81B.
 *
 * The Y and C a terrain probe or a landing test is entered with reach only the terrain lookup, and stage 05's lookup
 * (TerrainLookupD, object/terrain.c) reads neither: where they are the values a handler was entered with, they are
 * passed as 0 and false.
 */
#include "stage_obj_ops.h"
#include "object_lift_c.h"
#include "stage05_objects_d.h"
#include "calls_b.h"

enum {
    StepAndPickSpeed093FSpeeds = 0xD135,        /* VX high by direction */
    StepAndPickSpeed093FList = 0xD137,          /* a frame list */
    BySubstate093FD184Handlers = 0xD196,        /* a handler per substate */
    PickNextAttack093FOrder = 0xD1C0,           /* substates in turn */
    SlashForward093FList = 0xD200,              /* a frame list */
    SlashForward093FSpeeds = 0xD219,            /* VX high by facing */
    BackStepWaiting093FList = 0xD23D,           /* a frame list */
    BackStepWaiting093FSpeeds = 0xD24A,         /* VX high by facing */
    ThrustForward093FSpeeds = 0xD283,           /* VX high by facing */
    ThrustForward093FList = 0xD285,             /* a frame list */
    ThrowRepeatedly093FList = 0xD30A,           /* a frame list */
    EndAttack093FPauses = 0xD340,               /* four pauses */
    BySubstate093FD344Handlers = 0xD356,        /* a handler per substate */
    RainDown093FList = 0xD386,                  /* a frame list */
    RainAtCounts093FTimes = 0xD3CB,             /* eight counts */
    RainAtCounts093FSpeeds = 0xD3D3,            /* VX high and VY high by row */
    DissolveStripX093FPlaces = 0xD465,          /* VRAM address per strip */
    ThrownDagger093FSpeeds = 0xD4DD,            /* VX high by facing */
    FlyDagger093FList = 0xD511,                 /* a frame list */
    FlyDagger093FBoxes = 0xD71D,                /* four bytes by frame */
    ByState093FD526Handlers = 0xD538,           /* a handler per state */
    HopFromFacing093FSpeeds = 0xD565,           /* VX words by facing */
    ShieldOnHolder093FBoxes = 0xD691,           /* four bytes by frame from 1 */
    ByState093FD745Handlers = 0xD757,           /* a handler per state */
    WaitByArgument093FWaits = 0xD770,           /* wait by argument */
    WalkAndPause093FLists = 0xD7D3,             /* list address by argument */
};

/* JSR to a routine of this file or a typed callee. */
#define CALL(ret, call) do { jsr_push(ret); call; jsr_pop(); } while (0)

/* The object's X on the map: the camera's X plus the object's; zTemp00 keeps the low byte, the high byte returned. */
static uint8_t map_x_high(uint8_t slot)
{
    uint8_t camera, place;
    bool carry;

    camera = RD8(SCROLL->x_lo[0]);
    place = RD8(OBJ->x_lo[slot]);
    WR8(ZP->temp00, (uint8_t)(camera + place));
    carry = camera + place > 0xFF;
    camera = RD8(SCROLLE->x_hi_screen[0]);
    return (uint8_t)(camera + RD8(OBJ->x_hi[slot]) + carry);
}

/*
 * @routine 093F:083 SetUpRidersAround093F
 * @run 71:D083
 * WHAT IT DOES: Loads the record, starts list channel 2 with list $84, a wait of $50, and a kind $39 object below and a kind $41 above.
 * HOW: ClearObjectInY and StartObjectAtPlace.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SetUpRidersAround093F(uint8_t slot)
{
    uint8_t to;

    load_record(slot, 0xD086);
    push8(slot);
    CALL(0xD08E, (void)StartListChannelKind2(0x84, 0x05));
    slot = pull8();
    WR8(OBJ->piece_place[slot], 0x50);
    to = (uint8_t)(slot - 1);
    clear_slot(to, 0xD09A);
    start_at_place(0x39, slot, to, 0xD09F);
    to = (uint8_t)(to + 2);
    clear_slot(to, 0xD0A4);
    start_at_place(0x41, slot, to, 0xD0A9);
}

void abi_SetUpRidersAround093F(void)
{
    SetUpRidersAround093F(cpu.x);
}

/*
 * @routine 093F:0AA NextOnFirstScreen093F
 * @run 71:D0AA
 * WHAT IT DOES: Goes on once on the first screen.
 * HOW: X high.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void NextOnFirstScreen093F(uint8_t slot)
{
    if (RD8(OBJ->x_hi[slot]) == 0) {
        INC8(OBJ->state[slot]);
    }
}

void abi_NextOnFirstScreen093F(void)
{
    NextOnFirstScreen093F(cpu.x);
}

/*
 * @routine 093F:0B3 WalkLeftUntilMap720_093F
 * @run 71:D0B3
 * WHAT IT DOES: Walks ($D0DD) leftward; at map X below $0720 goes to state 3. Counts the pause down ($D144).
 * HOW: The map X from the camera.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void WalkLeftUntilMap720_093F(uint8_t slot)
{
    uint8_t high;

    CALL(0xD0B6, StepAndPickSpeed093F(slot));
    WR8(OBJ->swoop_speed_lo[slot], 0);
    high = map_x_high(slot);
    if (high < 0x07 || (high == 0x07 && RD8(ZP->temp00) < 0x20)) {
        WR8(OBJ->state[slot], 0x03);
    }
    CALL(0xD0DC, CountPauseThenState4_093F(slot));
}

void abi_WalkLeftUntilMap720_093F(void)
{
    WalkLeftUntilMap720_093F(cpu.x);
}

/*
 * @routine 093F:0DD StepAndPickSpeed093F
 * @run 71:D0DD
 * WHAT IT DOES: Steps the list at $D137; on a new frame takes the speed for OBJ_SWOOP_SPEED_LO and moves turning at walls ($D0F3).
 * HOW: StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers read no register after it. On a new frame it runs on into
 * MoveTurningAtWalls093F with the direction as the probe's column.
 */
void StepAndPickSpeed093F(uint8_t slot)
{
    uint8_t y = 0, direction;

    if (step_list(slot, StepAndPickSpeed093FList, &y, 0xD0E8) != FRAME_CHANGED) {
        return;
    }
    direction = RD8(OBJ->swoop_speed_lo[slot]);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(StepAndPickSpeed093FSpeeds + direction)));
    MoveTurningAtWalls093F(slot, direction);
}

void abi_StepAndPickSpeed093F(void)
{
    StepAndPickSpeed093F(cpu.x);
}

/*
 * @routine 093F:0F3 MoveTurningAtWalls093F
 * @run 71:D0F3
 * WHAT IT DOES: Moves sideways; with no floor ahead (probe 9) or a wall ahead (probe 2), turns back and moves.
 * HOW: ApplyVelocityX and two ProbeTerrain with SpriteFlipMask 8.
 * WAITS: no.
 * Entry: X the object, Y the first probe's column. Exit: X kept; its callers read no register after it.
 */
void MoveTurningAtWalls093F(uint8_t slot, uint8_t column)
{
    AxisMove moved;
    uint8_t speed, side, hits;

    CALL(0xD0F6, moved = ApplyVelocityX(slot));
    WR8(ZP->sprite_flip_mask, 0x08);
    (void)probe_terrain(0x09, slot, column, move_carry(moved), 0xD0FF);
    speed = RD8(OBJ->vx_hi[slot]);
    side = (uint8_t)((speed >> 7) ^ 0x01);
    if ((RD8(LEVEL->tile_hit[side + 1]) & 0x01) != 0) {
        WR8(ZP->sprite_flip_mask, 0x08);
        (void)probe_terrain(0x02, slot, side, (speed & 0x40) != 0, 0xD119);   /* C: bit 6, from the second ROL */
        side = (uint8_t)(((RD8(OBJ->vx_hi[slot]) >> 7) ^ 0x01) << 1);
        hits = RD8(LEVEL->tile_hit[side]);
        hits = (uint8_t)(hits | RD8(LEVEL->tile_hit[side + 1]));
        if ((hits & 0x02) == 0) {
            return;
        }
    }
    negate_x(slot, 0xD132);
    (void)ApplyVelocityX(slot);
}

void abi_MoveTurningAtWalls093F(void)
{
    MoveTurningAtWalls093F(cpu.x, cpu.y);
}

/*
 * @routine 093F:144 CountPauseThenState4_093F
 * @run 71:D144
 * WHAT IT DOES: Counts OBJ_PIECE_PLACE out and goes to state 4.
 * HOW: A countdown.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers read no register after it.
 */
void CountPauseThenState4_093F(uint8_t slot)
{
    if (RD8(OBJ->piece_place[slot]) != 0) {
        DEC8(OBJ->piece_place[slot]);
        return;
    }
    WR8(OBJ->state[slot], 0x04);
    WR8(OBJ->substate[slot], 0);
}

void abi_CountPauseThenState4_093F(void)
{
    CountPauseThenState4_093F(cpu.x);
}

/*
 * @routine 093F:156 WalkRightUntilMap8A0_093F
 * @run 71:D156
 * WHAT IT DOES: Walks rightward; from map X $07A0 goes to state 2. Counts the pause down.
 * HOW: The map X from the camera.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void WalkRightUntilMap8A0_093F(uint8_t slot)
{
    uint8_t high;

    CALL(0xD159, StepAndPickSpeed093F(slot));
    WR8(OBJ->swoop_speed_lo[slot], 0x01);
    high = map_x_high(slot);
    if (high >= 0x08 || (high == 0x07 && RD8(ZP->temp00) >= 0xA0)) {
        WR8(OBJ->state[slot], 0x02);
    }
    CALL(0xD183, CountPauseThenState4_093F(slot));
}

void abi_WalkRightUntilMap8A0_093F(void)
{
    WalkRightUntilMap8A0_093F(cpu.x);
}

/*
 * @routine 093F:184 BySubstate093FD184
 * @run 71:D184
 * WHAT IT DOES: Goes to the substate's handler.
 * HOW: A table of handlers at $D196.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void BySubstate093FD184(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, BySubstate093FD184Handlers);
}

void abi_BySubstate093FD184(void)
{
    BySubstate093FD184(cpu.x);
}

/*
 * @routine 093F:1A2 PickNextAttack093F
 * @run 71:D1A2
 * WHAT IT DOES: Restarts the animation, a random repeat count and the next substate from the table by count.
 * HOW: NextRandom and a table.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void PickNextAttack093F(uint8_t slot)
{
    uint8_t row;

    restart_animation(slot);
    WR8(OBJ->work_k[slot], (uint8_t)(random_byte(0xD1AB) & 0x03));
    row = (uint8_t)(RD8(OBJ->fall_lo[slot]) & 0x07);
    WR8(OBJ->substate[slot], rd8((uint16_t)(PickNextAttack093FOrder + row)));
    INC8(OBJ->fall_lo[slot]);
}

void abi_PickNextAttack093F(void)
{
    PickNextAttack093F(cpu.x);
}

/*
 * @routine 093F:1C8 SlashForward093F
 * @run 71:D1C8
 * WHAT IT DOES: Steps the list at $D200, at step 8 sounding $95 and $1A, moving forward turning at walls; at its end a pause of $40 and the next substate.
 * HOW: MoveTurningAtWalls093F.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at both SoundCommands is
 * passed as 0: it only pushes and pulls it back, and the LDY that follows sets Y (Jeff, 2026-11-28).
 */
void SlashForward093F(uint8_t slot)
{
    uint8_t y = 0, facing;
    FrameStep step;

    step = step_list(slot, SlashForward093FList, &y, 0xD1D3);
    if (step == FRAME_LIST_ENDED) {
        WR8(OBJ->piece_next[slot], 0x40);
        INC8(OBJ->substate[slot]);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->anim_step[slot]) == 0x08) {
        sound(0x95, slot, 0, 0xD1E6);
        sound(0x1A, slot, 0, 0xD1EB);
    }
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(SlashForward093FSpeeds + facing)));
    MoveTurningAtWalls093F(slot, facing);
}

void abi_SlashForward093F(void)
{
    SlashForward093F(cpu.x);
}

/*
 * @routine 093F:21B BackStepWaiting093F
 * @run 71:D21B
 * WHAT IT DOES: Steps the list at $D23D, backing on new frames; the pause over, ends the attack ($D325).
 * HOW: MoveTurningAtWalls093F.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void BackStepWaiting093F(uint8_t slot)
{
    uint8_t y = 0, facing;

    if (step_list(slot, BackStepWaiting093FList, &y, 0xD226) == FRAME_CHANGED) {
        facing = RD8(OBJ->facing_left[slot]);
        WR8(OBJ->vx_hi[slot], rd8((uint16_t)(BackStepWaiting093FSpeeds + facing)));
        CALL(0xD234, MoveTurningAtWalls093F(slot, facing));
    }
    if (DEC8(OBJ->piece_next[slot]) != 0) {
        return;
    }
    EndAttack093F(slot);
}

void abi_BackStepWaiting093F(void)
{
    BackStepWaiting093F(cpu.x);
}

/*
 * @routine 093F:24C ThrustForward093F
 * @run 71:D24C
 * WHAT IT DOES: As SlashForward093F with the list at $D285, sounding $95 and 7 at step 9; at its end substate 2.
 * HOW: MoveTurningAtWalls093F.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at both SoundCommands is
 * passed as 0: it only pushes and pulls it back, and the LDY that follows sets Y (Jeff, 2026-11-28).
 */
void ThrustForward093F(uint8_t slot)
{
    uint8_t y = 0, facing;
    FrameStep step;

    step = step_list(slot, ThrustForward093FList, &y, 0xD257);
    if (step == FRAME_LIST_ENDED) {
        WR8(OBJ->piece_next[slot], 0x40);
        WR8(OBJ->substate[slot], 0x02);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->anim_step[slot]) == 0x09) {
        sound(0x95, slot, 0, 0xD267);
        sound(0x07, slot, 0, 0xD26C);
    }
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(ThrustForward093FSpeeds + facing)));
    MoveTurningAtWalls093F(slot, facing);
}

void abi_ThrustForward093F(void)
{
    ThrustForward093F(cpu.x);
}

/*
 * @routine 093F:2C8 ThrowRepeatedly093F
 * @run 71:D2C8
 * WHAT IT DOES: Steps the list at $D30A, throwing a kind $3B object with sounds $1B and $96 at frame $24; at its end repeats from step 6 while OBJ_WORK_K lasts, then ends the attack.
 * HOW: FindFreeSlotFrom30.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at both SoundCommands is
 * passed as 0: it only pushes and pulls it back, and the slot search sets Y (Jeff, 2026-11-28).
 */
void ThrowRepeatedly093F(uint8_t slot)
{
    uint8_t y = 0, to;
    FrameStep step;

    step = step_list(slot, ThrowRepeatedly093FList, &y, 0xD2D3);
    if (step == FRAME_LIST_ENDED) {
        if (RD8(OBJ->work_k[slot]) == 0) {
            EndAttack093F(slot);
            return;
        }
        DEC8(OBJ->work_k[slot]);
        WR8(OBJ->anim_step[slot], 0x06);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->frame[slot]) != 0x24) {
        return;
    }
    sound(0x1B, slot, 0, 0xD2E3);
    sound(0x96, slot, 0, 0xD2E8);
    if (!find_slot(FindFreeSlotFrom30, &to, 0xD2EB)) {
        return;
    }
    start_at_place(0x3B, slot, to, 0xD2F2);
    WR8(OBJ->facing_left[to], RD8(OBJ->facing_left[slot]));
}

void abi_ThrowRepeatedly093F(void)
{
    ThrowRepeatedly093F(cpu.x);
}

/*
 * @routine 093F:325 EndAttack093F
 * @run 71:D325
 * WHAT IT DOES: State 3 from its start with the next pause from the table.
 * HOW: A count of attacks in OBJ_SWOOP_SPEED_HI.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void EndAttack093F(uint8_t slot)
{
    uint8_t row;

    restart_animation(slot);
    WR8(OBJ->state[slot], 0x03);
    INC8(OBJ->swoop_speed_hi[slot]);
    row = (uint8_t)(RD8(OBJ->swoop_speed_hi[slot]) & 0x03);
    WR8(OBJ->piece_place[slot], rd8((uint16_t)(EndAttack093FPauses + row)));
}

void abi_EndAttack093F(void)
{
    EndAttack093F(cpu.x);
}

/*
 * @routine 093F:344 BySubstate093FD344
 * @run 71:D344
 * WHAT IT DOES: Goes to the substate's handler.
 * HOW: A table of handlers at $D356.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void BySubstate093FD344(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, BySubstate093FD344Handlers);
}

void abi_BySubstate093FD344(void)
{
    BySubstate093FD344(cpu.x);
}

/*
 * @routine 093F:35C RoarThenWait093F
 * @run 71:D35C
 * WHAT IT DOES: Sound $97, a count of $40 and the next substate.
 * HOW: SoundCommand.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at SoundCommand is passed
 * as 0: it only pushes and pulls it back, and nothing reads it after (Jeff, 2026-11-28).
 */
void RoarThenWait093F(uint8_t slot)
{
    sound(0x97, slot, 0, 0xD361);
    WR8(OBJ->piece_next[slot], 0x40);
    INC8(OBJ->substate[slot]);
}

void abi_RoarThenWait093F(void)
{
    RoarThenWait093F(cpu.x);
}

/*
 * @routine 093F:36A RainDown093F
 * @run 71:D36A
 * WHAT IT DOES: Steps the list at $D386, counting and raining ($D391); at its end the next substate with a count of $80.
 * HOW: StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void RainDown093F(uint8_t slot)
{
    uint8_t y = 0;

    if (step_list(slot, RainDown093FList, &y, 0xD375) == FRAME_LIST_ENDED) {
        INC8(OBJ->substate[slot]);
        WR8(OBJ->piece_next[slot], 0x80);
        return;
    }
    DEC8(OBJ->piece_next[slot]);
    RainAtCounts093F(slot);
}

void abi_RainDown093F(void)
{
    RainDown093F(cpu.x);
}

/*
 * @routine 093F:391 RainAtCounts093F
 * @run 71:D391
 * WHAT IT DOES: At one of eight counts starts a kind $9E drop with sound $18 and the row's speeds, and moves it.
 * HOW: X kept in zClimbStepBefore, the row in zBurstCount.
 * WAITS: no.
 * Entry: X the object. Exit: X kept (read back from zClimbStepBefore when a drop started); no caller reads more (it
 * ends an object's handler). Y at SoundCommand is passed as 0: it only pushes and pulls it back, and nothing reads
 * it after (Jeff, 2026-11-28).
 */
void RainAtCounts093F(uint8_t slot)
{
    uint8_t row, count, to, index;

    for (row = 0; row < 0x08; row++) {
        count = RD8(OBJ->piece_next[slot]);
        if (count == rd8((uint16_t)(RainAtCounts093FTimes + row))) {
            break;
        }
    }
    if (row == 0x08) {
        return;
    }
    WR8(ZP->climb_step_before, slot);
    WR8(ZP->burst_count, row);
    if (!find_slot(FindFreeSlotFrom30, &to, 0xD3A7)) {
        return;
    }
    start_at_place(0x9E, slot, to, 0xD3AE);
    sound(0x18, slot, 0, 0xD3B3);
    index = (uint8_t)(RD8(ZP->burst_count) << 1);
    WR8(OBJ->vx_hi[to], rd8((uint16_t)(RainAtCounts093FSpeeds + index)));
    WR8(OBJ->vy_hi[to], rd8((uint16_t)(RainAtCounts093FSpeeds + 1 + index)));
    move(to, 0xD3C7);
    (void)RD8(ZP->climb_step_before);
}

void abi_RainAtCounts093F(void)
{
    RainAtCounts093F(cpu.x);
}

/*
 * @routine 093F:3E3 DissolveThenBurst093F
 * @run 71:D3E3
 * WHAT IT DOES: Every other count of OBJ_WORK_D dissolves a strip of tiles by OBJ_WORK_L; at the end becomes kind $93 rising.
 * HOW: DissolveStrips093F.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void DissolveThenBurst093F(uint8_t slot)
{
    uint8_t step;

    if (DEC8(OBJ->piece_next[slot]) == 0) {
        WR8(OBJ->kind[slot], 0x93);
        WR8(OBJ->state[slot], 0);
        WR8(OBJ->vx_hi[slot], 0);
        WR8(OBJ->vx_lo[slot], 0);
        WR8(OBJ->vy_hi[slot], 0xFB);
        WR8(OBJ->vy_lo[slot], 0);
        WR8(OBJ->invuln_timer[slot], 0x16);
        return;
    }
    if ((RD8(OBJ->piece_next[slot]) & 0x01) != 0) {
        return;
    }
    step = (uint8_t)((RD8(OBJ->work_l[slot]) + 0x13) & 0x3F);
    WR8(OBJ->work_l[slot], step);
    CALL(0xD3FD, DissolveStrips093F(slot, step));
}

void abi_DissolveThenBurst093F(void)
{
    DissolveThenBurst093F(cpu.x);
}

/*
 * @routine 093F:41A DissolveStrips093F
 * @run 71:D41A
 * WHAT IT DOES: Makes the mask ($D429) and applies it to ten tile strips ($D454).
 * HOW: X the strip.
 * WAITS: no.
 * Entry: A the dissolve step (OBJ_WORK_L), X the object (pushed and pulled back). Exit: X kept;
 * DissolveThenBurst093F reads no register after it.
 */
void DissolveStrips093F(uint8_t slot, uint8_t step)
{
    uint8_t strip;

    push8(slot);
    CALL(0xD41E, MakeDissolveMask093F(step));
    for (strip = 0; strip < 0x0A; strip++) {
        CALL(0xD422, DissolveStripX093F(strip));
    }
    (void)pull8();
}

void abi_DissolveStrips093F(void)
{
    DissolveStrips093F(cpu.x, cpu.a);
}

/*
 * @routine 093F:429 MakeDissolveMask093F
 * @run 71:D429
 * WHAT IT DOES: From A: zTemp00 the line (high nibble), zTemp01-02 all bits but the low nibble's.
 * HOW: A shift loop and inversion.
 * WAITS: no.
 * Entry: A the step. Exit: DissolveStrips093F reads no register after it.
 */
void MakeDissolveMask093F(uint8_t step)
{
    bool carry;

    push8(step);
    WR8(ZP->temp00, (uint8_t)(step >> 4));
    step = pull8();
    WR8(ZP->temp03, (uint8_t)(step & 0x0F));
    WR8(ZP->temp01, 0x01);
    WR8(ZP->temp02, 0);
    while (RD8(ZP->temp03) != 0) {
        carry = ASL8(ZP->temp01);
        (void)ROL8(ZP->temp02, carry);
        DEC8(ZP->temp03);
    }
    WR8(ZP->temp01, (uint8_t)(RD8(ZP->temp01) ^ 0xFF));
    WR8(ZP->temp02, (uint8_t)(RD8(ZP->temp02) ^ 0xFF));
}

void abi_MakeDissolveMask093F(void)
{
    MakeDissolveMask093F(cpu.a);
}

/*
 * @routine 093F:454 DissolveStripX093F
 * @run 71:D454
 * WHAT IT DOES: Dissolves the strip at the VRAM address the table gives for X.
 * HOW: DissolveWords093F.
 * WAITS: no.
 * Entry: X the strip. Exit: X kept; DissolveStrips093F reads no other register after it.
 */
void DissolveStripX093F(uint8_t strip)
{
    uint8_t row = (uint8_t)(strip << 1);

    WR8(ZP->bios_c.lo, rd8((uint16_t)(DissolveStripX093FPlaces + row)));
    WR8(ZP->bios_c.hi, rd8((uint16_t)(DissolveStripX093FPlaces + 1 + row)));
    CALL(0xD464, DissolveWords093F());
}

void abi_DissolveStripX093F(void)
{
    DissolveStripX093F(cpu.x);
}

/*
 * @routine 093F:479 DissolveWords093F
 * @run 71:D479
 * WHAT IT DOES: Over $40 words from the address in zBiosCl-Ch, masks the words whose index low bits are zTemp00.
 * HOW: Reads and writes each word through the VDC.
 * WAITS: no.
 * Entry: zBiosCl-Ch the address, zTemp00-02 the mask. Exit: DissolveStripX093F reads no register after it. The Y it
 * pushes and pulls back is pushed as 0: nothing reads it between (Jeff, 2026-11-28).
 */
void DissolveWords093F(void)
{
    uint8_t index, word, low;

    push8(0);
    for (index = 0; index < 0x40; index++) {
        if ((index & 0x03) == RD8(ZP->temp00)) {
            CALL(0xD485, SelectVramWriteAddress());
            WR8(VDC->data_lo, RD8(ZP->bios_c.lo));
            WR8(VDC->data_hi, RD8(ZP->bios_c.hi));
            CALL(0xD492, SelectVramReadAddress());
            WR8(VDC->data_lo, RD8(ZP->bios_c.lo));
            WR8(VDC->data_hi, RD8(ZP->bios_c.hi));
            CALL(0xD49F, SelectVramData());
            word = RD8(VDC->data_lo);
            WR8(VDC->data_lo, (uint8_t)(word & RD8(ZP->temp01)));
            word = RD8(VDC->data_hi);
            WR8(VDC->data_hi, (uint8_t)(word & RD8(ZP->temp02)));
        }
        low = RD8(ZP->bios_c.lo);
        WR8(ZP->bios_c.lo, (uint8_t)(low + 0x01));
        WR8(ZP->bios_c.hi, (uint8_t)(RD8(ZP->bios_c.hi) + (low == 0xFF)));
    }
    (void)pull8();
}

void abi_DissolveWords093F(void)
{
    DissolveWords093F();
}

/*
 * @routine 093F:4C3 ThrownDagger093F
 * @run 71:D4C3
 * @stop D4DD
 * WHAT IT DOES: State 0 loads it with the facing's speed and $1B upward, and moves.
 * HOW: ApplyVelocity; later states at $D4DF.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ThrownDagger093F(uint8_t slot)
{
    uint8_t facing;

    if (RD8(OBJ->state[slot]) != 0) {
        FlyDagger093F(slot);
        return;
    }
    load_record(slot, 0xD4CB);
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(ThrownDagger093FSpeeds + facing)));
    WR8(OBJ->vy_hi[slot], 0x1B);
    move(slot, 0xD4DC);
}

void abi_ThrownDagger093F(void)
{
    ThrownDagger093F(cpu.x);
}

/*
 * @routine 093F:526 ByState093FD526
 * @run 71:D526
 * WHAT IT DOES: Goes to the state's handler.
 * HOW: A table of handlers at $D538.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void ByState093FD526(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ByState093FD526Handlers);
}

void abi_ByState093FD526(void)
{
    ByState093FD526(cpu.x);
}

/*
 * @routine 093F:53E HopFromFacing093F
 * @run 71:D53E
 * @stop D565
 * WHAT IT DOES: Substate 0 hops by the facing without loop flag bit 1; substate 1 falls ($D569).
 * HOW: A speed table.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void HopFromFacing093F(uint8_t slot)
{
    uint8_t row;

    if (RD8(OBJ->substate[slot]) != 0) {
        FallStep093F(slot);
        return;
    }
    row = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(HopFromFacing093FSpeeds + 1 + row)));
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(HopFromFacing093FSpeeds + row)));
    WR8(OBJ->vy_hi[slot], 0xFE);
    WR8(OBJ->loop_flags[slot], (uint8_t)(RD8(OBJ->loop_flags[slot]) & 0xFD));
    INC8(OBJ->substate[slot]);
}

void abi_HopFromFacing093F(void)
{
    HopFromFacing093F(cpu.x);
}

/*
 * @routine 093F:569 FallStep093F
 * @run 71:D569
 * WHAT IT DOES: Falls without the speed limit and moves.
 * HOW: ApplyGravityUnlimited and a tail jump.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FallStep093F(uint8_t slot)
{
    (void)gravity_unlimited(slot, 0xD56C);
    (void)ApplyVelocity(slot);
}

void abi_FallStep093F(void)
{
    FallStep093F(cpu.x);
}

/*
 * @routine 093F:5B9 ShieldOnHolder093F
 * @run 71:D5B9
 * WHAT IT DOES: State 0 loads it. Then, while the slot below holds kind $38, takes its place, facing, hit box setting and the frame's hit box; else cleared.
 * HOW: Reads of slot X-1.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ShieldOnHolder093F(uint8_t slot)
{
    uint8_t nz, index, row;
    bool carry;

    if (RD8(OBJ->state[slot]) == 0) {
        (void)LoadObjectRecord(slot, &nz, &carry);
        return;
    }
    if (RD8(OBJ->kind[slot - 1]) != 0x38) {               /* OBJ_KIND-1,X */
        ClearObject(slot);
        return;
    }
    copy_place_back((uint8_t)(slot - 1), slot, 0xD5D1);
    index = (uint8_t)(RD8(OBJ->frame[slot - 1]) - 0x01);
    if (index >= 0x22) {
        index = 0x22;
    }
    row = (uint8_t)(index << 2);
    WR8(OBJ->hitbox_dx[slot], rd8((uint16_t)(ShieldOnHolder093FBoxes + row)));
    WR8(OBJ->hitbox_dy[slot], rd8((uint16_t)(ShieldOnHolder093FBoxes + 1 + row)));
    WR8(OBJ->hitbox_half_w[slot], rd8((uint16_t)(ShieldOnHolder093FBoxes + 2 + row)));
    WR8(OBJ->hitbox_half_h[slot], rd8((uint16_t)(ShieldOnHolder093FBoxes + 3 + row)));
    WR8(OBJ->facing_left[slot], RD8(OBJ->facing_left[slot - 1]));
    WR8(OBJ->hitbox_on[slot], RD8(OBJ->hitbox_on[slot - 1]));
}

void abi_ShieldOnHolder093F(void)
{
    ShieldOnHolder093F(cpu.x);
}

/*
 * @routine 093F:745 ByState093FD745
 * @run 71:D745
 * WHAT IT DOES: Goes to the state's handler.
 * HOW: A table of handlers at $D757.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void ByState093FD745(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ByState093FD745Handlers);
}

void abi_ByState093FD745(void)
{
    ByState093FD745(cpu.x);
}

/*
 * @routine 093F:75F LoadThenWaitByArgument093F
 * @run 71:D75F
 * WHAT IT DOES: Loads the record and sets the wait ($D766).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LoadThenWaitByArgument093F(uint8_t slot)
{
    load_record(slot, 0xD762);
    CALL(0xD765, WaitByArgument093F(slot));
}

void abi_LoadThenWaitByArgument093F(void)
{
    LoadThenWaitByArgument093F(cpu.x);
}

/*
 * @routine 093F:766 WaitByArgument093F
 * @run 71:D766
 * WHAT IT DOES: The wait OBJ_START_ARG picks.
 * HOW: A table.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers read no register after it.
 */
void WaitByArgument093F(uint8_t slot)
{
    uint8_t arg = RD8(OBJ->start_arg[slot]);

    WR8(OBJ->piece_next[slot], rd8((uint16_t)(WaitByArgument093FWaits + arg)));
}

void abi_WaitByArgument093F(void)
{
    WaitByArgument093F(cpu.x);
}

/*
 * @routine 093F:778 WalkLeftOnLanding093F
 * @run 71:D778
 * WHAT IT DOES: On landing (height $0A) goes on walking left at -2.
 * HOW: StopOnLanding.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). The landing test's Y and C
 * (those the handler was entered with) are passed as 0 and false.
 */
void WalkLeftOnLanding093F(uint8_t slot)
{
    Mover m;

    CALL(0xD77D, m = StopOnLanding(0x0A, slot, 0, false));
    if ((m.hits & 0x01) == 0) {
        return;
    }
    INC8(OBJ->state[slot]);
    WR8(OBJ->vx_hi[slot], 0xFE);
}

void abi_WalkLeftOnLanding093F(void)
{
    WalkLeftOnLanding093F(cpu.x);
}

/*
 * @routine 093F:788 WalkAndPause093F
 * @run 71:D788
 * @stop D7D3
 * WHAT IT DOES: Steps the list OBJ_START_ARG picks and walks with the ground, turning at walls ($D810), off the ground to state 1; the wait over, state 3.
 * HOW: Frames $86-$87 do not move.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void WalkAndPause093F(uint8_t slot)
{
    uint8_t y, row, frame;
    FrameStep step;
    Mover m;

    row = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
    WR8(ZP->temp10, rd8((uint16_t)(WalkAndPause093FLists + row)));
    WR8(ZP->temp11, rd8((uint16_t)(WalkAndPause093FLists + 1 + row)));
    y = row;
    CALL(0xD79A, step = StepObjectFrames(slot, &y));
    if (step == FRAME_CHANGED) {
        frame = RD8(OBJ->frame[slot]);
        if (frame != 0x86 && frame != 0x87) {
            CALL(0xD7AC, m = MoveAndLand(0x0A, slot, y, frame >= 0x87));
            if ((m.hits & 0x02) != 0) {
                TurnBack093F(slot);
                return;
            }
            if ((m.hits & 0x01) == 0) {
                WR8(OBJ->vx_hi[slot], 0);
                WR8(OBJ->state[slot], 0x01);
                return;
            }
        }
    }
    if (RD8(OBJ->piece_next[slot]) == 0xFF) {
        return;
    }
    if (DEC8(OBJ->piece_next[slot]) != 0) {
        return;
    }
    CALL(0xD7CA, WaitByArgument093F(slot));
    WR8(OBJ->state[slot], 0x03);
    WR8(OBJ->substate[slot], 0);
}

void abi_WalkAndPause093F(void)
{
    WalkAndPause093F(cpu.x);
}

/*
 * @routine 093F:810 TurnBack093F
 * @run 71:D810
 * WHAT IT DOES: Turns the speed and facing about.
 * HOW: NegateVelocityX.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void TurnBack093F(uint8_t slot)
{
    negate_x(slot, 0xD813);
    WR8(OBJ->facing_left[slot], (uint8_t)(RD8(OBJ->facing_left[slot]) ^ 0x01));
}

void abi_TurnBack093F(void)
{
    TurnBack093F(cpu.x);
}

/*
 * @routine 093F:4DF FlyDagger093F
 * @run 71:D4DF
 * WHAT IT DOES: Steps the list at $D511 and takes the hit box the frame names; cleared at the list's end.
 * HOW: A box table by frame from $2B.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FlyDagger093F(uint8_t slot)
{
    uint8_t y = 0, row;

    if (step_list(slot, FlyDagger093FList, &y, 0xD4EA) == FRAME_LIST_ENDED) {
        ClearObject(slot);
        return;
    }
    row = (uint8_t)((uint8_t)(RD8(OBJ->frame[slot]) - 0x2B) << 2);
    WR8(OBJ->hitbox_dx[slot], rd8((uint16_t)(FlyDagger093FBoxes + row)));
    WR8(OBJ->hitbox_dy[slot], rd8((uint16_t)(FlyDagger093FBoxes + 1 + row)));
    WR8(OBJ->hitbox_half_w[slot], rd8((uint16_t)(FlyDagger093FBoxes + 2 + row)));
    WR8(OBJ->hitbox_half_h[slot], rd8((uint16_t)(FlyDagger093FBoxes + 3 + row)));
}

void abi_FlyDagger093F(void)
{
    FlyDagger093F(cpu.x);
}
