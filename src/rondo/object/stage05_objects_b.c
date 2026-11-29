/*
 * Stage 05's objects, runs B82F-C8EA.
 *
 * The Y and C a terrain probe or a landing test is entered with reach only the terrain lookup, and stage 05's lookup
 * (TerrainLookupD, object/terrain.c) reads neither: where they are the values a handler was entered with, they are
 * passed as 0 and false.
 */
#include "stage_obj_ops.h"
#include "object_lift_c.h"
#include "stage05_objects_b.h"
#include "calls_b.h"

enum {
    ItemMarkThenByState093CStates = 0xB853,     /* a handler per state */
    BySubstate093CBA73Substates = 0xBA85,       /* a handler per substate */
    TossObjectByCount093CKinds = 0xBB35,        /* kind by count */
    CountHitThenByState093CStates = 0xBE2A,     /* a handler per state */
    ScatterSix093CRows = 0xBE93,                /* four bytes per piece: OBJ_PIECE_NEXT, OBJ_PIECE_PLACE, VX high, VY high */
    BySubstate093CBF67Substates = 0xBF79,       /* a handler per substate */
    ChaseAndRise093DPulls = 0xC0BC,             /* X acceleration words by side */
    CountThenByState093D1BFStates = 0xC1D4,     /* a handler per state */
    ChecksThenByState093D251States = 0xC272,    /* a handler per state */
    BySubstate093DC420Substates = 0xC432,       /* a handler per substate */
    BySubstate093DC48DSubstates = 0xC49F,       /* a handler per substate */
    SlashAlongList093DSpeeds = 0xC50A,          /* VX high by OBJ_PIECE_PLACE */
    SlashAlongList093DList = 0xC50C,            /* a frame list */
    LandThenWait093DC595List = 0xC5BA,          /* a frame list */
    HopAtPlayer093DSpeeds = 0xC602,             /* VX words by side */
    ChecksThenByState093D7C7States = 0xC7E8,    /* a handler per state */
    FacePlayerInSomeStates093DFaced = 0xC80D,   /* whether each state faces the player */
    GrabWhenStruckOrIdle093EGrabs = 0xC842,     /* whether each state grabs */
    SetHitBoxByFrame093ERows = 0xCF4A,          /* row by frame from $59 */
    SetHitBoxByFrame093EBoxes = 0xCF61,         /* four bytes by row: X offset, Y offset, half width, half height */
};

/* JSR to a routine of this file or a typed callee. */
#define CALL(ret, call) do { jsr_push(ret); call; jsr_pop(); } while (0)

/* JSR StopOnLandingFrontColumn with a probe height of 6: true when it landed (its C). */
static bool land_front(uint8_t slot, uint8_t column, bool carry, uint16_t ret)
{
    Mover m;

    jsr_push(ret);
    m = StopOnLandingFrontColumn(0x06, slot, column, carry);
    jsr_pop();
    return (m.hits & 0x01) != 0;
}

/*
 * @routine 093C:02F ItemMarkThenByState093C
 * @run 70:B82F
 * WHAT IT DOES: Checks contact ($B85D), the flag ($B868) and the mark ($B882); touching it ends here, else clears slot 5, sets the
 * hit box offset and goes to the state's handler.
 * HOW: A table of handlers at $B853.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them; with the mark, X kept and no caller reads more (it ends an
 * object's handler).
 */
void ItemMarkThenByState093C(uint8_t slot)
{
    bool marked;

    CALL(0xB832, (void)ContactWithPlayerBox14By20(slot));
    CALL(0xB835, (void)EnterStateFourOnFlag(slot));
    CALL(0xB838, marked = TouchesPlayerMark(slot).flag);
    if (marked) {
        return;
    }
    CALL(0xB83E, ProbeFromBelow093C(slot));
    CALL(0xB841, (void)SetHitboxDxFromFrame(slot));
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ItemMarkThenByState093CStates);
}

void abi_ItemMarkThenByState093C(void)
{
    ItemMarkThenByState093C(cpu.x);
}

/*
 * @routine 093C:0B2 ProbeFromBelow093C
 * @run 70:B8B2
 * WHAT IT DOES: On the first screen past state 0: probes $10 times OBJ_START_ARG below, falling, and stops on ground there.
 * HOW: Y moved down for the probe and back.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; ItemMarkThenByState093C reads no register after it. The probe's Y (the one this
 * routine was entered with) is passed as 0; its C is the gravity's.
 */
void ProbeFromBelow093C(uint8_t slot)
{
    uint8_t place, offset;
    GravityResult g;
    Probe probe;

    if (RD8(OBJ->state[slot]) == 0) {
        return;
    }
    if (RD8(OBJ->y_hi[slot]) != 0) {
        return;
    }
    WR8(ZP->temp00, (uint8_t)(RD8(OBJ->start_arg[slot]) << 4));
    place = RD8(OBJ->y_lo[slot]);
    offset = RD8(ZP->temp00);
    WR8(OBJ->y_lo[slot], (uint8_t)(place + offset));
    WR8(OBJ->y_hi[slot], (uint8_t)(RD8(OBJ->y_hi[slot]) + (place + offset > 0xFF)));
    move_y(slot, 0xB8D9);
    CALL(0xB8DC, g = ApplyGravity(slot));
    WR8(ZP->sprite_flip_mask, 0x04);
    probe = probe_terrain(0x09, slot, 0, gravity_carry(g), 0xB8E5);
    if ((probe.answer & 0x01) != 0) {
        WR8(OBJ->vy_hi[slot], 0);
        WR8(OBJ->vy_lo[slot], 0);
    }
    WR8(ZP->temp00, (uint8_t)(RD8(OBJ->start_arg[slot]) << 4));
    place = RD8(OBJ->y_lo[slot]);
    offset = RD8(ZP->temp00);
    WR8(OBJ->y_lo[slot], (uint8_t)(place - offset));
    WR8(OBJ->y_hi[slot], (uint8_t)(RD8(OBJ->y_hi[slot]) - (place < offset)));
}

