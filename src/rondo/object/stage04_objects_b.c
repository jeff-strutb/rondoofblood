/*
 * Stage 04's objects, runs B4A4-BE45.
 */
#include "stage_obj_ops.h"
#include "object_lift_c.h"
#include "stage_enemies_l7.h"
#include "stage04_objects_a.h"
#include "stage04_objects_b.h"
#include "calls_b.h"

enum {
    BySubstate07DAB4A4Substates = 0xB4B6,
    ChaseAndRise07DAPulls = 0xB5F9,             /* X acceleration words by side */
    CountThenByState07DB6FCStates = 0xB711,
    FlagThenByState07DB78EStates = 0xB7A3,
    BySubstate07DAB90BSubstates = 0xB91D,
    StartHopAtListEnd07DASpeeds = 0xB948,       /* VX high by direction */
    ThrowFromHandAndMove07DASpeeds = 0xBFCC,    /* VX high and VY high by frame from 1 */
    FacePlayerInSomeStates07DAFaced = 0xBAF4,   /* whether each state faces the player */
    ByState07DABB44States = 0xBB56,
    StepAndWalk07DASpeeds = 0xBBD4,             /* VX words by direction */
    StepAndWalk07DAList = 0xBBD8,               /* a frame list */
    AttackWhenWaitOver07DAWaits = 0xBC16,       /* eight waits per number */
    BySubstate07DABC4BSubstates = 0xBC5D,
    ChooseNextMove07DAMoves = 0xBCA5,           /* sixteen substates per number */
    ThrowAlongList07DB4D5List = 0xBCF7,
    ThrowAlongList07DB528List = 0xBD3B,
    ThrowAlongList07DB546List = 0xBD59,
    DashAlongList07DAList = 0xBD98,
    DashAlongList07DASpeeds = 0xBDB1,           /* VX words by facing */
    BurningDebris07DABounces = 0xBDF5,          /* VY words by bounce */
    BurningDebris07DAList = 0xBE03,
    SparkByCount07DATimes = 0xBE46,             /* eight counts */
    SparkByCount07DASpeeds = 0xBE4E,            /* VX high and VY high by row */
};

/* JSR to a routine of this file. */
#define CALL(ret, call) do { jsr_push(ret); call; jsr_pop(); } while (0)

static bool stop_on_landing_at(uint8_t height, uint8_t slot, uint8_t y, bool carry, uint16_t ret)
{
    Mover m;

    CALL(ret, m = StopOnLanding(height, slot, y, carry));
    return (m.hits & 0x01) != 0;
}

/* A speed word halved, its sign kept: ASL of the high byte into C, ROR of the high byte, ROR of the low. */
static void halve(uint16_t hi_column, uint16_t lo_column, uint8_t slot)
{
    bool carry = (RD8_IDX(hi_column, slot) & 0x80) != 0;
    uint8_t v;

    v = RD8_IDX(hi_column, slot);
    WR8_IDX(hi_column, slot, (uint8_t)((v >> 1) | (carry ? 0x80 : 0)));
    carry = (v & 0x01) != 0;
    v = RD8_IDX(lo_column, slot);
    WR8_IDX(lo_column, slot, (uint8_t)((v >> 1) | (carry ? 0x80 : 0)));
}

/*
 * @routine 07DB:4A4 BySubstate07DAB4A4
 * @run 70:B4A4
 * WHAT IT DOES: Goes to the substate's handler.
 * HOW: A table of handlers at $B4B6.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void BySubstate07DAB4A4(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, BySubstate07DAB4A4Substates);
}

void abi_BySubstate07DAB4A4(void)
{
    BySubstate07DAB4A4(cpu.x);
}

/*
 * @routine 07DB:4BE SpringAway07DB
 * @run 70:B4BE
 * WHAT IT DOES: Keeps the facing, picks a count from the distance to the player and a speed ($B4E7), turns both speeds back,
 * halves them ($B553), waits $0C and goes to the next substate.
 * HOW: PlayerDistanceSum, NegateVelocityX and Y.
 * WAITS: no.
 * Entry: X the object, C as the dispatch left it (PlayerDistanceSum's carry in). Exit: X kept; no caller reads more
 * (it ends an object's handler).
 */
void SpringAway07DB(uint8_t slot, bool carry)
{
    Sum sum;

    WR8(OBJ->work_k[slot], RD8(OBJ->facing_left[slot]));
    CALL(0xB4C7, sum = PlayerDistanceSum(slot, carry));
    WR8(OBJ->work_i[slot], (uint8_t)(sum.value & 0x0F));
    CALL(0xB4CF, (void)PickSpeedAndTurnFromTableB(slot));
    negate_x(slot, 0xB4D2);
    CALL(0xB4D5, (void)NegateVelocityY(slot));
    CALL(0xB4D8, HalveVelocity07DB(slot));
    WR8(OBJ->work_d[slot], 0x0C);
    restart_animation(slot);
    INC8(OBJ->substate[slot]);
}