void abi_ProbeFromBelow093C(void)
{
    ProbeFromBelow093C(cpu.x);
}

/*
 * @routine 093C:273 BySubstate093CBA73
 * @run 70:BA73
 * WHAT IT DOES: Goes to the substate's handler.
 * HOW: A table of handlers at $BA85.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void BySubstate093CBA73(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, BySubstate093CBA73Substates);
}

void abi_BySubstate093CBA73(void)
{
    BySubstate093CBA73(cpu.x);
}

/*
 * @routine 093C:2F3 TossObjectByCount093C
 * @run 70:BAF3
 * WHAT IT DOES: In a free slot from $30 (none: $BB85) starts the kind the table gives for OBJ_RAIN_COUNT, thrown left at -8 or,
 * with OBJ_WORK_J, at -18 facing the other way; goes to the next substate.
 * HOW: The count and parent kept in the new object.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void TossObjectByCount093C(uint8_t slot)
{
    uint8_t to, count, kind;

    if (!find_slot(FindFreeSlotFrom30, &to, 0xBAF6)) {
        State1ByWorkJ093C(slot);
        return;
    }
    WR8(ZP->burst_count, to);
    count = RD8(OBJ->work_i[slot]);
    kind = rd8((uint16_t)(TossObjectByCount093CKinds + count));
    to = RD8(ZP->burst_count);
    start_at_place(kind, slot, to, 0xBB08);
    WR8(OBJ->work_d[to], RD8(OBJ->work_i[slot]));
    WR8(OBJ->facing_left[to], RD8(OBJ->facing_left[slot]));
    WR8(OBJ->work_f[to], slot);
    if (RD8(OBJ->work_j[slot]) == 0) {
        WR8(OBJ->vx_hi[to], 0xF8);
    } else {
        WR8(OBJ->vx_hi[to], 0xEE);
        WR8(OBJ->facing_left[to], (uint8_t)(RD8(OBJ->facing_left[to]) ^ 0x01));
    }
    INC8(OBJ->substate[slot]);
}

void abi_TossObjectByCount093C(void)
{
    TossObjectByCount093C(cpu.x);
}

/*
 * @routine 093C:385 State1ByWorkJ093C
 * @run 70:BB85
 * WHAT IT DOES: State 1 with frame 1, or 4 with OBJ_WORK_J.
 * HOW: Stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void State1ByWorkJ093C(uint8_t slot)
{
    WR8(OBJ->state[slot], 0x01);
    WR8(OBJ->frame[slot], 0x01);
    if (RD8(OBJ->work_j[slot]) != 0) {
        WR8(OBJ->frame[slot], 0x04);
    }
}

void abi_State1ByWorkJ093C(void)
{
    State1ByWorkJ093C(cpu.x);
}

/*
 * @routine 093C:4DF TableThenFollow093C
 * @run 70:BCDF
 * WHAT IT DOES: Dispatches by state ($BCE5) and follows the parent ($BC8F).
 * HOW: Two routines.
 * WAITS: no.
 * Entry: X the object. Exit: as FollowParentYAndLeave (a tail jump); no caller reads more (it ends an object's handler).
 */
void TableThenFollow093C(uint8_t slot)
{
    Jump jump;

    jsr_push(0xBCE2);
    jump = JumpByStateTable093C4E5(slot);
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_shim(jump.end, jump.target);
    jsr_pop();
    (void)FollowParentYAndLeave(slot);
}

void abi_TableThenFollow093C(void)
{
    TableThenFollow093C(cpu.x);
}

/*
 * @routine 093C:612 CountHitThenByState093C
 * @run 70:BE12
 * WHAT IT DOES: Counts OBJ_FALL_LO, bursts when hit ($BE38) and goes to the state's handler.
 * HOW: A table of handlers at $BE2A.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void CountHitThenByState093C(uint8_t slot)
{
    INC8(OBJ->work_h[slot]);
    CALL(0xBE18, BurstWhenHit093C(slot));
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, CountHitThenByState093CStates);
}

void abi_CountHitThenByState093C(void)
{
    CountHitThenByState093C(cpu.x);
}

/*
 * @routine 093C:638 BurstWhenHit093C
 * @run 70:BE38
 * WHAT IT DOES: A hit outside state 6 sounds $93, bursts ($BE5D) and goes to state 6 without a hit box.
 * HOW: A call and stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; CountHitThenByState093C reads no register after it. Y at SoundCommand is passed
 * as 0: it only pushes and pulls it back, and ScatterSix093C clears Y first (Jeff, 2026-11-28).
 */
void BurstWhenHit093C(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) == 0x06) {
        return;
    }
    if ((RD8(OBJ->hit_status[slot]) & 0x80) == 0) {
        return;
    }
    sound(0x93, slot, 0, 0xBE4B);
    CALL(0xBE4E, ScatterSix093C(slot));
    WR8(OBJ->hitbox_on[slot], 0);
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x06);
}

void abi_BurstWhenHit093C(void)
{
    BurstWhenHit093C(cpu.x);
}

/*
 * @routine 093C:65D ScatterSix093C
 * @run 70:BE5D
 * WHAT IT DOES: Starts up to six kind $2B pieces in free slots, each with the row's waits and speeds.
 * HOW: The row in zBurstCount, X kept in zClimbStepBefore.
 * WAITS: no.
 * Entry: X the object. Exit: X kept (read back from zClimbStepBefore after each piece); BurstWhenHit093C reads no
 * other register after it.
 */