void abi_SpringAway07DB(void)
{
    SpringAway07DB(cpu.x, (cpu.p & P_C) != 0);
}

/*
 * @routine 07DB:553 HalveVelocity07DB
 * @run 70:B553
 * WHAT IT DOES: Halves both speeds, keeping their signs.
 * HOW: ASL for the sign into carry, then ROR of the high and low bytes.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers read no register after it.
 */
void HalveVelocity07DB(uint8_t slot)
{
    halve(COL(OBJ->vx_hi), COL(OBJ->vx_lo), slot);
    halve(COL(OBJ->vy_hi), COL(OBJ->vy_lo), slot);
}

void abi_HalveVelocity07DB(void)
{
    HalveVelocity07DB(cpu.x);
}

/*
 * @routine 07DB:592 ChaseAndRise07DB
 * @run 70:B592
 * WHAT IT DOES: Moves, accelerates toward the player (clamped to 2), and rises faster. While moving down, steps the list and
 * shows frame $4A when moving toward the player; once moving up, throws upward and sounds, and at the height in
 * OBJ_WORK_J goes to the next substate.
 * HOW: Calls and 16-bit adds.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ChaseAndRise07DB(uint8_t slot)
{
    ObjArm frames;
    uint8_t side, row, lo, add;
    bool carry;

    move(slot, 0xB595);
    side = (uint8_t)(side_of_player(slot, 0xB598) & 0x01);
    WR8(ZP->temp00, side);
    row = (uint8_t)(side << 1);
    lo = RD8(OBJ->vx_lo[slot]);
    add = rd8((uint16_t)(ChaseAndRise07DAPulls + row));
    carry = lo + add > 0xFF;
    WR8(OBJ->vx_lo[slot], (uint8_t)(lo + add));
    lo = RD8(OBJ->vx_hi[slot]);
    WR8(OBJ->vx_hi[slot], (uint8_t)(lo + rd8((uint16_t)(ChaseAndRise07DAPulls + 1 + row)) + carry));
    CALL(0xB5B4, (void)ClampSpeedXToTwo(slot));
    lo = RD8(OBJ->vy_lo[slot]);
    WR8(OBJ->vy_lo[slot], (uint8_t)(lo - 0x10));
    add = (uint8_t)(RD8(OBJ->vy_hi[slot]) - (lo < 0x10));
    WR8(OBJ->vy_hi[slot], add);
    if ((add & 0x80) == 0) {
        CALL(0xB5CC, (void)StepFramesFacingPlayer(slot, 0x04));
        side = (uint8_t)((RD8(OBJ->vx_hi[slot]) >> 7) ^ RD8(ZP->temp00));   /* ROL, ROL, AND #1: the sign */
        if ((side & 0x01) == 0) {
            return;
        }
        WR8(OBJ->frame[slot], 0x4A);
        return;
    }
    CALL(0xB5E0, (void)ThrowUpward(slot));
    CALL(0xB5E5, frames = StepFramesFacingPlayer(slot, 0x04));
    CALL(0xB5E8, (void)SoundEveryFourthFrameB(slot, frames.y));
    if (RD8(OBJ->y_hi[slot]) != 0) {
        return;
    }
    if (RD8(OBJ->y_lo[slot]) >= RD8(OBJ->work_j[slot])) {
        return;
    }
    INC8(OBJ->substate[slot]);
}

void abi_ChaseAndRise07DB(void)
{
    ChaseAndRise07DB(cpu.x);
}

/*
 * @routine 07DB:63F HoverNearTop07DB
 * @run 70:B63F
 * WHAT IT DOES: Steps the list with its sound and moves. On the first screen: high up, goes to state 5; otherwise every other
 * count halves the speeds, and once they have died away (0 or -1) goes to state 5.
 * HOW: HalveVelocity07DB.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void HoverNearTop07DB(uint8_t slot)
{
    ObjArm frames;
    uint8_t hi;

    CALL(0xB644, frames = StepFramesFacingPlayer(slot, 0x04));
    CALL(0xB647, (void)SoundEveryFourthFrameB(slot, frames.y));
    move(slot, 0xB64A);
    if (RD8(OBJ->y_hi[slot]) != 0) {
        return;
    }
    if (RD8(OBJ->y_lo[slot]) >= 0x10) {
        if ((RD8(OBJ->work_h[slot]) & 0x01) != 0) {
            return;
        }
        CALL(0xB660, HalveVelocity07DB(slot));
        hi = RD8(OBJ->vy_hi[slot]);
        if ((hi | RD8(OBJ->vy_lo[slot])) != 0) {
            hi = RD8(OBJ->vy_hi[slot]);
            if ((hi & RD8(OBJ->vy_lo[slot])) != 0xFF) {
                return;
            }
        }
    }
    WR8(OBJ->state[slot], 0x05);
    WR8(OBJ->substate[slot], 0);
}

void abi_HoverNearTop07DB(void)
{
    HoverNearTop07DB(cpu.x);
}

/*
 * @routine 07DB:6FC CountThenByState07DB6FC
 * @run 70:B6FC
 * WHAT IT DOES: Counts down to state 4 ($B71B) and goes to the state's handler.
 * HOW: A table of handlers at $B711.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void CountThenByState07DB6FC(uint8_t slot)
{
    CALL(0xB6FF, (void)CountdownThenState4(slot));
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, CountThenByState07DB6FCStates);
}

void abi_CountThenByState07DB6FC(void)
{
    CountThenByState07DB6FC(cpu.x);
}

/*
 * @routine 07DB:78E FlagThenByState07DB78E
 * @run 70:B78E
 * WHAT IT DOES: Enters state 6 if flagged ($B7B1) and goes to the state's handler.
 * HOW: A table of handlers at $B7A3.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void FlagThenByState07DB78E(uint8_t slot)
{
    CALL(0xB791, (void)EnterState6IfFlagged(slot));
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, FlagThenByState07DB78EStates);
}

void abi_FlagThenByState07DB78E(void)
{
    FlagThenByState07DB78E(cpu.x);
}

/*
 * @routine 07DB:7C7 LandUnlessSlot54_07DB
 * @run 70:B7C7
 * WHAT IT DOES: Unless the object in slot $54 shows frame 4, goes on when it lands.
 * HOW: StopOnLanding with height 4.
 * WAITS: no.
 * Entry: X the object; Y and C as the dispatch left them (StopOnLanding's column and carry). Exit: X kept; no caller
 * reads more (it ends an object's handler).
 */
void LandUnlessSlot54_07DB(uint8_t slot, uint8_t y, bool carry)
{
    if (RD8(OBJ->frame[0x54]) == 0x04) {
        return;
    }
    if (stop_on_landing_at(0x04, slot, y, carry, 0xB7D3)) {
        INC8(OBJ->state[slot]);
    }
}

void abi_LandUnlessSlot54_07DB(void)
{
    LandUnlessSlot54_07DB(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 07DB:7D9 WalkNearOrAttack07DB
 * @run 70:B7D9
 * WHAT IT DOES: Walks ($B7F1), keeps the facing in OBJ_PIECE_PLACE and, within $4C, goes to state 3; then checks the ground
 * ($B878).
 * HOW: DistanceXToPlayer.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void WalkNearOrAttack07DB(uint8_t slot)
{
    ObjArm walk;
    bool far;

    CALL(0xB7DC, walk = WalkWhileFrameChanges(slot));
    WR8(OBJ->work_e[slot], RD8(OBJ->facing_left[slot]));
    far = distance_x(slot, 0xB7E5).distance >= 0x4C;
    if (!far) {
        WR8(OBJ->state[slot], 0x03);
    }
    CheckGroundAhead07DB(slot, walk.y, far);
}

void abi_WalkNearOrAttack07DB(void)
{
    WalkNearOrAttack07DB(cpu.x);
}

/*
 * @routine 07DC:078 CheckGroundAhead07DB
 * @run 70:B878
 * WHAT IT DOES: Without solid ground ahead and below, goes to state 5; otherwise counts OBJ_WORK_D down to state 4.
 * HOW: ProbeTerrain request 9 with SpriteFlipMask 4; the three TileHit answers.
 * WAITS: no.
 * Entry: X the object; Y and C as the walk and the distance compare before left them (the probe's column and carry).
 * Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CheckGroundAhead07DB(uint8_t slot, uint8_t y, bool carry)
{
    uint8_t ground;

    WR8(ZP->sprite_flip_mask, 0x04);
    (void)probe_terrain(0x09, slot, y, carry, 0xB881);
    ground = RD8(LEVEL->tile_hit[0]);
    ground = (uint8_t)(ground & RD8(LEVEL->tile_hit[1]));
    ground = (uint8_t)(ground & RD8(LEVEL->tile_hit[2]));
    if ((ground & 0x01) != 0) {
        (void)CountdownStopThenState4(slot);
        return;
    }
    restart_animation(slot);
    WR8(OBJ->substate[slot], 0);
    WR8(OBJ->state[slot], 0x05);
}

void abi_CheckGroundAhead07DB(void)
{
    CheckGroundAhead07DB(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 07DC:0AE WalkFarOrRetreat07DB
 * @run 70:B8AE
 * WHAT IT DOES: Walks, keeps the facing reversed in OBJ_PIECE_PLACE and, from $6C away, goes to state 2; then checks the ground.
 * HOW: DistanceXToPlayer.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void WalkFarOrRetreat07DB(uint8_t slot)
{
    ObjArm walk;
    bool far;

    CALL(0xB8B1, walk = WalkWhileFrameChanges(slot));
    WR8(OBJ->work_e[slot], (uint8_t)(RD8(OBJ->facing_left[slot]) ^ 0x01));
    far = distance_x(slot, 0xB8BC).distance >= 0x6C;
    if (far) {
        WR8(OBJ->state[slot], 0x02);
    }
    CheckGroundAhead07DB(slot, walk.y, far);
}

void abi_WalkFarOrRetreat07DB(void)
{
    WalkFarOrRetreat07DB(cpu.x);
}

/*
 * @routine 07DC:10B BySubstate07DAB90B
 * @run 70:B90B
 * WHAT IT DOES: Goes to the substate's handler.
 * HOW: A table of handlers at $B91D.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void BySubstate07DAB90B(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, BySubstate07DAB90BSubstates);
}

void abi_BySubstate07DAB90B(void)
{
    BySubstate07DAB90B(cpu.x);
}

/*
 * @routine 07DC:123 StartHopAtListEnd07DB
 * @run 70:B923
 * WHAT IT DOES: Steps the list ($B817); at its end jumps the way OBJ_PIECE_PLACE says, rising at -3.
 * HOW: A table of speeds by direction.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartHopAtListEnd07DB(uint8_t slot)
{
    ObjArm frames;
    uint8_t direction;

    CALL(0xB928, frames = StepFramesFacingPlayerAlways(slot, 0x04));
    if (frames.step != FRAME_LIST_ENDED) {
        return;
    }
    direction = RD8(OBJ->work_e[slot]);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(StartHopAtListEnd07DASpeeds + direction)));
    WR8(OBJ->vy_hi[slot], 0xFD);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    restart_animation(slot);
    INC8(OBJ->substate[slot]);
}

void abi_StartHopAtListEnd07DB(void)
{
    StartHopAtListEnd07DB(cpu.x);
}

/*
 * @routine 07DC:14A NextSubstateOnLanding07DB
 * @run 70:B94A
 * WHAT IT DOES: Goes to the next substate on landing.
 * HOW: StopOnLanding with height 4.
 * WAITS: no.
 * Entry: X the object; Y and C as the dispatch left them (StopOnLanding's column and carry). Exit: X kept; no caller
 * reads more (it ends an object's handler).
 */
void NextSubstateOnLanding07DB(uint8_t slot, uint8_t y, bool carry)
{
    if (stop_on_landing_at(0x04, slot, y, carry, 0xB94F)) {
        INC8(OBJ->substate[slot]);
    }
}

void abi_NextSubstateOnLanding07DB(void)
{
    NextSubstateOnLanding07DB(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 07DC:155 State3AtListEnd07DB
 * @run 70:B955
 * WHAT IT DOES: Steps the list ($B817); at its end goes to state 3.
 * HOW: StepFramesFacingPlayerAlways with list 6.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void State3AtListEnd07DB(uint8_t slot)
{
    ObjArm frames;

    CALL(0xB95A, frames = StepFramesFacingPlayerAlways(slot, 0x06));
    if (frames.step != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->state[slot], 0x03);
    restart_animation(slot);
    WR8(OBJ->substate[slot], 0);
}

void abi_State3AtListEnd07DB(void)
{
    State3AtListEnd07DB(cpu.x);
}

/*
 * @routine 07DC:291 ThrowFromHandAndMove07DB
 * @run 70:BA91
 * WHAT IT DOES: Counts, picks a speed at random toward the player at state starts ($BAE3), handles a hit ($BAFA), sets the hit
 * box ($BB32) and goes to the state's handler ($BB44). While the slot below holds kind $27 in a state under 2,
 * places it at the hand with the speed the frame picks, mirrored by facing, and moves it.
 * HOW: CopyObjectPlace to the slot below.
 * WAITS: no.
 * Entry: X the object. Exit: X as the state's handler left it, or read back from zClimbStepBefore; no caller reads
 * more (it ends an object's handler).
 */
uint8_t ThrowFromHandAndMove07DB(uint8_t slot)
{
    uint8_t held, before, row, speed;

    INC8(OBJ->work_g[slot]);
    CALL(0xBA97, FacePlayerInSomeStates07DB(slot));
    CALL(0xBA9A, DropThrownAndRecoil07DB(slot));
    CALL(0xBA9D, SetHitBoxByFrame12_07DB(slot));
    CALL(0xBAA0, ByState07DABB44(slot));
    slot = cpu.x;                                         /* the state's handler leaves X, and the bytes go on with it */
    held = (uint8_t)(slot - 1);
    if (RD8(OBJ->kind[held]) != 0x27 || RD8(OBJ->state[held]) >= 0x02) {
        return slot;
    }
    jsr_push(0xBAB4);
    (void)CopyObjectPlace(slot, held);
    jsr_pop();
    WR8(ZP->climb_step_before, slot);
    row = (uint8_t)((uint8_t)(RD8(OBJ->frame[slot]) - 1) << 1);
    WR8(OBJ->vx_hi[held], rd8((uint16_t)(ThrowFromHandAndMove07DASpeeds + row)));
    WR8(OBJ->vy_hi[held], rd8((uint16_t)(ThrowFromHandAndMove07DASpeeds + 1 + row)));
    slot = RD8(ZP->climb_step_before);
    before = (uint8_t)(slot - 1);                         /* OBJ_FACING_LEFT-1,X with the X read back */
    speed = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[before], speed);
    if (speed != 0) {
        WR8(OBJ->vx_hi[held], (uint8_t)-RD8(OBJ->vx_hi[held]));
    }
    move(held, 0xBAE1);
    return slot;
}

void abi_ThrowFromHandAndMove07DB(void)
{
    cpu.x = ThrowFromHandAndMove07DB(cpu.x);
}

/*
 * @routine 07DC:2E3 FacePlayerInSomeStates07DB
 * @run 70:BAE3
 * WHAT IT DOES: Faces the player in the states the table at $BAF4 marks.
 * HOW: SideOfPlayer.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; ThrowFromHandAndMove07DB reads no register after it.
 */
void FacePlayerInSomeStates07DB(uint8_t slot)
{
    uint8_t state;

    state = RD8(OBJ->state[slot]);
    if (rd8((uint16_t)(FacePlayerInSomeStates07DAFaced + state)) == 0) {
        return;
    }
    WR8(OBJ->facing_left[slot], (uint8_t)(side_of_player(slot, 0xBAEE) & 0x01));
}

void abi_FacePlayerInSomeStates07DB(void)
{
    FacePlayerInSomeStates07DB(cpu.x);
}

/*
 * @routine 07DC:2FA DropThrownAndRecoil07DB
 * @run 70:BAFA
 * WHAT IT DOES: A hit outside state 5 drops the object below and sends this one up and back for $40 frames in state 5.
 * HOW: ClearObjectInY and stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; ThrowFromHandAndMove07DB reads no register after it.
 */
void DropThrownAndRecoil07DB(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) == 0x05) {
        return;
    }
    if ((RD8(OBJ->hit_status[slot]) & 0x80) == 0) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0);
    clear_slot((uint8_t)(slot - 1), 0xBB11);
    restart_animation(slot);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0xFE);
    WR8(OBJ->vy_lo[slot], 0x40);
    WR8(OBJ->work_d[slot], 0x40);
    WR8(OBJ->state[slot], 0x05);
}