void ScatterSix093C(uint8_t slot)
{
    uint8_t row, to, index;

    row = 0;
    do {
        WR8(ZP->burst_count, row);
        if (!find_slot(FindFreeSlotFrom30, &to, 0xBE63)) {
            return;
        }
        start_at_place(0x2B, slot, to, 0xBE6A);
        WR8(ZP->climb_step_before, slot);
        index = (uint8_t)(RD8(ZP->burst_count) << 2);
        WR8(OBJ->work_d[to], rd8((uint16_t)(ScatterSix093CRows + index)));
        WR8(OBJ->work_e[to], rd8((uint16_t)(ScatterSix093CRows + 1 + index)));
        WR8(OBJ->vx_hi[to], rd8((uint16_t)(ScatterSix093CRows + 2 + index)));
        WR8(OBJ->vy_hi[to], rd8((uint16_t)(ScatterSix093CRows + 3 + index)));
        slot = RD8(ZP->climb_step_before);
        row = (uint8_t)(RD8(ZP->burst_count) + 1);
    } while (row < 0x06);
}

void abi_ScatterSix093C(void)
{
    ScatterSix093C(cpu.x);
}

/*
 * @routine 093C:767 BySubstate093CBF67
 * @run 70:BF67
 * WHAT IT DOES: Goes to the substate's handler.
 * HOW: A table of handlers at $BF79.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void BySubstate093CBF67(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, BySubstate093CBF67Substates);
}

void abi_BySubstate093CBF67(void)
{
    BySubstate093CBF67(cpu.x);
}

/*
 * @routine 093C:781 SpringAway093C
 * @run 70:BF81
 * WHAT IT DOES: As SpringAway07DB with this stage's speeds ($BFAA) and halving ($C016).
 * HOW: PlayerDistanceSum, NegateVelocityX and Y.
 * WAITS: no.
 * Entry: X the object, C the carry PlayerDistanceSum starts from (kept through a far distance). Exit: X kept; no
 * caller reads more (it ends an object's handler).
 */
void SpringAway093C(uint8_t slot, bool carry)
{
    Sum sum;

    WR8(OBJ->work_k[slot], RD8(OBJ->facing_left[slot]));
    CALL(0xBF8A, sum = PlayerDistanceSum(slot, carry));
    WR8(OBJ->work_i[slot], (uint8_t)(sum.value & 0x0F));
    CALL(0xBF92, (void)PickSpeedAndTurnFromTableC(slot));
    negate_x(slot, 0xBF95);
    CALL(0xBF98, (void)NegateVelocityY(slot));
    CALL(0xBF9B, HalveVelocity093D(slot));
    WR8(OBJ->work_d[slot], 0x0C);
    restart_animation(slot);
    INC8(OBJ->substate[slot]);
}

void abi_SpringAway093C(void)
{
    SpringAway093C(cpu.x, (cpu.p & P_C) != 0);
}

/*
 * @routine 093D:016 HalveVelocity093D
 * @run 71:C016
 * WHAT IT DOES: Halves both speeds, keeping their signs.
 * HOW: ASL for the sign into carry, then ROR of the high and low bytes.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers read no register after it (the original leaves C the last bit out,
 * N and Z from VY low).
 */
void HalveVelocity093D(uint8_t slot)
{
    bool carry;

    carry = (RD8(OBJ->vx_hi[slot]) & 0x80) != 0;
    carry = ROR8(OBJ->vx_hi[slot], carry);
    (void)ROR8(OBJ->vx_lo[slot], carry);
    carry = (RD8(OBJ->vy_hi[slot]) & 0x80) != 0;
    carry = ROR8(OBJ->vy_hi[slot], carry);
    (void)ROR8(OBJ->vy_lo[slot], carry);
}

void abi_HalveVelocity093D(void)
{
    HalveVelocity093D(cpu.x);
}

/*
 * @routine 093D:055 ChaseAndRise093D
 * @run 71:C055
 * WHAT IT DOES: As ChaseAndRise07DB with this stage's clamp ($C0C0), pictures ($BEE9), throw ($C0E5) and sound ($C0F5).
 * HOW: Calls and 16-bit adds.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at SoundEveryFourthFrame is
 * passed as 0: it goes only to SoundCommand, which pushes and pulls it back (Jeff, 2026-11-28).
 */
void ChaseAndRise093D(uint8_t slot)
{
    uint8_t side, row, speed, pull, place;
    bool carry;

    move(slot, 0xC058);
    side = (uint8_t)(side_of_player(slot, 0xC05B) & 0x01);
    WR8(ZP->temp00, side);
    row = (uint8_t)(side << 1);
    speed = RD8(OBJ->vx_lo[slot]);
    pull = rd8((uint16_t)(ChaseAndRise093DPulls + row));
    WR8(OBJ->vx_lo[slot], (uint8_t)(speed + pull));
    carry = speed + pull > 0xFF;
    speed = RD8(OBJ->vx_hi[slot]);
    pull = rd8((uint16_t)(ChaseAndRise093DPulls + 1 + row));
    WR8(OBJ->vx_hi[slot], (uint8_t)(speed + pull + carry));
    CALL(0xC077, ClampSpeedXToTwo093D(slot));
    speed = RD8(OBJ->vy_lo[slot]);
    WR8(OBJ->vy_lo[slot], (uint8_t)(speed - 0x10));
    carry = speed < 0x10;
    speed = (uint8_t)(RD8(OBJ->vy_hi[slot]) - carry);
    WR8(OBJ->vy_hi[slot], speed);
    if ((speed & 0x80) == 0) {
        CALL(0xC08F, (void)StepFramesFacingPlayerC(slot, 0x04));
        speed = (uint8_t)(RD8(OBJ->vx_hi[slot]) >> 7);
        if ((speed ^ RD8(ZP->temp00)) != 0) {
            WR8(OBJ->frame[slot], 0x20);
        }
        return;
    }
    CALL(0xC0A3, ThrowUpward093D(slot));
    CALL(0xC0A8, (void)StepFramesFacingPlayerC(slot, 0x04));
    CALL(0xC0AB, (void)SoundEveryFourthFrame(slot, 0));
    if (RD8(OBJ->y_hi[slot]) != 0) {
        return;
    }
    place = RD8(OBJ->y_lo[slot]);
    if (place >= RD8(OBJ->work_j[slot])) {
        return;
    }
    INC8(OBJ->substate[slot]);
}