void abi_DropThrownAndRecoil07DB(void)
{
    DropThrownAndRecoil07DB(cpu.x);
}

/*
 * @routine 07DC:332 SetHitBoxByFrame12_07DB
 * @run 70:BB32
 * WHAT IT DOES: Half width 8, or $13 at frame $12.
 * HOW: Stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; ThrowFromHandAndMove07DB reads no register after it.
 */
void SetHitBoxByFrame12_07DB(uint8_t slot)
{
    WR8(OBJ->hitbox_half_w[slot], 0x08);
    if (RD8(OBJ->frame[slot]) != 0x12) {
        return;
    }
    WR8(OBJ->hitbox_half_w[slot], 0x13);
}

void abi_SetHitBoxByFrame12_07DB(void)
{
    SetHitBoxByFrame12_07DB(cpu.x);
}

/*
 * @routine 07DC:344 ByState07DABB44
 * @run 70:BB44
 * WHAT IT DOES: Goes to the state's handler.
 * HOW: A table of handlers at $BB56.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void ByState07DABB44(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ByState07DABB44States);
}

void abi_ByState07DABB44(void)
{
    ByState07DABB44(cpu.x);
}

/*
 * @routine 07DC:362 LoadThrowerWithObject07DB
 * @run 70:BB62
 * WHAT IT DOES: Loads the record facing the player with a wait of $40 and starts the kind $27 object it holds in the slot below;
 * number 2 draws behind (attribute $87).
 * HOW: ClearObjectInY and StartObjectAtPlace.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LoadThrowerWithObject07DB(uint8_t slot)
{
    uint8_t held = (uint8_t)(slot - 1);

    load_record(slot, 0xBB65);
    WR8(OBJ->facing_left[slot], (uint8_t)(side_of_player(slot, 0xBB68) & 0x01));
    WR8(OBJ->work_d[slot], 0x40);
    clear_slot(held, 0xBB78);
    start_at_place(0x27, slot, held, 0xBB7D);
    if (RD8(OBJ->start_arg[slot]) != 0x02) {
        return;
    }
    WR8(OBJ->sprite_attr[slot], 0x87);
}

void abi_LoadThrowerWithObject07DB(void)
{
    LoadThrowerWithObject07DB(cpu.x);
}

/*
 * @routine 07DC:38A NextStateOnLanding07DC38A
 * @run 70:BB8A
 * WHAT IT DOES: Goes to the next state on landing, with height 6.
 * HOW: StopOnLanding.
 * WAITS: no.
 * Entry: X the object; Y and C as the dispatch left them (StopOnLanding's column and carry). Exit: X kept; no caller
 * reads more (it ends an object's handler).
 */
void NextStateOnLanding07DC38A(uint8_t slot, uint8_t y, bool carry)
{
    if (stop_on_landing_at(0x06, slot, y, carry, 0xBB8F)) {
        INC8(OBJ->state[slot]);
    }
}

void abi_NextStateOnLanding07DC38A(void)
{
    NextStateOnLanding07DC38A(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 07DC:395 WalkUntilNear07DB
 * @run 70:BB95
 * WHAT IT DOES: Walks ($BBB0) the way it faces; unless an attack starts ($BBE5), goes to state 3 within $4E.
 * HOW: DistanceXToPlayer.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void WalkUntilNear07DB(uint8_t slot)
{
    bool attacking;

    CALL(0xBB98, StepAndWalk07DB(slot));
    WR8(OBJ->work_f[slot], RD8(OBJ->facing_left[slot]));
    CALL(0xBBA1, attacking = AttackWhenWaitOver07DB(slot));
    if (attacking) {
        return;
    }
    if (distance_x(slot, 0xBBA6).distance >= 0x4E) {
        return;
    }
    WR8(OBJ->state[slot], 0x03);
}

void abi_WalkUntilNear07DB(void)
{
    WalkUntilNear07DB(cpu.x);
}

/*
 * @routine 07DC:3B0 StepAndWalk07DB
 * @run 70:BBB0
 * WHAT IT DOES: Steps the list at $BBD8 and walks the way OBJ_WORK_F says, bouncing off walls.
 * HOW: StepObjectFrames, then BounceOffWallsHigh07DA with SpriteFlipMask 6.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers read no register after it.
 */
void StepAndWalk07DB(uint8_t slot)
{
    uint8_t row, y = 0;

    (void)step_list_high_first(slot, StepAndWalk07DAList, &y, 0xBBBB);
    row = (uint8_t)(RD8(OBJ->work_f[slot]) << 1);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(StepAndWalk07DASpeeds + 1 + row)));
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(StepAndWalk07DASpeeds + row)));
    WR8(ZP->sprite_flip_mask, 0x06);
    CALL(0xBBD3, (void)BounceOffWallsHigh07DA(slot, row));
}