void abi_ChaseAndRise093D(void)
{
    ChaseAndRise093D(cpu.x);
}

/*
 * @routine 093D:0C0 ClampSpeedXToTwo093D
 * @run 71:C0C0
 * WHAT IT DOES: Keeps the X speed within -2 and 2.
 * HOW: Compares of the high byte.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; ChaseAndRise093D reads no register after it.
 */
void ClampSpeedXToTwo093D(uint8_t slot)
{
    if ((RD8(OBJ->vx_hi[slot]) & 0x80) != 0) {
        if (RD8(OBJ->vx_hi[slot]) >= 0xFE) {
            return;
        }
        WR8(OBJ->vx_hi[slot], 0xFE);
        WR8(OBJ->vx_lo[slot], 0);
        return;
    }
    if (RD8(OBJ->vx_hi[slot]) < 0x02) {
        return;
    }
    WR8(OBJ->vx_hi[slot], 0x02);
    WR8(OBJ->vx_lo[slot], 0);
}

void abi_ClampSpeedXToTwo093D(void)
{
    ClampSpeedXToTwo093D(cpu.x);
}

/*
 * @routine 093D:0E5 ThrowUpward093D
 * @run 71:C0E5
 * WHAT IT DOES: Unless already rising at -2 or less, rises at -3.
 * HOW: A compare of the Y speed.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; ChaseAndRise093D reads no register after it.
 */
void ThrowUpward093D(uint8_t slot)
{
    if (RD8(OBJ->vy_hi[slot]) >= 0xFE) {
        return;
    }
    WR8(OBJ->vy_hi[slot], 0xFD);
    WR8(OBJ->vy_lo[slot], 0);
}

void abi_ThrowUpward093D(void)
{
    ThrowUpward093D(cpu.x);
}

/*
 * @routine 093D:102 HoverNearTop093D
 * @run 71:C102
 * WHAT IT DOES: As HoverNearTop07DB with this stage's pictures, sound and halving.
 * HOW: HalveVelocity093D.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at SoundEveryFourthFrame is
 * passed as 0: it goes only to SoundCommand, which pushes and pulls it back (Jeff, 2026-11-28).
 */
void HoverNearTop093D(uint8_t slot)
{
    uint8_t speed;

    CALL(0xC107, (void)StepFramesFacingPlayerC(slot, 0x04));
    CALL(0xC10A, (void)SoundEveryFourthFrame(slot, 0));
    move(slot, 0xC10D);
    if (RD8(OBJ->y_hi[slot]) != 0) {
        return;
    }
    if (RD8(OBJ->y_lo[slot]) >= 0x10) {
        if ((RD8(OBJ->work_h[slot]) & 0x01) != 0) {
            return;
        }
        CALL(0xC123, HalveVelocity093D(slot));
        speed = RD8(OBJ->vy_hi[slot]);
        if ((speed | RD8(OBJ->vy_lo[slot])) != 0) {
            speed = RD8(OBJ->vy_hi[slot]);
            if ((speed & RD8(OBJ->vy_lo[slot])) != 0xFF) {
                return;
            }
        }
    }
    WR8(OBJ->state[slot], 0x05);
    WR8(OBJ->substate[slot], 0);
}

void abi_HoverNearTop093D(void)
{
    HoverNearTop093D(cpu.x);
}

/*
 * @routine 093D:1AF BecomeType9CAtListEnd093D
 * @run 71:C1AF
 * WHAT IT DOES: Steps list 8 ($BEE9) and becomes kind $9C when it ends.
 * HOW: StepFramesFacingPlayerC.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void BecomeType9CAtListEnd093D(uint8_t slot)
{
    ObjArm stepped;

    CALL(0xC1B4, stepped = StepFramesFacingPlayerC(slot, 0x08));
    if (stepped.step != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->kind[slot], 0x9C);
    WR8(OBJ->state[slot], 0);
}

void abi_BecomeType9CAtListEnd093D(void)
{
    BecomeType9CAtListEnd093D(cpu.x);
}

/*
 * @routine 093D:1BF CountThenByState093D1BF
 * @run 71:C1BF
 * WHAT IT DOES: Counts down to state 4 ($C1DE) and goes to the state's handler.
 * HOW: A table of handlers at $C1D4.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void CountThenByState093D1BF(uint8_t slot)
{
    CALL(0xC1C2, CountdownThenState4_093D(slot));
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, CountThenByState093D1BFStates);
}

void abi_CountThenByState093D1BF(void)
{
    CountThenByState093D1BF(cpu.x);
}

/*
 * @routine 093D:1DE CountdownThenState4_093D
 * @run 71:C1DE
 * WHAT IT DOES: Counts OBJ_PIECE_PLACE out and goes to state 4.
 * HOW: A countdown.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; CountThenByState093D1BF reads no register after it.
 */
void CountdownThenState4_093D(uint8_t slot)
{
    if (DEC8(OBJ->work_e[slot]) == 0) {
        WR8(OBJ->state[slot], 0x04);
    }
}

void abi_CountdownThenState4_093D(void)
{
    CountdownThenState4_093D(cpu.x);
}