void abi_StepAndWalk07DB(void)
{
    StepAndWalk07DB(cpu.x);
}

/*
 * @routine 07DC:3E5 AttackWhenWaitOver07DB
 * @run 70:BBE5
 * WHAT IT DOES: While OBJ_WORK_D counts, carry clear. At zero picks the next wait from the table by number and OBJ_RAIN_COUNT,
 * starts state 4 and returns carry set.
 * HOW: Eight waits per number.
 * WAITS: no.
 * Entry: X the object. Exit: true (C set) when the wait was over and it attacks (state 4); its callers test only C.
 */
bool AttackWhenWaitOver07DB(uint8_t slot)
{
    uint8_t row;

    if (RD8(OBJ->work_d[slot]) != 0) {
        DEC8(OBJ->work_d[slot]);
        return false;
    }
    WR8(ZP->temp00, (uint8_t)(RD8(OBJ->start_arg[slot]) << 3));
    row = (uint8_t)(RD8(OBJ->work_i[slot]) & 0x07);
    row = (uint8_t)(row + RD8(ZP->temp00));
    WR8(OBJ->work_d[slot], rd8((uint16_t)(AttackWhenWaitOver07DAWaits + row)));
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x04);
    WR8(OBJ->substate[slot], 0);
    return true;
}

void abi_AttackWhenWaitOver07DB(void)
{
    abi_flag(P_C, AttackWhenWaitOver07DB(cpu.x));
}