/*
 * @routine 093D:1E9 LoadRecordStartAngle40_093D
 * @run 71:C1E9
 * WHAT IT DOES: Loads the record, moves, and starts the angle at $40.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LoadRecordStartAngle40_093D(uint8_t slot)
{
    load_record(slot, 0xC1EC);
    move(slot, 0xC1EF);
    WR8(OBJ->work_f[slot], 0x40);
}

void abi_LoadRecordStartAngle40_093D(void)
{
    LoadRecordStartAngle40_093D(cpu.x);
}

/*
 * @routine 093D:1FE OrbitStepBack093D
 * @run 71:C1FE
 * WHAT IT DOES: Moves along the angle at speed 1 and turns it back by 4; at $E0 starts again at $40 and goes on.
 * HOW: SetVelocityFromAngle and ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void OrbitStepBack093D(uint8_t slot)
{
    uint8_t angle;

    WR8(ZP->temp00, 0);
    WR8(ZP->temp01, 0x01);
    velocity_from(RD8(OBJ->work_f[slot]), slot, 0xC20A);
    move(slot, 0xC20D);
    angle = (uint8_t)(RD8(OBJ->work_f[slot]) - 0x04);
    WR8(OBJ->work_f[slot], angle);
    if (angle == 0xE0) {
        WR8(OBJ->work_f[slot], 0x40);
        INC8(OBJ->state[slot]);
    }
}

void abi_OrbitStepBack093D(void)
{
    OrbitStepBack093D(cpu.x);
}

/*
 * @routine 093D:223 OrbitStepForward093D
 * @run 71:C223
 * WHAT IT DOES: Moves along the angle at speed 1 and turns it on by 4; at $A0 starts again at $40 and goes back.
 * HOW: SetVelocityFromAngle and ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void OrbitStepForward093D(uint8_t slot)
{
    uint8_t angle;

    WR8(ZP->temp00, 0);
    WR8(ZP->temp01, 0x01);
    velocity_from(RD8(OBJ->work_f[slot]), slot, 0xC22F);
    move(slot, 0xC232);
    angle = (uint8_t)(RD8(OBJ->work_f[slot]) + 0x04);
    WR8(OBJ->work_f[slot], angle);
    if (angle == 0xA0) {
        WR8(OBJ->work_f[slot], 0x40);
        DEC8(OBJ->state[slot]);
    }
}

void abi_OrbitStepForward093D(void)
{
    OrbitStepForward093D(cpu.x);
}

/*
 * @routine 093D:251 ChecksThenByState093D251
 * @run 71:C251
 * WHAT IT DOES: Counts, faces the player in some states, takes damage ($C29B), the flag ($C2B7) and the hit box ($C2D7), then goes
 * to the state's handler.
 * HOW: A table of handlers at $C272.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void ChecksThenByState093D251(uint8_t slot)
{
    INC8(OBJ->work_h[slot]);
    CALL(0xC257, (void)FaceThePlayerInSomeStates(slot));
    CALL(0xC25A, DamageToState6_093D(slot));
    CALL(0xC25D, (void)EnterState7OnFlagOrYSignChange(slot));
    CALL(0xC260, (void)SetHitboxFromFrameRowsIndirect(slot));
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ChecksThenByState093D251States);
}

void abi_ChecksThenByState093D251(void)
{
    ChecksThenByState093D251(cpu.x);
}

/*
 * @routine 093D:29B DamageToState6_093D
 * @run 71:C29B
 * WHAT IT DOES: With OBJ_RAIN_COUNT set and under state 6, damage that leaves zTemp00 goes to state 6.
 * HOW: HitDamage0939.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; ChecksThenByState093D251 reads no register after it.
 */
void DamageToState6_093D(uint8_t slot)
{
    if (RD8(OBJ->work_i[slot]) == 0) {
        return;
    }
    if (RD8(OBJ->state[slot]) >= 0x06) {
        return;
    }
    CALL(0xC2AA, (void)HitDamage0939(slot));
    if (RD8(ZP->temp00) == 0) {
        return;
    }
    WR8(OBJ->state[slot], 0x06);
    WR8(OBJ->substate[slot], 0);
}

void abi_DamageToState6_093D(void)
{
    DamageToState6_093D(cpu.x);
}

/*
 * @routine 093D:316 NextStateOnFrontLanding093D
 * @run 71:C316
 * WHAT IT DOES: Goes to the next state on landing at the front column, height 6.
 * HOW: StopOnLandingFrontColumn.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). The landing test's Y and C
 * (those the handler was entered with) are passed as 0 and false.
 */
void NextStateOnFrontLanding093D(uint8_t slot)
{
    if (land_front(slot, 0, false, 0xC31B)) {
        INC8(OBJ->state[slot]);
    }
}

void abi_NextStateOnFrontLanding093D(void)
{
    NextStateOnFrontLanding093D(cpu.x);
}

/*
 * @routine 093D:321 WalkNearOrAttack093D
 * @run 71:C321
 * WHAT IT DOES: Walks ($C33A with Y 0), keeps the facing, goes to state 3 within $4C and checks the ground ($C3B3).
 * HOW: DistanceXToPlayer.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). It goes on to
 * CheckGroundAhead093D.
 */
void WalkNearOrAttack093D(uint8_t slot)
{
    CALL(0xC325, (void)WalkWhileFrameChangesB(slot, 0x00));
    WR8(OBJ->work_e[slot], RD8(OBJ->facing_left[slot]));
    if (distance_x(slot, 0xC32E).distance < 0x4C) {
        WR8(OBJ->state[slot], 0x03);
    }
    CheckGroundAhead093D(slot);
}

void abi_WalkNearOrAttack093D(void)
{
    WalkNearOrAttack093D(cpu.x);
}

/*
 * @routine 093D:36E MoveTurningAtWalls093D
 * @run 71:C36E
 * WHAT IT DOES: Moves sideways; with no floor ahead (probe 1) or a wall ahead (probe 2), turns back and moves. Carry clear when
 * it turned, set when not.
 * HOW: ApplyVelocityX and two ProbeTerrain with SpriteFlipMask 6.
 * WAITS: no.
 * Entry: X the object, Y the first probe's column. Exit: true (C set) when it went on, false (C clear) when it turned;
 * X kept.
 */
bool MoveTurningAtWalls093D(uint8_t slot, uint8_t column)
{
    AxisMove moved;
    uint8_t speed, side, hits;

    CALL(0xC371, moved = ApplyVelocityX(slot));
    WR8(ZP->sprite_flip_mask, 0x06);
    (void)probe_terrain(0x01, slot, column, move_carry(moved), 0xC37A);
    speed = RD8(OBJ->vx_hi[slot]);
    side = (uint8_t)((speed >> 7) ^ 0x01);
    if ((RD8(LEVEL->tile_hit[side + 1]) & 0x01) != 0) {
        WR8(ZP->sprite_flip_mask, 0x06);
        (void)probe_terrain(0x02, slot, side, (speed & 0x40) != 0, 0xC394);   /* C: bit 6, from the second ROL */
        side = (uint8_t)(((RD8(OBJ->vx_hi[slot]) >> 7) ^ 0x01) << 1);
        hits = RD8(LEVEL->tile_hit[side]);
        hits = (uint8_t)(hits | RD8(LEVEL->tile_hit[side + 1]));
        if ((hits & 0x02) == 0) {
            return true;
        }
    }
    negate_x(slot, 0xC3AE);
    move_x(slot, 0xC3B1);
    return false;
}

void abi_MoveTurningAtWalls093D(void)
{
    abi_flag(P_C, MoveTurningAtWalls093D(cpu.x, cpu.y));
}

/*
 * @routine 093D:3B3 CheckGroundAhead093D
 * @run 71:C3B3
 * WHAT IT DOES: Without solid ground below, or with a wall ahead on its side, goes to state 4; otherwise counts OBJ_WORK_D down
 * to state 5.
 * HOW: Two ProbeTerrain with SpriteFlipMask 6.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). The first probe's Y and C
 * (those this routine was entered with) are passed as 0 and false; the second takes the first's.
 */
void CheckGroundAhead093D(uint8_t slot)
{
    Probe probe;
    uint8_t hits, row;

    WR8(ZP->sprite_flip_mask, 0x06);
    probe = probe_terrain(0x09, slot, 0, false, 0xC3BC);
    hits = RD8(LEVEL->tile_hit[0]);
    hits = (uint8_t)(hits & RD8(LEVEL->tile_hit[1]));
    hits = (uint8_t)(hits & RD8(LEVEL->tile_hit[2]));
    if ((hits & 0x01) != 0) {
        WR8(ZP->sprite_flip_mask, 0x06);
        (void)probe_terrain(0x22, slot, probe.column, probe_carry_out(probe, false), 0xC3D2);
        row = (uint8_t)(RD8(OBJ->work_e[slot]) << 1);
        hits = RD8(LEVEL->tile_hit[row]);
        hits = (uint8_t)(hits | RD8(LEVEL->tile_hit[row + 1]));
        if ((hits & 0x02) == 0) {
            if (DEC8(OBJ->work_d[slot]) != 0) {
                return;
            }
            restart_animation(slot);
            WR8(OBJ->state[slot], 0x05);
            WR8(OBJ->substate[slot], 0);
            return;
        }
    }
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x04);
    WR8(OBJ->substate[slot], 0);
}

void abi_CheckGroundAhead093D(void)
{
    CheckGroundAhead093D(cpu.x);
}

/*
 * @routine 093D:404 WalkFarOrRetreat093D
 * @run 71:C404
 * WHAT IT DOES: Walks ($C33A with Y 2), keeps the facing reversed, goes to state 2 from $6C away and checks the ground.
 * HOW: DistanceXToPlayer.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). It goes on to
 * CheckGroundAhead093D.
 */
void WalkFarOrRetreat093D(uint8_t slot)
{
    CALL(0xC409, (void)WalkWhileFrameChangesB(slot, 0x02));
    WR8(OBJ->work_e[slot], (uint8_t)(RD8(OBJ->facing_left[slot]) ^ 0x01));
    if (distance_x(slot, 0xC414).distance >= 0x6C) {
        WR8(OBJ->state[slot], 0x02);
    }
    CheckGroundAhead093D(slot);
}

void abi_WalkFarOrRetreat093D(void)
{
    WalkFarOrRetreat093D(cpu.x);
}

/*
 * @routine 093D:420 BySubstate093DC420
 * @run 71:C420
 * WHAT IT DOES: Goes to the substate's handler.
 * HOW: A table of handlers at $C432.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void BySubstate093DC420(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, BySubstate093DC420Substates);
}

void abi_BySubstate093DC420(void)
{
    BySubstate093DC420(cpu.x);
}

/*
 * @routine 093D:467 LandThenFrame39_093D
 * @run 71:C467
 * WHAT IT DOES: On landing at the front column: frame $39, a wait of $C, next substate.
 * HOW: StopOnLandingFrontColumn.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). The landing test's Y and C
 * (those the handler was entered with) are passed as 0 and false.
 */
void LandThenFrame39_093D(uint8_t slot)
{
    if (!land_front(slot, 0, false, 0xC46C)) {
        return;
    }
    WR8(OBJ->work_g[slot], 0x0C);
    WR8(OBJ->frame[slot], 0x39);
    INC8(OBJ->substate[slot]);
}

void abi_LandThenFrame39_093D(void)
{
    LandThenFrame39_093D(cpu.x);
}

/*
 * @routine 093D:47C CountThenState2_093D
 * @run 71:C47C
 * WHAT IT DOES: Counts OBJ_SWOOP_SPEED_HI out and goes to state 2 from its start.
 * HOW: A countdown.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CountThenState2_093D(uint8_t slot)
{
    if (DEC8(OBJ->work_g[slot]) != 0) {
        return;
    }
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x02);
}

void abi_CountThenState2_093D(void)
{
    CountThenState2_093D(cpu.x);
}

/*
 * @routine 093D:48D BySubstate093DC48D
 * @run 71:C48D
 * WHAT IT DOES: Goes to the substate's handler.
 * HOW: A table of handlers at $C49F.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void BySubstate093DC48D(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, BySubstate093DC48DSubstates);
}

void abi_BySubstate093DC48D(void)
{
    BySubstate093DC48D(cpu.x);
}

/*
 * @routine 093D:4D2 SlashAlongList093D
 * @run 71:C4D2
 * @stop C50A
 * WHAT IT DOES: Steps the list at $C50C; at its end sets OBJ_RAIN_COUNT and goes to state 3. On a new frame, frame $2B sounds
 * $46; moves at the frame's speed and, unless it turned back, throws ($C51F).
 * HOW: MoveTurningAtWalls093D.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at SoundCommand is passed
 * as 0: it only pushes and pulls it back, and the LDY that follows sets Y (Jeff, 2026-11-28).
 */