/*
 * @routine 07DC:42E WalkAwayUntilFar07DB
 * @run 70:BC2E
 * WHAT IT DOES: Walks away from the way it faces; unless an attack starts, goes to state 2 from $64 away.
 * HOW: DistanceXToPlayer.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void WalkAwayUntilFar07DB(uint8_t slot)
{
    bool attacking;

    CALL(0xBC31, StepAndWalk07DB(slot));
    WR8(OBJ->work_f[slot], (uint8_t)(RD8(OBJ->facing_left[slot]) ^ 0x01));
    CALL(0xBC3C, attacking = AttackWhenWaitOver07DB(slot));
    if (attacking) {
        return;
    }
    if (distance_x(slot, 0xBC41).distance < 0x64) {
        return;
    }
    WR8(OBJ->state[slot], 0x02);
}

void abi_WalkAwayUntilFar07DB(void)
{
    WalkAwayUntilFar07DB(cpu.x);
}

/*
 * @routine 07DC:44B BySubstate07DABC4B
 * @run 70:BC4B
 * WHAT IT DOES: Goes to the substate's handler.
 * HOW: A table of handlers at $BC5D.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void BySubstate07DABC4B(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, BySubstate07DABC4BSubstates);
}

void abi_BySubstate07DABC4B(void)
{
    BySubstate07DABC4B(cpu.x);
}

/*
 * @routine 07DC:467 ChooseNextMove07DB
 * @run 70:BC67
 * WHAT IT DOES: Off the first screen, state 3. With the player within $18 in height, takes the substate from the table by number
 * and count; further, every fourth count goes to substate 3, else state 3.
 * HOW: DistanceYToPlayer.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ChooseNextMove07DB(uint8_t slot)
{
    PlayerDistance d;
    uint8_t row;

    if (RD8(OBJ->x_hi[slot]) == 0) {
        CALL(0xBC6F, d = DistanceYToPlayer(slot));
        if (d.distance < 0x18) {
            WR8(ZP->temp00, (uint8_t)(RD8(OBJ->start_arg[slot]) << 4));
            row = (uint8_t)(RD8(OBJ->work_i[slot]) & 0x0F);
            row = (uint8_t)(row + RD8(ZP->temp00));
            WR8(OBJ->substate[slot], rd8((uint16_t)(ChooseNextMove07DAMoves + row)));
            INC8(OBJ->work_i[slot]);
            return;
        }
        INC8(OBJ->work_i[slot]);
        if ((RD8(OBJ->work_i[slot]) & 0x03) == 0) {
            WR8(OBJ->substate[slot], 0x03);
            return;
        }
    }
    WR8(OBJ->state[slot], 0x03);
}

void abi_ChooseNextMove07DB(void)
{
    ChooseNextMove07DB(cpu.x);
}

/*
 * @routine 07DC:4D5 ThrowAlongList07DB4D5
 * @run 70:BCD5
 * WHAT IT DOES: Steps the list at $BCF7: at its end starts state 3 ($BCE8); on a new frame throws ($BD04).
 * HOW: StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ThrowAlongList07DB4D5(uint8_t slot)
{
    FrameStep step;
    uint8_t y = 0;

    step = step_list(slot, ThrowAlongList07DB4D5List, &y, 0xBCE0);
    if (step == FRAME_LIST_ENDED) {
        RestartInState3_07DB(slot);
        return;
    }
    if (step == FRAME_CHANGED) {
        ThrowAtFrameFive07DB(slot, y);
    }
}

void abi_ThrowAlongList07DB4D5(void)
{
    ThrowAlongList07DB4D5(cpu.x);
}

/*
 * @routine 07DC:4E8 RestartInState3_07DB
 * @run 70:BCE8
 * WHAT IT DOES: State 3 from its start.
 * HOW: Stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void RestartInState3_07DB(uint8_t slot)
{
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x03);
    WR8(OBJ->substate[slot], 0);
}

void abi_RestartInState3_07DB(void)
{
    RestartInState3_07DB(cpu.x);
}

/*
 * @routine 07DC:504 ThrowAtFrameFive07DB
 * @run 70:BD04
 * WHAT IT DOES: At animation step 5, sound 6 and a kind $26 object with this facing, its OBJ_PIECE_PLACE the substate less one.
 * HOW: FindFreeSlotFrom30 and StartObjectAtPlace.
 * WAITS: no.
 * Entry: X the object, Y as the frame list's step left it (the sound's Y). Exit: X kept; no caller reads more (it ends
 * an object's handler).
 */
void ThrowAtFrameFive07DB(uint8_t slot, uint8_t y)
{
    uint8_t to;

    if (RD8(OBJ->anim_step[slot]) != 0x05) {
        return;
    }
    sound(0x06, slot, y, 0xBD10);
    if (!find_slot(FindFreeSlotFrom30, &to, 0xBD13)) {
        return;
    }
    start_at_place(0x26, slot, to, 0xBD1A);
    WR8(OBJ->facing_left[to], RD8(OBJ->facing_left[slot]));
    WR8(OBJ->work_e[to], (uint8_t)(RD8(OBJ->substate[slot]) - 1));
}

void abi_ThrowAtFrameFive07DB(void)
{
    ThrowAtFrameFive07DB(cpu.x, cpu.y);
}