void SlashAlongList093D(uint8_t slot)
{
    uint8_t y = 0, row;
    FrameStep step;
    bool went_on;

    WR8(OBJ->work_i[slot], 0);
    step = step_list_high_first(slot, SlashAlongList093DList, &y, 0xC4E0);
    if (step == FRAME_LIST_ENDED) {
        WR8(OBJ->work_i[slot], 0x01);
        WR8(OBJ->state[slot], 0x03);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->frame[slot]) == 0x2B) {
        sound(0x46, slot, 0, 0xC4F0);
    }
    row = RD8(OBJ->work_e[slot]);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(SlashAlongList093DSpeeds + row)));
    CALL(0xC4FC, went_on = MoveTurningAtWalls093D(slot, row));
    if (went_on) {
        (void)SpawnShotFromFrame(slot);
    }
}

void abi_SlashAlongList093D(void)
{
    SlashAlongList093D(cpu.x);
}

/*
 * @routine 093D:595 LandThenWait093DC595
 * @run 71:C595
 * WHAT IT DOES: Steps the list at $C5BA; on landing: sound 2, a wait of $18, frame $39, next substate.
 * HOW: StopOnLandingFrontColumn.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at SoundCommand is passed
 * as 0: it only pushes and pulls it back, and nothing reads it after (Jeff, 2026-11-28).
 */
void LandThenWait093DC595(uint8_t slot)
{
    uint8_t y = 0;
    FrameStep step;

    step = step_list_high_first(slot, LandThenWait093DC595List, &y, 0xC5A0);
    if (!land_front(slot, y, step == FRAME_CHANGED, 0xC5A5)) {
        return;
    }
    sound(0x02, slot, 0, 0xC5AC);
    WR8(OBJ->work_g[slot], 0x18);
    WR8(OBJ->frame[slot], 0x39);
    INC8(OBJ->substate[slot]);
}

void abi_LandThenWait093DC595(void)
{
    LandThenWait093DC595(cpu.x);
}

/*
 * @routine 093D:5D4 HopAtPlayer093D
 * @run 71:C5D4
 * @stop C602
 * WHAT IT DOES: Substate 0 hops toward the player with frame $36; later lands ($C606).
 * HOW: Speeds by side.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void HopAtPlayer093D(uint8_t slot)
{
    uint8_t row;

    if (RD8(OBJ->substate[slot]) != 0) {
        LandThenState3_093D(slot);
        return;
    }
    row = (uint8_t)((side_of_player(slot, 0xC5DC) & 0x01) << 1);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(HopAtPlayer093DSpeeds + 1 + row)));
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(HopAtPlayer093DSpeeds + row)));
    WR8(OBJ->vy_hi[slot], 0xFD);
    WR8(OBJ->vy_lo[slot], 0x80);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->frame[slot], 0x36);
    INC8(OBJ->substate[slot]);
}

void abi_HopAtPlayer093D(void)
{
    HopAtPlayer093D(cpu.x);
}

/*
 * @routine 093D:606 LandThenState3_093D
 * @run 71:C606
 * WHAT IT DOES: On landing at the front column, state 3 from its start.
 * HOW: StopOnLandingFrontColumn.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). The landing test's Y and C
 * (those the handler was entered with) are passed as 0 and false.
 */
void LandThenState3_093D(uint8_t slot)
{
    if (!land_front(slot, 0, false, 0xC60B)) {
        return;
    }
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x03);
}

void abi_LandThenState3_093D(void)
{
    LandThenState3_093D(cpu.x);
}

/*
 * @routine 093D:7C7 ChecksThenByState093D7C7
 * @run 71:C7C7
 * WHAT IT DOES: Counts, faces the player in some states, runs three checks and goes to the state's handler.
 * HOW: A table of handlers at $C7E8.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void ChecksThenByState093D7C7(uint8_t slot)
{
    INC8(OBJ->work_d[slot]);
    CALL(0xC7CD, FacePlayerInSomeStates093D(slot));
    CALL(0xC7D0, GrabWhenStruckOrIdle093E(slot));
    CALL(0xC7D3, State9WhenHit093E(slot));
    CALL(0xC7D6, SetHitBoxByFrame093E(slot));
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ChecksThenByState093D7C7States);
}

void abi_ChecksThenByState093D7C7(void)
{
    ChecksThenByState093D7C7(cpu.x);
}

/*
 * @routine 093D:7FC FacePlayerInSomeStates093D
 * @run 71:C7FC
 * WHAT IT DOES: Faces the player in the states the table at $C80D marks.
 * HOW: SideOfPlayer.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; ChecksThenByState093D7C7 reads no register after it.
 */
void FacePlayerInSomeStates093D(uint8_t slot)
{
    uint8_t state = RD8(OBJ->state[slot]);

    if (rd8((uint16_t)(FacePlayerInSomeStates093DFaced + state)) == 0) {
        return;
    }
    WR8(OBJ->facing_left[slot], (uint8_t)(side_of_player(slot, 0xC807) & 0x01));
}

void abi_FacePlayerInSomeStates093D(void)
{
    FacePlayerInSomeStates093D(cpu.x);
}