/*
 * @routine 07DC:528 ThrowAlongList07DB528
 * @run 70:BD28
 * WHAT IT DOES: As ThrowAlongList07DB4D5 with the list at $BD3B.
 * HOW: StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ThrowAlongList07DB528(uint8_t slot)
{
    FrameStep step;
    uint8_t y = 0;

    step = step_list(slot, ThrowAlongList07DB528List, &y, 0xBD33);
    if (step == FRAME_LIST_ENDED) {
        RestartInState3_07DB(slot);
        return;
    }
    if (step == FRAME_CHANGED) {
        ThrowAtFrameFive07DB(slot, y);
    }
}

void abi_ThrowAlongList07DB528(void)
{
    ThrowAlongList07DB528(cpu.x);
}

/*
 * @routine 07DC:546 ThrowAlongList07DB546
 * @run 70:BD46
 * WHAT IT DOES: As ThrowAlongList07DB4D5 with the list at $BD59.
 * HOW: StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ThrowAlongList07DB546(uint8_t slot)
{
    FrameStep step;
    uint8_t y = 0;

    step = step_list(slot, ThrowAlongList07DB546List, &y, 0xBD51);
    if (step == FRAME_LIST_ENDED) {
        RestartInState3_07DB(slot);
        return;
    }
    if (step == FRAME_CHANGED) {
        ThrowAtFrameFive07DB(slot, y);
    }
}

void abi_ThrowAlongList07DB546(void)
{
    ThrowAlongList07DB546(cpu.x);
}

/*
 * @routine 07DC:568 DashAlongList07DB
 * @run 70:BD68
 * WHAT IT DOES: Steps the list at $BD98 (state 3 at its end), moving the way it faces and, from step 2, bouncing off walls.
 * HOW: StepObjectFrames, BounceOffWallsHigh07DA with SpriteFlipMask 6.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void DashAlongList07DB(uint8_t slot)
{
    uint8_t row, y = 0;

    if (step_list(slot, DashAlongList07DAList, &y, 0xBD73) == FRAME_LIST_ENDED) {
        RestartInState3_07DB(slot);
        return;
    }
    row = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(DashAlongList07DASpeeds + 1 + row)));
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(DashAlongList07DASpeeds + row)));
    if (RD8(OBJ->anim_step[slot]) < 0x02) {
        return;
    }
    WR8(ZP->sprite_flip_mask, 0x06);
    CALL(0xBD97, (void)BounceOffWallsHigh07DA(slot, row));
}

void abi_DashAlongList07DB(void)
{
    DashAlongList07DB(cpu.x);
}

/*
 * @routine 07DC:5B5 BurningDebris07DB
 * @run 70:BDB5
 * WHAT IT DOES: Steps the list at $BE03, counts out and clears; drips ($BE0C); on landing at frame $1B bounces by the table,
 * smaller each time, six times.
 * HOW: StepObjectFrames, StopOnLanding with height 6.
 * WAITS: no.
 * Entry: X the object. Exit: X as SparkByCount07DB leaves it; no caller reads more (it ends an object's handler).
 */
uint8_t BurningDebris07DB(uint8_t slot)
{
    SparkExit spark;
    uint8_t bounce, row, y = 0;

    (void)step_list_high_first(slot, BurningDebris07DAList, &y, 0xBDC0);
    if (DEC8(OBJ->work_d[slot]) == 0) {
        ClearObject(slot);
        return slot;
    }
    CALL(0xBDCB, spark = SparkByCount07DB(slot));
    slot = spark.x;
    if (!stop_on_landing_at(0x06, slot, spark.y, spark.carry, 0xBDD0)) {
        return slot;
    }
    if (RD8(OBJ->frame[slot]) != 0x1B) {
        return slot;
    }
    row = (uint8_t)(RD8(OBJ->work_h[slot]) << 1);
    WR8(OBJ->vy_hi[slot], rd8((uint16_t)(BurningDebris07DABounces + 1 + row)));
    WR8(OBJ->vy_lo[slot], rd8((uint16_t)(BurningDebris07DABounces + row)));
    bounce = RD8(OBJ->work_h[slot]);
    if (bounce != 0x06) {
        INC8(OBJ->work_h[slot]);
    }
    return slot;
}

void abi_BurningDebris07DB(void)
{
    cpu.x = BurningDebris07DB(cpu.x);
}

/*
 * @routine 07DC:60C SparkByCount07DB
 * @run 70:BE0C
 * WHAT IT DOES: When OBJ_WORK_D matches one of eight values at $BE46, starts a kind $9C spark with that row's speed, sound $15,
 * and moves it once.
 * HOW: As DripByWaveCounter051B.
 * WAITS: no.
 * Entry: X the object. Exit: X the object (read back from zClimbStepBefore after a spark), Y and C as the search, the
 * start or the move left them (BurningDebris07DB's StopOnLanding takes them).
 */
SparkExit SparkByCount07DB(uint8_t slot)
{
    SparkExit e;
    uint8_t row, to, count;

    for (row = 0; row < 0x08; row++) {
        count = RD8(OBJ->work_d[slot]);
        if (count == rd8((uint16_t)(SparkByCount07DATimes + row))) {
            break;
        }
    }
    e.x = slot;
    if (row == 0x08) {
        e.y = row;
        e.carry = true;                                   /* the last CPY #8 */
        return e;
    }
    WR8(ZP->climb_step_before, slot);
    WR8(ZP->burst_count, row);
    e.carry = find_slot(FindFreeSlotFrom30, &to, 0xBE22);
    e.y = to;
    if (!e.carry) {
        return e;
    }
    start_at_place(0x9C, slot, to, 0xBE29);
    sound_on_screen(0x15, slot, to, 0xBE2E);
    row = (uint8_t)(RD8(ZP->burst_count) << 1);
    WR8(OBJ->vx_hi[to], rd8((uint16_t)(SparkByCount07DASpeeds + row)));
    WR8(OBJ->vy_hi[to], rd8((uint16_t)(SparkByCount07DASpeeds + 1 + row)));
    e.carry = move_carry(move_both(to, 0xBE42));
    e.x = RD8(ZP->climb_step_before);
    return e;
}

void abi_SparkByCount07DB(void)
{
    SparkExit e = SparkByCount07DB(cpu.x);

    cpu.x = e.x;
    cpu.y = e.y;
    abi_flag(P_C, e.carry);
}