/*
 * @routine 093D:1F5 CountdownNextState093D
 * @run 71:C1F5
 * WHAT IT DOES: Counts OBJ_PIECE_NEXT out and goes on.
 * HOW: A countdown.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CountdownNextState093D(uint8_t slot)
{
    if (DEC8(OBJ->work_d[slot]) == 0) {
        INC8(OBJ->state[slot]);
    }
}

void abi_CountdownNextState093D(void)
{
    CountdownNextState093D(cpu.x);
}

/*
 * @routine 093D:248 ChangeToType9B_093D
 * @run 71:C248
 * WHAT IT DOES: Becomes kind $9B.
 * HOW: Stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ChangeToType9B_093D(uint8_t slot)
{
    WR8(OBJ->kind[slot], 0x9B);
    WR8(OBJ->state[slot], 0);
}

void abi_ChangeToType9B_093D(void)
{
    ChangeToType9B_093D(cpu.x);
}

/*
 * @routine 093E:017 GrabWhenStruckOrIdle093E
 * @run 71:C817
 * WHAT IT DOES: With five hits, or in a state the table at $C842 marks on the first screen: once an object to grab is near
 * ($C84C), goes to state 8.
 * HOW: FindNearby093E.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; ChecksThenByState093D7C7 reads no register after it.
 */
void GrabWhenStruckOrIdle093E(uint8_t slot)
{
    uint8_t state, place;
    bool found;

    if (RD8(OBJ->hit_taken[slot]) < 0x05) {
        state = RD8(OBJ->state[slot]);
        if (rd8((uint16_t)(GrabWhenStruckOrIdle093EGrabs + state)) == 0) {
            return;
        }
        place = RD8(OBJ->x_hi[slot]);
        if ((place | RD8(OBJ->y_hi[slot])) != 0) {
            return;
        }
    }
    CALL(0xC831, found = FindNearby093E(slot));
    if (!found) {
        return;
    }
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x08);
    WR8(OBJ->substate[slot], 0);
}

void abi_GrabWhenStruckOrIdle093E(void)
{
    GrabWhenStruckOrIdle093E(cpu.x);
}

/*
 * @routine 093E:04C FindNearby093E
 * @run 71:C84C
 * WHAT IT DOES: Looks for an on-screen object in slots 1-15 within $3C across (from its hit box centre) and $30 down; keeps its
 * slot in OBJ_WORK_L and returns carry set, else clear.
 * HOW: A walk of the slots with absolute differences.
 * WAITS: no.
 * Entry: X the object. Exit: true (C set) when found; X kept.
 */
bool FindNearby093E(uint8_t slot)
{
    uint8_t other, place, mine, offset, distance;

    for (other = 0x01; other < 0x10; other++) {
        if (RD8(OBJ->kind[other]) == 0) {
            continue;
        }
        place = RD8(OBJ->x_hi[other]);
        if ((place | RD8(OBJ->y_hi[other])) != 0) {
            continue;
        }
        WR8(ZP->temp00, RD8(OBJ->hitbox_dx[other]));
        if (RD8(OBJ->facing_left[other]) != 0) {
            offset = RD8(ZP->temp00);
            WR8(ZP->temp00, (uint8_t)((offset ^ 0xFF) + 1));
        }
        place = RD8(OBJ->x_lo[other]);
        place = (uint8_t)(place + RD8(ZP->temp00));
        mine = RD8(OBJ->x_lo[slot]);
        distance = (uint8_t)(place - mine);
        if (place < mine) {
            distance = (uint8_t)((distance ^ 0xFF) + 1);
        }
        if (distance >= 0x3C) {
            continue;
        }
        place = RD8(OBJ->y_lo[other]);
        mine = RD8(OBJ->y_lo[slot]);
        distance = (uint8_t)(place - mine);
        if (place < mine) {
            distance = (uint8_t)((distance ^ 0xFF) + 1);
        }
        if (distance >= 0x30) {
            continue;
        }
        WR8(OBJ->work_l[slot], other);
        return true;
    }
    return false;
}

void abi_FindNearby093E(void)
{
    abi_flag(P_C, FindNearby093E(cpu.x));
}

/*
 * @routine 093E:09C State9WhenHit093E
 * @run 71:C89C
 * WHAT IT DOES: Under state 9, a hit goes to state 9 without a hit box.
 * HOW: Two tests.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; ChecksThenByState093D7C7 reads no register after it.
 */
void State9WhenHit093E(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) >= 0x09) {
        return;
    }
    if ((RD8(OBJ->hit_status[slot]) & 0x80) == 0) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0);
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x09);
    WR8(OBJ->substate[slot], 0);
}

void abi_State9WhenHit093E(void)
{
    State9WhenHit093E(cpu.x);
}

/*
 * @routine 093E:0BC SetHitBoxByFrame093E
 * @run 71:C8BC
 * WHAT IT DOES: From frame $59 the hit box the frame's row names (offsets and half size); below it no size.
 * HOW: A row index table.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; ChecksThenByState093D7C7 reads no register after it.
 */
void SetHitBoxByFrame093E(uint8_t slot)
{
    uint8_t frame, row;

    frame = RD8(OBJ->frame[slot]);
    if (frame < 0x59) {
        WR8(OBJ->hitbox_half_w[slot], 0);
        WR8(OBJ->hitbox_half_h[slot], 0);
        return;
    }
    row = (uint8_t)(rd8((uint16_t)(SetHitBoxByFrame093ERows + (uint8_t)(frame - 0x59))) << 2);
    WR8(OBJ->hitbox_dx[slot], rd8((uint16_t)(SetHitBoxByFrame093EBoxes + row)));
    WR8(OBJ->hitbox_dy[slot], rd8((uint16_t)(SetHitBoxByFrame093EBoxes + 1 + row)));
    WR8(OBJ->hitbox_half_w[slot], rd8((uint16_t)(SetHitBoxByFrame093EBoxes + 2 + row)));
    WR8(OBJ->hitbox_half_h[slot], rd8((uint16_t)(SetHitBoxByFrame093EBoxes + 3 + row)));
}

void abi_SetHitBoxByFrame093E(void)
{
    SetHitBoxByFrame093E(cpu.x);
}
