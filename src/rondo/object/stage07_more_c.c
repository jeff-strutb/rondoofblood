/*
 * More routines of Stage 07's overlays: the tables of state and substate steps, a hearts pickup, guards held around
 * their owner, walkers that turn at edges, a chain of nine links and its trail of angles, a stood-on platform, and the
 * tile animation that follows the scroll.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "common_objects.h"
#include "enemy_objects.h"
#include "stage_enemies_l7.h"
#include "stage_enemies_l8.h"
#include "richter.h"
#include "stage_ops_c.h"
#include "stage_obj_ops.h"
#include "syscard.h"
#include "leaf_c.h"
#include "stage07_calls_c.h"
#include "stage07_more_c.h"

/* A JSR of the original, framed on the emulated stack. */
#define JSR(ret, call) do { jsr_push(ret); call; jsr_pop(); } while (0)

/* JSR LoadObjectRecord's vector. */
static void load_record(uint8_t slot, uint16_t ret)
{
    uint8_t nz;
    bool carry;

    JSR(ret, (void)LoadObjectRecord(slot, &nz, &carry));
}

/* The object's animation back to its start. */
static void restart_animation(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
}

/*
 * @routine 0BFB:0C6 AddFiftyHeartsOnHit0BFB
 * @run 70:B0C6
 * WHAT IT DOES: In state 0 becomes kind $84 when zField92 bit 0 is set, else loads its record and sets its Y low to
 * $32; later, on a hit of 1 to 4 sounds $0D, adds 50 to the hearts (zField94, BCD, at most 99), runs the score
 * blend at $9181 and removes itself (Stage 07's overlay).
 * HOW: A test of the state; a decimal add with a cap; BlendStageScoreAddRows, ClearObject.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
void AddFiftyHeartsOnHit0BFB(uint8_t slot, uint8_t y)
{
    uint8_t hit;
    Alu sum;

    if (RD8(OBJ->state[slot]) == 0) {
        if ((RD8(ZP->field92) & 0x01) != 0) {
            WR8(OBJ->kind[slot], 0x84);
            WR8(ZP->field92, (uint8_t)(RD8(ZP->field92) | 0x01));
            return;
        }
        load_record(slot, 0xB0E3);
        WR8(OBJ->y_lo[slot], 0x32);
        return;
    }
    hit = RD8(OBJ->hit_taken[slot]);
    if (hit == 0 || hit >= 0x05) {
        return;
    }
    JSR(0xB0F7, (void)SoundCommand(0x0D, slot, y));
    sum = adc8_bcd(RD8(ZP->field94), 0x50, false);        /* the hearts, in BCD */
    WR8(ZP->field94, sum.a);
    if (sum.c) {
        WR8(ZP->field94, 0x99);
    }
    JSR(0xB109, (void)BlendStageScoreAddRows(slot, y));
    ClearObject(slot);
}

void abi_AddFiftyHeartsOnHit0BFB(void)
{
    AddFiftyHeartsOnHit0BFB(cpu.x, cpu.y);
}

/*
 * @routine 0BFB:1D9 ShoveByState0BFB
 * @run 70:B1D9
 * WHAT IT DOES: Runs the step of the object's state: 0 loads its record, 1 ShoveToEdgeWhenHit0BFB, 2 does nothing
 * (Stage 07's overlay).
 * HOW: Twice the state indexes a word table; a jump through zTemp00/01.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
enum {
    ShoveByState0BFBSteps = 0xB1EB,   /* the routine for each state, low and high byte */
};

void ShoveByState0BFB(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ShoveByState0BFBSteps);
}

void abi_ShoveByState0BFB(void)
{
    ShoveByState0BFB(cpu.x);
}

/*
 * @routine 0BFB:2A5 BreakPairByState0BFB
 * @run 70:B2A5
 * WHAT IT DOES: Runs the step of the object's state: 0 LoadRecordBoxDown08_0BFB, 1 BreakWithNextSlot0BFB, 2 does
 * nothing (Stage 07's overlay).
 * HOW: Twice the state indexes a word table; a jump through zTemp00/01.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
enum {
    BreakPairByState0BFBSteps = 0xB2B7,   /* the routine for each state, low and high byte */
};

void BreakPairByState0BFB(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, BreakPairByState0BFBSteps);
}

void abi_BreakPairByState0BFB(void)
{
    BreakPairByState0BFB(cpu.x);
}

/*
 * @routine 0BFB:2EE GuardThenFallByState0BFB
 * @run 70:B2EE
 * WHAT IT DOES: Runs the step of the object's state: 0 LoadRecordBoxDown4B_0BFB, 1 SoundAndGuardOnHit0BFB, 2
 * FallThenClearLow0BFB (Stage 07's overlay).
 * HOW: Twice the state indexes a word table; a jump through zTemp00/01.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
enum {
    GuardThenFallByState0BFBSteps = 0xB300,   /* the routine for each state, low and high byte */
};

void GuardThenFallByState0BFB(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, GuardThenFallByState0BFBSteps);
}

void abi_GuardThenFallByState0BFB(void)
{
    GuardThenFallByState0BFB(cpu.x);
}

/*
 * @routine 0BFB:4B0 HoldGuardsAroundIt0BFB
 * @run 70:B4B0
 * WHAT IT DOES: Opens once its guards are down (OpenWhenGuardsDown0BFB), takes state 5 when hit in state 4, and
 * runs its state's step ($B4FF); then in states 4 and 5 puts each of the three slots before it that holds kind $2D
 * in a state below 2 at its own place, moved by that slot's fixed offset (Stage 07's overlay).
 * HOW: A loop over X-3 to X-1 of CopyObjectPlace and ApplyVelocity on the slot, the offsets stored as its X and Y
 * speed high bytes; zRichterObject keeps X.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
 */
enum {
    HoldGuardsAroundIt0BFBOffsets = 0xB7FE,   /* the X and Y speed high byte for each of the three guards: (0,-$26), (+$14,-6), (-$14,-6) */
};

void HoldGuardsAroundIt0BFB(uint8_t slot)
{
    uint8_t state, guard, offset;

    JSR(0xB4B3, OpenWhenGuardsDown0BFB(slot));
    JSR(0xB4B6, State5WhenHitInState4_0BFB(slot));
    JSR(0xB4B9, RiseSteerByState0BFB(slot));
    slot = cpu.x;                                         /* X as the state's handler left it */
    state = RD8(OBJ->state[slot]);
    if (state < 0x04 || state >= 0x06) {
        return;
    }
    WR8(ZP->temp00, 0);
    guard = (uint8_t)(slot - 0x03);
    do {
        if (RD8(OBJ->kind[guard]) == 0x2D && RD8(OBJ->state[guard]) < 0x02) {
            JSR(0xB4DC, (void)CopyObjectPlace(slot, guard));
            WR8(ZP->richter_object, slot);
            offset = (uint8_t)(RD8(ZP->temp00) << 1);
            WR8(OBJ->vx_hi[guard], rd8((uint16_t)(HoldGuardsAroundIt0BFBOffsets + offset)));
            WR8(OBJ->vy_hi[guard], rd8((uint16_t)(HoldGuardsAroundIt0BFBOffsets + 1 + offset)));
            JSR(0xB4F2, (void)ApplyVelocity(guard));
            slot = RD8(ZP->richter_object);
        }
        guard++;
        INC8(ZP->temp00);
    } while (RD8(ZP->temp00) < 0x03);
}

void abi_HoldGuardsAroundIt0BFB(void)
{
    HoldGuardsAroundIt0BFB(cpu.x);
}

/*
 * @routine 0BFB:4FF RiseSteerByState0BFB
 * @run 70:B4FF
 * WHAT IT DOES: Runs the step of the object's state: 0 loads its record, 1 RiseAtScreen3_0BFB, 2 RiseToListEnd0BFB,
 * 3 OpenAndStartList0BFB, 4 SteerTowardPlayer0BFB, 5 BackAwayFromPlayer0BFB, 6 DefeatBySubstate0BFB (Stage 07's
 * overlay).
 * HOW: Twice the state indexes a word table; a jump through zTemp00/01.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
enum {
    RiseSteerByState0BFBSteps = 0xB511,   /* the routine for each state, low and high byte */
};

void RiseSteerByState0BFB(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, RiseSteerByState0BFBSteps);
}

void abi_RiseSteerByState0BFB(void)
{
    RiseSteerByState0BFB(cpu.x);
}

/*
 * @routine 0BFB:56C JustLoadRecord0BFB
 * @run 70:B56C
 * WHAT IT DOES: Loads the object's record (Stage 07's overlay).
 * HOW: LoadObjectRecord.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
void JustLoadRecord0BFB(uint8_t slot)
{
    load_record(slot, 0xB56F);
}

void abi_JustLoadRecord0BFB(void)
{
    JustLoadRecord0BFB(cpu.x);
}

/*
 * @routine 0BFB:5C9 OpenAndStartList0BFB
 * @run 70:B5C9
 * WHAT IT DOES: Moves by its Y speed and plays the frame list at $B5F8; when the list ends sounds $57, starts the
 * objects of its list (StartObjectsFromList0BFB), sets OBJ_HITBOX_ON 2 and OBJ_PACE bits 4 and 6, restarts its
 * animation and steps the state on (Stage 07's overlay).
 * HOW: ApplyVelocityY, StepObjectFrames, then stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
void OpenAndStartList0BFB(uint8_t slot)
{
    uint8_t exit_y = 0;
    FrameStep step;

    JSR(0xB5CC, (void)ApplyVelocityY(slot));
    WR8(ZP->temp10, 0xF8);                                /* the frame list at $B5F8 */
    WR8(ZP->temp11, 0xB5);
    JSR(0xB5D7, step = StepObjectFrames(slot, &exit_y));
    if (step != FRAME_LIST_ENDED) {
        return;
    }
    JSR(0xB5DE, (void)SoundCommand(0x57, slot, exit_y));
    JSR(0xB5E1, StartObjectsFromList0BFB(slot));
    WR8(OBJ->hitbox_on[slot], 0x02);
    WR8(OBJ->pace[slot], (uint8_t)(RD8(OBJ->pace[slot]) | 0x50));
    restart_animation(slot);
    INC8(OBJ->state[slot]);
}

void abi_OpenAndStartList0BFB(void)
{
    OpenAndStartList0BFB(cpu.x);
}

/*
 * @routine 0BFB:6FC DefeatBySubstate0BFB
 * @run 70:B6FC
 * WHAT IT DOES: Runs the step of the object's substate: 0 DefeatSoundsAndRecord0BFB, 1 CountThenFall0BFB, 2
 * MoveThenOpenScroll0BFB (Stage 07's overlay).
 * HOW: Twice the substate indexes a word table; a jump through zTemp00/01.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
enum {
    DefeatBySubstate0BFBSteps = 0xB70E,   /* the routine for each substate, low and high byte */
};

void DefeatBySubstate0BFB(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, DefeatBySubstate0BFBSteps);
}

void abi_DefeatBySubstate0BFB(void)
{
    DefeatBySubstate0BFB(cpu.x);
}

/*
 * @routine 0BFB:743 MoveThenOpenScroll0BFB
 * @run 70:B743
 * WHAT IT DOES: Moves by its Y speed, counts OBJ_WORK_H down and drops pieces on its counts (PieceOnCount0BFB);
 * while its Y is $100 to $1BF sets zField8E bit 7, sets the scroll's X range to high bytes 1 to 5 (ScrollXMinHi,
 * ScrollXMaxHi) and removes itself (Stage 07's overlay).
 * HOW: ApplyVelocityY, DEC, two compares of Y, SMB7, ClearObject.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
void MoveThenOpenScroll0BFB(uint8_t slot)
{
    JSR(0xB746, (void)ApplyVelocityY(slot));
    DEC8(OBJ->work_h[slot]);
    JSR(0xB74C, slot = PieceOnCount0BFB(slot));
    if (RD8(OBJ->y_hi[slot]) != 0x01) {
        return;
    }
    if (RD8(OBJ->y_lo[slot]) >= 0xC0) {
        return;
    }
    RMW8(ZP->field8e, v, v | 0x80);
    WR8(SCROLLLIM->x_min_hi, 0x01);
    WR8(SCROLLLIM->x_max.hi, 0x05);
    ClearObject(slot);
}

void abi_MoveThenOpenScroll0BFB(void)
{
    MoveThenOpenScroll0BFB(cpu.x);
}

/*
 * @routine 0BFB:7BE AngleFrameByState0BFB
 * @run 70:B7BE
 * WHAT IT DOES: Runs the step of the object's state: 0 loads its record, 1 FrameByAngleUntilHit0BFB, 2
 * FallDroppingPieces0BFC (Stage 07's overlay).
 * HOW: Twice the state indexes a word table; a jump through zTemp00/01.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
enum {
    AngleFrameByState0BFBSteps = 0xB7D0,   /* the routine for each state, low and high byte */
};

void AngleFrameByState0BFB(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, AngleFrameByState0BFBSteps);
}

void abi_AngleFrameByState0BFB(void)
{
    AngleFrameByState0BFB(cpu.x);
}

/*
 * @routine 0BFC:039 OrbitByState0BFC
 * @run 70:B839
 * WHAT IT DOES: Runs the step of the object's state: 0 StartAngleByArg0BFC, 1 OrbitSlot4C0BFC, 2 FallFromRest0BFC
 * (Stage 07's overlay).
 * HOW: Twice the state indexes a word table; a jump through zTemp00/01.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
enum {
    OrbitByState0BFCSteps = 0xB84B,   /* the routine for each state, low and high byte */
};

void OrbitByState0BFC(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, OrbitByState0BFCSteps);
}

void abi_OrbitByState0BFC(void)
{
    OrbitByState0BFC(cpu.x);
}

/*
 * @routine 0BFC:474 LoadRecordWait50_0BFC
 * @run 70:BC74
 * WHAT IT DOES: Loads the object's record and sets OBJ_WORK_D to $50 (Stage 07's overlay).
 * HOW: LoadObjectRecord and a store.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
void LoadRecordWait50_0BFC(uint8_t slot)
{
    load_record(slot, 0xBC77);
    WR8(OBJ->work_d[slot], 0x50);
}

void abi_LoadRecordWait50_0BFC(void)
{
    LoadRecordWait50_0BFC(cpu.x);
}

/*
 * @routine 0BFC:47D LandThenStateOn0BFC
 * @run 70:BC7D
 * WHAT IT DOES: Falls and lands with height 6, stopping dead; on landing steps the state on (Stage 07's overlay).
 * HOW: StopOnLanding, then INC on carry.
 * WAITS: no.
 * Entry: X the object; Y as the caller set it; C as the caller left it. Exit: X kept; no caller reads more.
 */
void LandThenStateOn0BFC(uint8_t slot, uint8_t y)
{
    Mover mover;

    JSR(0xBC82, mover = StopOnLanding(0x06, slot, y, false));
    if ((mover.hits & STAGE_C_PROBE_FLOOR) != 0) {
        INC8(OBJ->state[slot]);
    }
}

void abi_LandThenStateOn0BFC(void)
{
    LandThenStateOn0BFC(cpu.x, cpu.y);
}

/*
 * @routine 0BFC:488 WalkTowardUntilNear0BFC
 * @run 70:BC88
 * WHAT IT DOES: Walks a step (StepWalkByWorkE0BFC) and keeps its facing in OBJ_WORK_E as the way to walk; within
 * $4C of the player along X goes to state 3; then checks the ground ahead (TurnAtEdgeOrCount0BFC) (Stage 07's
 * overlay).
 * HOW: The walk, DistanceXToPlayer and a compare, then a jump to $BD2F.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
void WalkTowardUntilNear0BFC(uint8_t slot)
{
    PlayerDistance distance;
    uint8_t column;

    JSR(0xBC8B, column = StepWalkByWorkE0BFC(slot));
    WR8(OBJ->work_e[slot], RD8(OBJ->facing_left[slot]));
    JSR(0xBC94, distance = DistanceXToPlayer(slot));
    if (distance.distance < 0x4C) {
        WR8(OBJ->state[slot], 0x03);
    }
    TurnAtEdgeOrCount0BFC(slot, column, distance.distance >= 0x4C);
}

void abi_WalkTowardUntilNear0BFC(void)
{
    WalkTowardUntilNear0BFC(cpu.x);
}

/*
 * @routine 0BFC:4A0 StepWalkByWorkE0BFC
 * @run 70:BCA0
 * WHAT IT DOES: Faces the player and plays frame list 0; on the list's steps that report carry moves by an X speed
 * of -4 or +4 by OBJ_WORK_E and moves down one pixel (Stage 07's overlay).
 * HOW: FacePlayerPlayList0BFC with Y 0; a table read; ApplyVelocityX; a 16-bit INC of Y.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; Y the column TurnAtEdgeOrCount0BFC's probe is handed.
 */
enum {
    StepWalkByWorkE0BFCSpeeds = 0xBCBB,   /* the X speed high byte by OBJ_WORK_E: -4, +4 */
};

uint8_t StepWalkByWorkE0BFC(uint8_t slot)
{
    uint8_t y;
    FrameStep step;

    JSR(0xBCA4, step = FacePlayerPlayList0BFC(slot, 0, &y));
    if (step != FRAME_CHANGED) {
        return y;
    }
    y = RD8(OBJ->work_e[slot]);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(StepWalkByWorkE0BFCSpeeds + y)));
    JSR(0xBCB2, (void)ApplyVelocityX(slot));
    if (INC8(OBJ->y_lo[slot]) == 0) {
        INC8(OBJ->y_hi[slot]);
    }
    return y;
}

void abi_StepWalkByWorkE0BFC(void)
{
    cpu.y = StepWalkByWorkE0BFC(cpu.x);
}

/*
 * @routine 0BFC:52F TurnAtEdgeOrCount0BFC
 * @run 70:BD2F
 * WHAT IT DOES: Probes the terrain with height 6: with no bit 0 for request $09 or with bit 1 for request $22,
 * restarts the animation in state 5, substate 0; otherwise counts OBJ_WORK_D down and at 0 restarts it in state 4
 * (Stage 07's overlay).
 * HOW: Two ProbeTerrain calls with zProduct1 6; TileHit and the result tested by bit.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
void TurnAtEdgeOrCount0BFC(uint8_t slot, uint8_t column, bool carry)
{
    Probe floor, wall;
    bool turn;

    WR8(ZP->product.mid, 0x06);
    JSR(0xBD38, floor = ProbeTerrain(0x09, slot, column, carry));
    turn = (RD8(LEVEL->tile_hit[0]) & 0x01) == 0;
    if (!turn) {
        probe_exit_shim(floor);                           /* the first probe's C reaches the second's lookup */
        WR8(ZP->product.mid, 0x06);
        JSR(0xBD48, wall = ProbeTerrain(0x22, slot, floor.column, (cpu.p & P_C) != 0));
        turn = (wall.answer & 0x02) != 0;
    }
    if (turn) {
        restart_animation(slot);
        WR8(OBJ->substate[slot], 0);
        WR8(OBJ->state[slot], 0x05);
        return;
    }
    if (DEC8(OBJ->work_d[slot]) == 0) {
        restart_animation(slot);
        WR8(OBJ->state[slot], 0x04);
    }
}

void abi_TurnAtEdgeOrCount0BFC(void)
{
    TurnAtEdgeOrCount0BFC(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 0BFC:56C WalkAwayUntilFar0BFC
 * @run 70:BD6C
 * WHAT IT DOES: Walks a step (StepWalkByWorkE0BFC) with OBJ_WORK_E the opposite of its facing; at $6C or more from
 * the player along X goes to state 2; then checks the ground ahead (TurnAtEdgeOrCount0BFC) (Stage 07's overlay).
 * HOW: The walk, EOR #1, DistanceXToPlayer and a compare, then a jump to $BD2F.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
void WalkAwayUntilFar0BFC(uint8_t slot)
{
    PlayerDistance distance;
    uint8_t column;

    JSR(0xBD6F, column = StepWalkByWorkE0BFC(slot));
    WR8(OBJ->work_e[slot], (uint8_t)(RD8(OBJ->facing_left[slot]) ^ 0x01));
    JSR(0xBD7A, distance = DistanceXToPlayer(slot));
    if (distance.distance >= 0x6C) {
        WR8(OBJ->state[slot], 0x02);
    }
    TurnAtEdgeOrCount0BFC(slot, column, distance.distance >= 0x6C);
}

void abi_WalkAwayUntilFar0BFC(void)
{
    WalkAwayUntilFar0BFC(cpu.x);
}

/*
 * @routine 0BFC:586 ThrowOnFrame47_0BFC
 * @run 70:BD86
 * WHAT IT DOES: Faces the player and plays frame list 2; on a step with carry at frame $47 starts kind $39 at its
 * place in a free slot from $30; at the list's end restarts its animation in state 3, steps OBJ_WORK_F on and sets
 * OBJ_WORK_D to the wait its low two bits pick (Stage 07's overlay).
 * HOW: FacePlayerPlayList0BFC with Y 2; FindFreeSlotFrom30, StartObjectAtPlace; a table read.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
enum {
    ThrowOnFrame47_0BFCWaits = 0xBCBD,   /* OBJ_WORK_D for each turn of OBJ_WORK_F's low two bits: $80, 8, 8, $40 */
};

void ThrowOnFrame47_0BFC(uint8_t slot)
{
    uint8_t y, a, to, turn;
    bool found;
    FrameStep step;

    JSR(0xBD8B, step = FacePlayerPlayList0BFC(slot, 0x02, &y));
    if (step == FRAME_LIST_ENDED) {
        restart_animation(slot);
        WR8(OBJ->state[slot], 0x03);
        INC8(OBJ->work_f[slot]);
        turn = (uint8_t)(RD8(OBJ->work_f[slot]) & 0x03);
        WR8(OBJ->work_d[slot], rd8((uint16_t)(ThrowOnFrame47_0BFCWaits + turn)));
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->frame[slot]) != 0x47) {
        return;
    }
    JSR(0xBD99, to = FindFreeSlotFrom30(&a, &found));
    if (found) {
        JSR(0xBDA0, (void)StartObjectAtPlace(0x39, slot, to));
    }
}

void abi_ThrowOnFrame47_0BFC(void)
{
    ThrowOnFrame47_0BFC(cpu.x);
}

/*
 * @routine 0BFC:5C9 LeapBySubstate0BFC
 * @run 70:BDC9
 * WHAT IT DOES: Runs the step of the object's substate: 0 LeapAfterList0BFC, 1 LandThenSubstate0BFC, 2
 * LandListThenState3_0BFC (Stage 07's overlay).
 * HOW: Twice the substate indexes a word table; a jump through zTemp00/01.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
enum {
    LeapBySubstate0BFCSteps = 0xBDDB,   /* the routine for each substate, low and high byte */
};

void LeapBySubstate0BFC(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, LeapBySubstate0BFCSteps);
}

void abi_LeapBySubstate0BFC(void)
{
    LeapBySubstate0BFC(cpu.x);
}

/*
 * @routine 0BFC:5E1 LeapAfterList0BFC
 * @run 70:BDE1
 * WHAT IT DOES: Faces the player and plays frame list 4; at its end leaps: X speed -2 or +2 by OBJ_WORK_E (by its
 * facing turned when OBJ_START_ARG is not 0), Y speed -3, animation restarted and substate stepped on (Stage 07's
 * overlay).
 * HOW: FacePlayerPlayList0BFC with Y 4; table reads; stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
enum {
    LeapAfterList0BFCSpeeds = 0xBE17,   /* the X speed high byte by direction: -2, +2 */
};

void LeapAfterList0BFC(uint8_t slot)
{
    uint8_t y, way;
    FrameStep step;

    JSR(0xBDE6, step = FacePlayerPlayList0BFC(slot, 0x04, &y));
    if (step != FRAME_LIST_ENDED) {
        return;
    }
    way = RD8(OBJ->work_e[slot]);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(LeapAfterList0BFCSpeeds + way)));
    WR8(OBJ->vy_hi[slot], 0xFD);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    restart_animation(slot);
    INC8(OBJ->substate[slot]);
    if (RD8(OBJ->start_arg[slot]) != 0) {
        way = (uint8_t)(RD8(OBJ->facing_left[slot]) ^ 0x01);
        WR8(OBJ->vx_hi[slot], rd8((uint16_t)(LeapAfterList0BFCSpeeds + way)));
    }
}

void abi_LeapAfterList0BFC(void)
{
    LeapAfterList0BFC(cpu.x);
}

/*
 * @routine 0BFC:624 LandListThenState3_0BFC
 * @run 70:BE24
 * WHAT IT DOES: Faces the player and plays frame list 6; at its end restarts its animation in state 3, substate 0
 * (Stage 07's overlay).
 * HOW: FacePlayerPlayList0BFC with Y 6, then stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
void LandListThenState3_0BFC(uint8_t slot)
{
    uint8_t y;
    FrameStep step;

    JSR(0xBE29, step = FacePlayerPlayList0BFC(slot, 0x06, &y));
    if (step == FRAME_LIST_ENDED) {
        WR8(OBJ->state[slot], 0x03);
        restart_animation(slot);
        WR8(OBJ->substate[slot], 0);
    }
}

void abi_LandListThenState3_0BFC(void)
{
    LandListThenState3_0BFC(cpu.x);
}

/*
 * @routine 0BFD:05F LoadAndStartFollowers0BFD
 * @run 71:C05F
 * WHAT IT DOES: Loads its record; with OBJ_START_ARG below $80 starts that many objects of kind $3C at its place in
 * the slots after it (OBJ_START_ARG $81 up, OBJ_WORK_M its slot, OBJ_WORK_N its slot plus the count), counting
 * OBJ_START_ARG down to 0; then clears bit 7 of OBJ_START_ARG, faces left when its bit 0 is clear, and sets its
 * side speed, a random wait and a random OBJ_WORK_F:OBJ_WORK_G (Stage 07's overlay).
 * HOW: A loop of ClearObjectInY and StartObjectAtPlace; SideStepByArg0BFD, RandomWaitDE0BFD, RandomSpeedFG0BFD.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
 */
void LoadAndStartFollowers0BFD(uint8_t slot)
{
    uint8_t follower, arg;

    load_record(slot, 0xC062);
    if ((RD8(OBJ->start_arg[slot]) & 0x80) == 0) {
        WR8(OBJ->work_m[slot], slot);
        WR8(OBJ->work_n[slot], (uint8_t)(slot + RD8(OBJ->start_arg[slot])));
        follower = (uint8_t)(slot + 1);
        WR8(ZP->temp00, 0x81);
        do {
            JSR(0xC07C, ClearObjectInY(follower));
            JSR(0xC081, (void)StartObjectAtPlace(0x3C, slot, follower));
            WR8(OBJ->start_arg[follower], RD8(ZP->temp00));
            WR8(OBJ->work_m[follower], slot);
            WR8(OBJ->work_n[follower], RD8(OBJ->work_n[slot]));
            INC8(ZP->temp00);
            follower++;
        } while (DEC8(OBJ->start_arg[slot]) != 0);
    }
    arg = (uint8_t)(RD8(OBJ->start_arg[slot]) & 0x7F);
    WR8(OBJ->start_arg[slot], arg);
    WR8(OBJ->facing_left[slot], (uint8_t)((arg & 0x01) ^ 0x01));
    JSR(0xC0AA, SideStepByArg0BFD(slot));
    JSR(0xC0AD, RandomWaitDE0BFD(slot));
    JSR(0xC0B0, RandomSpeedFG0BFD(slot));
}

void abi_LoadAndStartFollowers0BFD(void)
{
    LoadAndStartFollowers0BFD(cpu.x);
}

/*
 * @routine 0BFD:10E CountWaitAndSpeed0BFD
 * @run 71:C10E
 * WHAT IT DOES: Runs both counts of the object: WaitThenState2_0BFD, then CountFGThenState3_0BFD (Stage 07's
 * overlay).
 * HOW: Two calls.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
 */
void CountWaitAndSpeed0BFD(uint8_t slot)
{
    JSR(0xC111, WaitThenState2_0BFD(slot));
    JSR(0xC114, CountFGThenState3_0BFD(slot));
}

void abi_CountWaitAndSpeed0BFD(void)
{
    CountWaitAndSpeed0BFD(cpu.x);
}

/*
 * @routine 0BFD:115 WaitThenState2_0BFD
 * @run 71:C115
 * WHAT IT DOES: With OBJ_WORK_D:OBJ_WORK_E at 0 takes a new random wait (RandomWaitDE0BFD) and restarts its
 * animation in state 2; otherwise counts it down by 1 (Stage 07's overlay).
 * HOW: An ORA test; a 16-bit subtract.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
 */
/* A 16-bit count of two columns taken down by one. */
static void count_down(uint16_t low_column, uint16_t high_column, uint8_t slot)
{
    Sum sum;

    sum = sub_bytes(RD8_IDX(low_column, slot), 0x01, true);
    WR8_IDX(low_column, slot, sum.value);
    sum = sub_bytes(RD8_IDX(high_column, slot), 0x00, sum.carry);
    WR8_IDX(high_column, slot, sum.value);
}

void WaitThenState2_0BFD(uint8_t slot)
{
    uint8_t high;

    high = RD8(OBJ->work_d[slot]);
    if ((high | RD8(OBJ->work_e[slot])) == 0) {
        JSR(0xC120, RandomWaitDE0BFD(slot));
        restart_animation(slot);
        WR8(OBJ->state[slot], 0x02);
        return;
    }
    count_down(COL(OBJ->work_e), COL(OBJ->work_d), slot);
}

void abi_WaitThenState2_0BFD(void)
{
    WaitThenState2_0BFD(cpu.x);
}

/*
 * @routine 0BFD:13E CountFGThenState3_0BFD
 * @run 71:C13E
 * WHAT IT DOES: While its X high byte is 0, counts OBJ_WORK_F:OBJ_WORK_G down by 1; at 0 takes a new random value
 * (RandomSpeedFG0BFD) and restarts its animation in state 3, substate 0 (Stage 07's overlay).
 * HOW: A test of X high; an ORA test; a 16-bit subtract.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
 */
void CountFGThenState3_0BFD(uint8_t slot)
{
    uint8_t high;

    if (RD8(OBJ->x_hi[slot]) != 0) {
        return;
    }
    high = RD8(OBJ->work_f[slot]);
    if ((high | RD8(OBJ->work_g[slot])) == 0) {
        JSR(0xC14E, RandomSpeedFG0BFD(slot));
        restart_animation(slot);
        WR8(OBJ->substate[slot], 0);
        WR8(OBJ->state[slot], 0x03);
        return;
    }
    count_down(COL(OBJ->work_g), COL(OBJ->work_f), slot);
}

void abi_CountFGThenState3_0BFD(void)
{
    CountFGThenState3_0BFD(cpu.x);
}

/*
 * @routine 0BFD:1A4 ThrowBySubstate0BFD
 * @run 71:C1A4
 * WHAT IT DOES: Runs the step of the object's substate: 0 PickThrow0BFD, 1 ThrowKindByPick0BFD, 2
 * ListByPickAndJ0BFD, 3 RepeatOrStand0BFD (Stage 07's overlay).
 * HOW: Twice the substate indexes a word table; a jump through zTemp00/01.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
enum {
    ThrowBySubstate0BFDSteps = 0xC1B6,   /* the routine for each substate, low and high byte */
};

void ThrowBySubstate0BFD(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, ThrowBySubstate0BFDSteps);
}

void abi_ThrowBySubstate0BFD(void)
{
    ThrowBySubstate0BFD(cpu.x);
}

/*
 * @routine 0BFD:330 LaunchFlyByState0BFD
 * @run 71:C330
 * WHAT IT DOES: Runs the step of the object's state: 0 LaunchWithKind3F0BFD, 1 WaitThenBoxOn0BFD, 2
 * FlyByListWorkD0BFD (Stage 07's overlay).
 * HOW: Twice the state indexes a word table; a jump through zTemp00/01.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
enum {
    LaunchFlyByState0BFDSteps = 0xC342,   /* the routine for each state, low and high byte */
};

void LaunchFlyByState0BFD(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, LaunchFlyByState0BFDSteps);
}

void abi_LaunchFlyByState0BFD(void)
{
    LaunchFlyByState0BFD(cpu.x);
}

/*
 * @routine 0BFD:410 ByStateThenFollowY0BFD
 * @run 71:C410
 * WHAT IT DOES: Runs its state's step (BoxedByState0BFD), then takes its owner's Y (FollowOwnerY0BFD) (Stage 07's
 * overlay).
 * HOW: A call, then a jump to $C3C0.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
void ByStateThenFollowY0BFD(uint8_t slot)
{
    JSR(0xC413, BoxedByState0BFD(slot));
    FollowOwnerY0BFD(cpu.x);                              /* X as the state's handler left it */
}

void abi_ByStateThenFollowY0BFD(void)
{
    ByStateThenFollowY0BFD(cpu.x);
}

/*
 * @routine 0BFD:416 BoxedByState0BFD
 * @run 71:C416
 * WHAT IT DOES: Runs the step of the object's state: 0 StartWithKind3FAtOne0BFD, 1 CountSoundBoxOn0BFD, 2
 * AnimateBoxedTimed0BFD (Stage 07's overlay).
 * HOW: Twice the state indexes a word table; a jump through zTemp00/01.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
enum {
    BoxedByState0BFDSteps = 0xC428,   /* the routine for each state, low and high byte */
};

void BoxedByState0BFD(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, BoxedByState0BFDSteps);
}

void abi_BoxedByState0BFD(void)
{
    BoxedByState0BFD(cpu.x);
}

/*
 * @routine 0BFD:465 CountSoundBoxOn0BFD
 * @run 71:C465
 * WHAT IT DOES: Counts OBJ_WORK_E down; at 0 sounds $26, sets OBJ_WORK_E to $40 and OBJ_HITBOX_ON to 2, and steps
 * the state on (Stage 07's overlay).
 * HOW: DEC, SoundCommand, stores.
 * WAITS: no.
 * Entry: X the object; Y as the caller set it. Exit: X kept; no caller reads more.
 */
void CountSoundBoxOn0BFD(uint8_t slot, uint8_t y)
{
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    JSR(0xC46F, (void)SoundCommand(0x26, slot, y));
    WR8(OBJ->work_e[slot], 0x40);
    WR8(OBJ->hitbox_on[slot], 0x02);
    INC8(OBJ->state[slot]);
}

void abi_CountSoundBoxOn0BFD(void)
{
    CountSoundBoxOn0BFD(cpu.x, cpu.y);
}

/*
 * @routine 0BFD:543 ShiftAngleTrail0BFD
 * @run 71:C543
 * WHAT IT DOES: Takes state 4 when hit (State4SoundWhenHit0BFD), marks its parts by its blink
 * (MarkPartsByBlink0BFD) and runs its state's step (ChainByState0BFD); then shifts the overlay's 128-byte trail at
 * $C5F7 back by one and puts OBJ_WORK_D plus $80 in its first byte (Stage 07's overlay).
 * HOW: Three calls; a copy loop by Y from $7F down to 1; an add and a store.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
 */
enum {
    ShiftAngleTrail0BFDTrail = 0xC5F6,   /* the trail of past angles at $C5F7 to $C676, newest first; read from $C5F6 by Y 1 to $7F */
};

void ShiftAngleTrail0BFD(uint8_t slot, uint8_t y)
{
    uint8_t i;

    JSR(0xC546, State4SoundWhenHit0BFD(slot, y));
    JSR(0xC549, MarkPartsByBlink0BFD(slot));
    JSR(0xC54C, ChainByState0BFD(slot));
    slot = cpu.x;                                         /* X as the state's handler left it */
    for (i = 0x7F; i != 0; i--) {
        wr8((uint16_t)(ShiftAngleTrail0BFDTrail + 1 + i), rd8((uint16_t)(ShiftAngleTrail0BFDTrail + i)));
    }
    wr8(ShiftAngleTrail0BFDTrail + 1, (uint8_t)(RD8(OBJ->work_d[slot]) + 0x80));
}

void abi_ShiftAngleTrail0BFD(void)
{
    ShiftAngleTrail0BFD(cpu.x, cpu.y);
}

/*
 * @routine 0BFD:5AA ChainByState0BFD
 * @run 71:C5AA
 * WHAT IT DOES: Runs the step of the object's state: 0 StartNineLinks0BFD, 1 SwayByRowStep0BFD, 2
 * StartKindC2ThenState1_0BFD, 3 DragThenBySubstate0BFD, 4 CollapseAndClear0BFE (Stage 07's overlay).
 * HOW: Twice the state indexes a word table; a jump through zTemp00/01.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
enum {
    ChainByState0BFDSteps = 0xC5BC,   /* the routine for each state, low and high byte */
};

void ChainByState0BFD(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ChainByState0BFDSteps);
}

void abi_ChainByState0BFD(void)
{
    ChainByState0BFD(cpu.x);
}

/*
 * @routine 0BFD:677 SwayByRowStep0BFD
 * @run 71:C677
 * WHAT IT DOES: Takes its next state on its timer, drags its chain, eases its speed and scales the cosine by its
 * row; adds the scaled cosine to OBJ_WORK_D:OBJ_WORK_E and the row's other word to OBJ_WORK_K:OBJ_WORK_L; when that
 * add carries out, picks a row 0 to 3 at random into OBJ_WORK_M and clears OBJ_WORK_D, E, K and L (Stage 07's
 * overlay).
 * HOW: NextStateOnTimer0BFD, DragChainAndMove0BFD, EaseWorkFToTarget0BFD, ScaleByLinkRow0BFD; 16-bit adds of
 * zProduct and zMultiplier; NextRandom.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
 */
/* A 16-bit step in zero page added to two columns, low byte first; the carry out of the high byte. */
static bool add_step(uint16_t low_column, uint16_t high_column, uint8_t slot, uint16_t step_low, uint16_t step_high)
{
    uint8_t value;
    Sum sum;

    value = RD8_IDX(low_column, slot);
    sum = add_bytes(value, rd8(step_low), false);
    WR8_IDX(low_column, slot, sum.value);
    value = RD8_IDX(high_column, slot);
    sum = add_bytes(value, rd8(step_high), sum.carry);
    WR8_IDX(high_column, slot, sum.value);
    return sum.carry;
}

void SwayByRowStep0BFD(uint8_t slot)
{
    RandomResult random;
    bool wrapped;

    JSR(0xC67A, NextStateOnTimer0BFD(slot));
    JSR(0xC67D, DragChainAndMove0BFD(slot));
    JSR(0xC680, EaseWorkFToTarget0BFD(slot));
    JSR(0xC683, ScaleByLinkRow0BFD(slot));
    (void)add_step(COL(OBJ->work_e), COL(OBJ->work_d), slot, ADDR_OF(ZP->product.mid), ADDR_OF(ZP->product.hi));
    wrapped = add_step(COL(OBJ->work_l), COL(OBJ->work_k), slot, ADDR_OF(ZP->multiplier.lo),
                       ADDR_OF(ZP->multiplier.hi));
    if (!wrapped) {
        return;
    }
    JSR(0xC6AA, random = NextRandom());
    WR8(OBJ->work_m[slot], (uint8_t)(random.value & 0x03));
    WR8(OBJ->work_d[slot], 0);
    WR8(OBJ->work_e[slot], 0);
    WR8(OBJ->work_k[slot], 0);
    WR8(OBJ->work_l[slot], 0);
}

void abi_SwayByRowStep0BFD(void)
{
    SwayByRowStep0BFD(cpu.x);
}

/*
 * @routine 0BFD:7EE DragThenBySubstate0BFD
 * @run 71:C7EE
 * WHAT IT DOES: Drags its chain and eases its speed, then runs the step of its substate: 0 AimOrBackToState1_0BFE,
 * 1 TurnToZeroBy2_0BFE, 2 TimedAimSound0BFE, 3 TurnTowardWorkH0BFE, 4 TurnToZeroThenState1_0BFE (Stage 07's
 * overlay).
 * HOW: DragChainAndMove0BFD, EaseWorkFToTarget0BFD; twice the substate indexes a word table.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
enum {
    DragThenBySubstate0BFDSteps = 0xC806,   /* the routine for each substate, low and high byte */
};

void DragThenBySubstate0BFD(uint8_t slot)
{
    JSR(0xC7F1, DragChainAndMove0BFD(slot));
    JSR(0xC7F4, EaseWorkFToTarget0BFD(slot));
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, DragThenBySubstate0BFDSteps);
}

void abi_DragThenBySubstate0BFD(void)
{
    DragThenBySubstate0BFD(cpu.x);
}

/*
 * @routine 0BFE:010 AimOrBackToState1_0BFE
 * @run 71:C810
 * WHAT IT DOES: With the angle from its ninth link to the player $50 to $AF, puts the nine links in state 2, sets
 * OBJ_WORK_I to $60 and steps the substate on; otherwise goes back to state 1 (Stage 07's overlay).
 * HOW: AngleFromNinthToPlayer0BFD, two compares, SetNineAfterToState2_0BFE.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
void AimOrBackToState1_0BFE(uint8_t slot)
{
    AngleExit angle;

    JSR(0xC813, angle = AngleFromNinthToPlayer0BFD(slot, &slot));
    if (angle.a >= 0x50 && angle.a < 0xB0) {
        cpu.x = slot;
        JSR(0xC81E, SetNineAfterToState2_0BFE(slot));
        WR8(OBJ->work_i[slot], 0x60);
        INC8(OBJ->substate[slot]);
        return;
    }
    WR8(OBJ->state[slot], 0x01);
}

void abi_AimOrBackToState1_0BFE(void)
{
    AimOrBackToState1_0BFE(cpu.x);
}

/*
 * @routine 0BFE:061 TimedAimSound0BFE
 * @run 71:C861
 * WHAT IT DOES: Counts OBJ_WORK_I down; at 0 aims its links at the player (AimNineLinksAtPlayer0BFE), sounds $B0,
 * sets OBJ_WORK_I to $30 and steps the substate on (Stage 07's overlay).
 * HOW: DEC, the call, SoundCommand, stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
void TimedAimSound0BFE(uint8_t slot)
{
    uint8_t y;

    if (DEC8(OBJ->work_i[slot]) != 0) {
        return;
    }
    JSR(0xC869, y = AimNineLinksAtPlayer0BFE(slot, &slot));
    JSR(0xC86E, (void)SoundCommand(0xB0, slot, y));
    WR8(OBJ->work_i[slot], 0x30);
    INC8(OBJ->substate[slot]);
}

void abi_TimedAimSound0BFE(void)
{
    TimedAimSound0BFE(cpu.x);
}

/*
 * @routine 0BFE:077 AimNineLinksAtPlayer0BFE
 * @run 71:C877
 * WHAT IT DOES: Takes the angle from its ninth link to the player, held to $50 to $B0 and rounded down to a
 * multiple of 8, into OBJ_WORK_H of the object and of the nine slots after it (Stage 07's overlay).
 * HOW: AngleFromNinthToPlayer0BFD, ClampA50ToB0_0BFE, AND #$F8; a store loop.
 * WAITS: no.
 * Entry: X the object. Exit: X as AngleFromNinthToPlayer0BFD reloads it; Y the slot after the ninth link.
 */
uint8_t AimNineLinksAtPlayer0BFE(uint8_t slot, uint8_t *exit_x)
{
    AngleExit angle;
    uint8_t aim, link;

    JSR(0xC87A, angle = AngleFromNinthToPlayer0BFD(slot, &slot));
    cpu.a = angle.a;
    JSR(0xC87D, cpu.a = ClampA50ToB0_0BFE(cpu.a));      /* the angle in and out in A */
    aim = (uint8_t)(cpu.a & 0xF8);
    WR8(OBJ->work_h[slot], aim);
    WR8(ZP->temp00, aim);
    link = (uint8_t)(slot + 1);
    WR8(ZP->temp01, 0x09);
    do {
        WR8(OBJ->work_h[link], RD8(ZP->temp00));
        link++;
    } while (DEC8(ZP->temp01) != 0);
    *exit_x = slot;
    return link;
}

void abi_AimNineLinksAtPlayer0BFE(void)
{
    uint8_t x;
    uint8_t y = AimNineLinksAtPlayer0BFE(cpu.x, &x);

    cpu.x = x;
    cpu.y = y;
}

/*
 * @routine 0BFE:0EC CollapseAndClear0BFE
 * @run 71:C8EC
 * WHAT IT DOES: In substate 0 puts the nine links in state 3, sets frame $78 and OBJ_WORK_O $60, takes the hit box
 * off and sets X speed 0 and Y speed -$400; then counts OBJ_WORK_O down, dropping pieces on its counts
 * (PieceOnCount0BFE) and falling, and removes itself at 0 (Stage 07's overlay).
 * HOW: SetNineAfterToState3_0BFE and stores; DEC, ApplyGravityUnlimited, ApplyVelocity, ClearObject.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
void CollapseAndClear0BFE(uint8_t slot)
{
    if (RD8(OBJ->substate[slot]) == 0) {
        cpu.x = slot;
        JSR(0xC8F4, SetNineAfterToState3_0BFE(slot));
        WR8(OBJ->frame[slot], 0x78);
        WR8(OBJ->work_o[slot], 0x60);
        WR8(OBJ->hitbox_on[slot], 0);
        WR8(OBJ->vx_hi[slot], 0);
        WR8(OBJ->vx_lo[slot], 0);
        WR8(OBJ->vy_hi[slot], 0xFC);
        WR8(OBJ->vy_lo[slot], 0);
        INC8(OBJ->substate[slot]);
        return;
    }
    if (DEC8(OBJ->work_o[slot]) == 0) {
        ClearObject(slot);
        return;
    }
    JSR(0xC91E, PieceOnCount0BFE(slot));
    JSR(0xC921, (void)ApplyGravityUnlimited(slot));
    (void)ApplyVelocity(slot);
}

void abi_CollapseAndClear0BFE(void)
{
    CollapseAndClear0BFE(cpu.x);
}

/*
 * @routine 0BFE:169 LinkByState0BFE
 * @run 71:C969
 * WHAT IT DOES: Runs the step of the object's state: 0 loads its record, 1 AimLinkFromBuffer0BFE, 2
 * EaseThenBySubstate0BFE, 3 LaunchLandBySubstate0BFE (Stage 07's overlay).
 * HOW: Twice the state indexes a word table; a jump through zTemp00/01.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
enum {
    LinkByState0BFESteps = 0xC97B,   /* the routine for each state, low and high byte */
};

void LinkByState0BFE(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, LinkByState0BFESteps);
}

void abi_LinkByState0BFE(void)
{
    LinkByState0BFE(cpu.x);
}

/*
 * @routine 0BFE:264 LaunchLandBySubstate0BFE
 * @run 71:CA64
 * WHAT IT DOES: Runs the step of the object's substate: 0 LaunchByStep0BFE, 1 LandOrClearLow0BFE, 2
 * FlickerThenBecomeL0BFE (Stage 07's overlay).
 * HOW: Twice the substate indexes a word table; a jump through zTemp00/01.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
enum {
    LaunchLandBySubstate0BFESteps = 0xCA76,   /* the routine for each substate, low and high byte */
};

void LaunchLandBySubstate0BFE(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, LaunchLandBySubstate0BFESteps);
}

void abi_LaunchLandBySubstate0BFE(void)
{
    LaunchLandBySubstate0BFE(cpu.x);
}

/*
 * @routine 0BFE:313 ShotByState0BFE
 * @run 71:CB13
 * WHAT IT DOES: Runs the step of the object's state: 0 LoadRecordWorkF8E9_0BFE, 1 StepDownOwnerChain0BFE, 2
 * ShotFromOwner0BFE, 3 FlyUntilOutside0BFE (Stage 07's overlay).
 * HOW: Twice the state indexes a word table; a jump through zTemp00/01.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
enum {
    ShotByState0BFESteps = 0xCB25,   /* the routine for each state, low and high byte */
};

void ShotByState0BFE(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ShotByState0BFESteps);
}

void abi_ShotByState0BFE(void)
{
    ShotByState0BFE(cpu.x);
}

/*
 * @routine 0BFE:422 FaceHitThenByState0BFE
 * @run 71:CC22
 * WHAT IT DOES: Steps OBJ_WORK_G on, faces the player in the states that do so, takes state 6 when hit, then runs
 * the step of its state: 0 StartKind47Next0BFE, 1 LandThenNearPlayer0BFE, 2 ListThenBoxOn0BFE, 3
 * AdvanceUntilNear0BFE, 4 BackOffUntilFar0BFE, 5 AttackBySubstate0BFE, 6 WakeTurnBySubstate0BFE (Stage 07's
 * overlay).
 * HOW: INC; FacePlayerInStates0BFE, State6SoundWhenHit0BFE; twice the state indexes a word table.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
enum {
    FaceHitThenByState0BFESteps = 0xCC3D,   /* the routine for each state, low and high byte */
};

void FaceHitThenByState0BFE(uint8_t slot)
{
    uint8_t y;

    INC8(OBJ->work_g[slot]);
    JSR(0xCC28, y = FacePlayerInStates0BFE(slot));
    JSR(0xCC2B, State6SoundWhenHit0BFE(slot, y));
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, FaceHitThenByState0BFESteps);
}

void abi_FaceHitThenByState0BFE(void)
{
    FaceHitThenByState0BFE(cpu.x);
}

/*
 * @routine 0BFE:4C9 AdvanceUntilNear0BFE
 * @run 71:CCC9
 * WHAT IT DOES: Steps while landed with OBJ_WORK_E its facing; within $54 of the player along X goes to state 4,
 * otherwise goes on to DodgeOrCountToState5_0BFE (Stage 07's overlay).
 * HOW: StepWhileLanded0BFE, DistanceXToPlayer and a compare.
 * WAITS: no.
 * Entry: X the object; Y as the caller set it, for StepWhileLanded0BFE. Exit: X kept; no caller reads more.
 */
void AdvanceUntilNear0BFE(uint8_t slot, uint8_t y)
{
    PlayerDistance distance;

    JSR(0xCCCC, StepWhileLanded0BFE(slot, y));
    WR8(OBJ->work_e[slot], RD8(OBJ->facing_left[slot]));
    JSR(0xCCD5, distance = DistanceXToPlayer(slot));
    if (distance.distance >= 0x54) {
        DodgeOrCountToState5_0BFE(slot);
        return;
    }
    WR8(OBJ->state[slot], 0x04);
}

void abi_AdvanceUntilNear0BFE(void)
{
    AdvanceUntilNear0BFE(cpu.x, cpu.y);
}

/*
 * @routine 0BFE:50F DodgeOrCountToState5_0BFE
 * @run 71:CD0F
 * WHAT IT DOES: When the player is in state 3 and the sign of his X speed equals the object's OBJ_FACING_LEFT,
 * restarts its animation in state 5, substate 8; otherwise counts OBJ_WORK_H down and at 0 restarts it in state 5,
 * substate 0 (Stage 07's overlay).
 * HOW: Slot 0's state and X speed bit 7 rolled to bit 0; a compare; DEC.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
void DodgeOrCountToState5_0BFE(uint8_t slot)
{
    uint8_t player_left;

    if (RD8(OBJ->state[0]) == 0x03) {
        player_left = (uint8_t)(RD8(OBJ->vx_hi[0]) >> 7);
        if (player_left == RD8(OBJ->facing_left[slot])) {
            restart_animation(slot);
            WR8(OBJ->state[slot], 0x05);
            WR8(OBJ->substate[slot], 0x08);
            return;
        }
    }
    if (DEC8(OBJ->work_h[slot]) == 0) {
        restart_animation(slot);
        WR8(OBJ->state[slot], 0x05);
        WR8(OBJ->substate[slot], 0);
    }
}

void abi_DodgeOrCountToState5_0BFE(void)
{
    DodgeOrCountToState5_0BFE(cpu.x);
}

/*
 * @routine 0BFE:547 BackOffUntilFar0BFE
 * @run 71:CD47
 * WHAT IT DOES: Steps while landed with OBJ_WORK_E the opposite of its facing; at $6C or more from the player along
 * X goes to state 3, otherwise goes on to DodgeOrCountToState5_0BFE (Stage 07's overlay).
 * HOW: StepWhileLanded0BFE, EOR #1, DistanceXToPlayer and a compare.
 * WAITS: no.
 * Entry: X the object; Y as the caller set it, for StepWhileLanded0BFE. Exit: X kept; no caller reads more.
 */
void BackOffUntilFar0BFE(uint8_t slot, uint8_t y)
{
    PlayerDistance distance;

    JSR(0xCD4A, StepWhileLanded0BFE(slot, y));
    WR8(OBJ->work_e[slot], (uint8_t)(RD8(OBJ->facing_left[slot]) ^ 0x01));
    JSR(0xCD55, distance = DistanceXToPlayer(slot));
    if (distance.distance < 0x6C) {
        DodgeOrCountToState5_0BFE(slot);
        return;
    }
    WR8(OBJ->state[slot], 0x03);
}

void abi_BackOffUntilFar0BFE(void)
{
    BackOffUntilFar0BFE(cpu.x, cpu.y);
}

/*
 * @routine 0BFE:562 AttackBySubstate0BFE
 * @run 71:CD62
 * WHAT IT DOES: Runs the step of the object's substate: 0 PickPhaseOfFour0BFE, 1 SetFrame89Wait28_0BFE, 2
 * HoldFrame89ThenLeapBack0BFE, 3 BackSlideListA0BFE, 4 BackSlideListB0BFE, 5 JumpAtPlayer0BFE, 6
 * FrameBySignLand0BFE, 7 and $0A ListThenState3_0BFE, 8 HopAtPlayer0BFE, 9 LandFrontColumn0BFE (Stage 07's
 * overlay).
 * HOW: Twice the substate indexes a word table; a jump through zTemp00/01.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
enum {
    AttackBySubstate0BFESteps = 0xCD74,   /* the routine for each substate, low and high byte */
};

void AttackBySubstate0BFE(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, AttackBySubstate0BFESteps);
}

void abi_AttackBySubstate0BFE(void)
{
    AttackBySubstate0BFE(cpu.x);
}

/*
 * @routine 0BFE:5B6 HoldFrame89ThenLeapBack0BFE
 * @run 71:CDB6
 * WHAT IT DOES: Shows frame $89, lands in place and counts OBJ_WORK_D down; within $30 of the player takes a speed
 * away from him by its facing into OBJ_WORK_I:OBJ_WORK_J and substate 3 or 4 by bit 1 of its Y; at 0 goes to state
 * 3, substate 0 (Stage 07's overlay).
 * HOW: SlideByFacing0BFE, the X speed cleared, DEC, DistanceXToPlayer; a word table by twice the facing.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
 */
enum {
    HoldFrame89ThenLeapBack0BFESpeeds = 0xCDF7,   /* the X speed for each facing, low byte (OBJ_WORK_J) then high (OBJ_WORK_I): -$2C0, +$2C0 */
};

void HoldFrame89ThenLeapBack0BFE(uint8_t slot)
{
    PlayerDistance distance;
    uint8_t facing;

    WR8(OBJ->frame[slot], 0x89);
    JSR(0xCDBE, SlideByFacing0BFE(slot));
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    if (DEC8(OBJ->work_d[slot]) == 0) {
        WR8(OBJ->state[slot], 0x03);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    JSR(0xCDCC, distance = DistanceXToPlayer(slot));
    if (distance.distance >= 0x30) {
        return;
    }
    facing = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    WR8(OBJ->work_i[slot], rd8((uint16_t)(HoldFrame89ThenLeapBack0BFESpeeds + 1 + facing)));
    WR8(OBJ->work_j[slot], rd8((uint16_t)(HoldFrame89ThenLeapBack0BFESpeeds + facing)));
    WR8(OBJ->substate[slot], (uint8_t)(((RD8(OBJ->y_lo[slot]) >> 1) & 0x01) + 0x03));
}

void abi_HoldFrame89ThenLeapBack0BFE(void)
{
    HoldFrame89ThenLeapBack0BFE(cpu.x);
}

/*
 * @routine 0BFE:612 BackSlideListA0BFE
 * @run 71:CE12
 * WHAT IT DOES: Slides and slows (SlideAndSlow0BFE) and plays the frame list at $CE2B; at its end goes to state 4,
 * substate 0 (Stage 07's overlay).
 * HOW: The call, StepObjectFrames, stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
/* The back slide: slides and slows, steps the list, and at its end goes to state 4. */
static void back_slide(uint8_t slot, uint8_t y, uint16_t list, uint16_t slide_ret, uint16_t step_ret)
{
    uint8_t exit_y = 0;
    FrameStep step;

    JSR(slide_ret, SlideAndSlow0BFE(slot, y));
    WR8(ZP->temp10, (uint8_t)list);
    WR8(ZP->temp11, (uint8_t)(list >> 8));
    JSR(step_ret, step = StepObjectFrames(slot, &exit_y));
    if (step == FRAME_LIST_ENDED) {
        WR8(OBJ->state[slot], 0x04);
        WR8(OBJ->substate[slot], 0);
    }
}

void BackSlideListA0BFE(uint8_t slot, uint8_t y)
{
    back_slide(slot, y, 0xCE2B, 0xCE15, 0xCE20);
}

void abi_BackSlideListA0BFE(void)
{
    BackSlideListA0BFE(cpu.x, cpu.y);
}

/*
 * @routine 0BFE:66A BackSlideListB0BFE
 * @run 71:CE6A
 * WHAT IT DOES: Slides and slows (SlideAndSlow0BFE) and plays the frame list at $CE83; at its end goes to state 4,
 * substate 0 (Stage 07's overlay).
 * HOW: The call, StepObjectFrames, stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
void BackSlideListB0BFE(uint8_t slot, uint8_t y)
{
    back_slide(slot, y, 0xCE83, 0xCE6D, 0xCE78);
}

void abi_BackSlideListB0BFE(void)
{
    BackSlideListB0BFE(cpu.x, cpu.y);
}

/*
 * @routine 0BFE:76B WakeTurnBySubstate0BFE
 * @run 71:CF6B
 * WHAT IT DOES: Runs the step of the object's substate: 0 HitBoxOffWait40_0BFE, 1 LandListThenWakeNext0BFE, 2
 * TurnDownTimed0BFE, 3 TurnUpTimed0BFE (Stage 07's overlay).
 * HOW: Twice the substate indexes a word table; a jump through zTemp00/01.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
enum {
    WakeTurnBySubstate0BFESteps = 0xCF7D,   /* the routine for each substate, low and high byte */
};

void WakeTurnBySubstate0BFE(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, WakeTurnBySubstate0BFESteps);
}

void abi_WakeTurnBySubstate0BFE(void)
{
    WakeTurnBySubstate0BFE(cpu.x);
}

/*
 * @routine 0BFF:084 LoadRecordFrameByArg0BFF
 * @run 71:D084
 * WHAT IT DOES: In state 0 loads the object's record and sets its frame to OBJ_START_ARG and its sprite set to 6
 * (Stage 07's overlay).
 * HOW: A test of the state, LoadObjectRecord, two stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
void LoadRecordFrameByArg0BFF(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) != 0) {
        return;
    }
    load_record(slot, 0xD08C);
    WR8(OBJ->frame[slot], RD8(OBJ->start_arg[slot]));
    WR8(OBJ->sprite_set[slot], 0x06);
}

void abi_LoadRecordFrameByArg0BFF(void)
{
    LoadRecordFrameByArg0BFF(cpu.x);
}

/*
 * @routine 0BFF:098 BreakWallByState0BFF
 * @run 71:D098
 * WHAT IT DOES: Runs the step of the object's state: 0 LoadRecordDrawTiles09_0BFF, 1 BreakWallOnHit0BFF (Stage 07's
 * overlay).
 * HOW: Twice the state indexes a word table; a jump through zTemp00/01.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
enum {
    BreakWallByState0BFFSteps = 0xD0AA,   /* the routine for each state, low and high byte */
};

void BreakWallByState0BFF(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, BreakWallByState0BFFSteps);
}

void abi_BreakWallByState0BFF(void)
{
    BreakWallByState0BFF(cpu.x);
}

/*
 * @routine 0BFF:10C LoadRecordInState0_0BFF
 * @run 71:D10C
 * WHAT IT DOES: In state 0 loads the object's record (Stage 07's overlay).
 * HOW: A test of the state, LoadObjectRecord.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
void LoadRecordInState0_0BFF(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xD114);
    }
}

void abi_LoadRecordInState0_0BFF(void)
{
    LoadRecordInState0_0BFF(cpu.x);
}

/*
 * @routine 0BFF:28A StoodOnThenSink0BFF
 * @run 71:D28A
 * WHAT IT DOES: In state 0 loads its record with sprite set 6 and frame $11; in state 1, once the player stands on
 * it (StandOnUnlessSide2_0BFF), sets OBJ_WORK_D $20, records its event and steps on; in state 2 counts OBJ_WORK_D
 * down to the next state; in state 3 speeds down by $14 a frame until its Y low is $BA, then moves at Y speed $40;
 * in state 4, from Y low $C2, removes itself when its Y high is not 0, else flips its frame between $11 and 0; from
 * state 1 on it keeps the player's contact each frame (Stage 07's overlay).
 * HOW: A chain of DEC tests of the state; RecordObjectEvent; a 16-bit add to Y speed; ApplyVelocity; ends in
 * ClearCarry0BFF.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
 */
/* JSR StandOnUnlessSide2_0BFF; whether the player stands on the object. */
static bool stood_on(uint8_t slot, uint16_t ret)
{
    SideResult sides;
    ContactArm contact;
    bool stands;

    JSR(ret, stands = StandOnUnlessSide2_0BFF(slot, &sides, &contact));
    return stands;
}

void StoodOnThenSink0BFF(uint8_t slot)
{
    uint8_t state, stored, event, byte;
    Sum sum;

    state = RD8(OBJ->state[slot]);
    if (state == 0) {
        load_record(slot, 0xD292);
        WR8(OBJ->sprite_set[slot], 0x06);
        WR8(OBJ->frame[slot], 0x11);
    } else if (state == 1) {
        if (stood_on(slot, 0xD2A3)) {
            WR8(OBJ->work_d[slot], 0x20);
            JSR(0xD2AD, (void)RecordObjectEvent(slot, &stored, &event, &byte));
            INC8(OBJ->state[slot]);
        }
    } else if (state == 2) {
        (void)stood_on(slot, 0xD2B7);
        if (DEC8(OBJ->work_d[slot]) == 0) {
            INC8(OBJ->state[slot]);
        }
    } else if (state == 3) {
        (void)stood_on(slot, 0xD2C6);
        sum = add_bytes(RD8(OBJ->vy_lo[slot]), 0x14, false);
        WR8(OBJ->vy_lo[slot], sum.value);
        if (sum.carry) {
            INC8(OBJ->vy_hi[slot]);
        }
        JSR(0xD2D7, (void)ApplyVelocity(slot));
        if (RD8(OBJ->y_lo[slot]) >= 0xBA) {
            INC8(OBJ->state[slot]);
            WR8(OBJ->vy_lo[slot], 0x40);
            WR8(OBJ->vy_hi[slot], 0);
        }
    } else {
        (void)stood_on(slot, 0xD2ED);
        JSR(0xD2F0, (void)ApplyVelocity(slot));
        if (RD8(OBJ->y_lo[slot]) < 0xC2) {
            return;
        }
        if (RD8(OBJ->y_hi[slot]) != 0) {
            ClearObject(slot);
            return;
        }
        WR8(OBJ->frame[slot], (uint8_t)(RD8(OBJ->frame[slot]) ^ 0x11));
        (void)ClearCarry0BFF();                           /* runs on into $D307 */
    }
}

void abi_StoodOnThenSink0BFF(void)
{
    StoodOnThenSink0BFF(cpu.x);
}

/*
 * @routine 0BFF:451 SecretWallByState0BFF
 * @run 71:D451
 * WHAT IT DOES: Runs the step of the object's state: 0 LoadRecordScreenY0BFF, 1 SecretWallOnHit0BFF, 2
 * StateOnWhenField85Is2_0BFF, 3 StateOnAndMarkField8C0BFF, 4 StateOnUnlessField8CSet0BFF, 5 steps the state on, 6
 * does nothing (Stage 07's overlay).
 * HOW: Twice the state indexes a word table; a jump through zTemp00/01.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
enum {
    SecretWallByState0BFFSteps = 0xD463,   /* the routine for each state, low and high byte */
};

void SecretWallByState0BFF(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, SecretWallByState0BFFSteps);
}

void abi_SecretWallByState0BFF(void)
{
    SecretWallByState0BFF(cpu.x);
}

/*
 * @routine 0BFF:4B7 StateOnWhenField85Is2_0BFF
 * @run 71:D4B7
 * WHAT IT DOES: Steps the object's state on when zField85 is 2 (Stage 07's overlay).
 * HOW: A compare, then INC or a jump to the RTS at $D4CA.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
void StateOnWhenField85Is2_0BFF(uint8_t slot)
{
    if (RD8(ZP->field85) == 0x02) {
        INC8(OBJ->state[slot]);
    }
}

void abi_StateOnWhenField85Is2_0BFF(void)
{
    StateOnWhenField85Is2_0BFF(cpu.x);
}

/*
 * @routine 0BFF:4CA ReturnFromStep0BFF
 * @run 71:D4CA
 * WHAT IT DOES: Returns at once: the RTS that ends StateOnAndMarkField8C0BFF, which the steps beside it jump to
 * when they do nothing (Stage 07's overlay).
 * HOW: RTS.
 * WAITS: no.
 * Entry: nothing. Exit: nothing changed.
 */
void ReturnFromStep0BFF(void)
{
}

void abi_ReturnFromStep0BFF(void)
{
    ReturnFromStep0BFF();
}

/*
 * @routine 0BFF:4CB StateOnUnlessField8CSet0BFF
 * @run 71:D4CB
 * WHAT IT DOES: Steps the object's state on unless zField8C bit 7 is set (Stage 07's overlay).
 * HOW: A test of N, then INC or a jump to the RTS at $D4CA.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
void StateOnUnlessField8CSet0BFF(uint8_t slot)
{
    if ((RD8(ZP->field8c) & 0x80) == 0) {
        INC8(OBJ->state[slot]);
    }
}

void abi_StateOnUnlessField8CSet0BFF(void)
{
    StateOnUnlessField8CSet0BFF(cpu.x);
}

/*
 * @routine 0BFF:4D3 AnimateTilesByScroll0BFF
 * @run 71:D4D3
 * WHAT IT DOES: In state 0 loads its record; each frame takes scroll layer 1's X less this frame's step, and copies
 * the VRAM rows picked by its high byte, rounded by the low byte's bit 7, plus 8 and held to 0 to $1F
 * (CopyEightVramRows0BFF), so the tiles follow the scroll (Stage 07's overlay).
 * HOW: A 16-bit subtract of ScrollStepX from the scroll's X (index 1), ASL and ADC #8, AND #$1F, the call.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
 */
void AnimateTilesByScroll0BFF(uint8_t slot)
{
    Sum low, high;
    uint8_t phase;
    bool carry;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xD4DB);
    }
    low = sub_bytes(RD8(SCROLL->x_frac[1]), RD8(SCROLLE->step_x_lo[1]), true);
    WR8(ZP->temp00, low.value);
    high = sub_bytes(RD8(SCROLL->x_lo[1]), RD8(SCROLLE->step_x_hi[1]), low.carry);
    WR8(ZP->temp01, high.value);
    carry = ASL8(ZP->temp00);
    phase = (uint8_t)((RD8(ZP->temp01) + 0x08 + carry) & 0x1F);
    JSR(0xD4F7, CopyEightVramRows0BFF(phase));
}

void abi_AnimateTilesByScroll0BFF(void)
{
    AnimateTilesByScroll0BFF(cpu.x);
}

/*
 * @routine 0BFF:621 WaitPlayerYThenFade0BFF
 * @run 71:D621
 * WHAT IT DOES: In state 0 loads its record with sprite set 6 and frame $29; in state 1, once the player's Y low is
 * $AA, calls the CD fade ($E02D) with $0C and steps on; in state 2 counts OBJ_WORK_D down by 2 and at 0 sets
 * zModeEvents bit 1 and zFieldA3 to $0E (Stage 07's overlay).
 * HOW: DEC tests of the state; vec_cd_fade with X kept on the stack; SMB1.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
void WaitPlayerYThenFade0BFF(uint8_t slot)
{
    uint8_t state;

    state = RD8(OBJ->state[slot]);
    if (state == 0) {
        load_record(slot, 0xD629);
        WR8(OBJ->sprite_set[slot], 0x06);
        WR8(OBJ->frame[slot], 0x29);
        return;
    }
    if (state == 1) {
        if (RD8(OBJ->y_lo[0]) != 0xAA) {
            return;
        }
        push8(slot);
        JSR(0xD644, cd_fade_exit_shim(vec_cd_fade(0x0C)));
        slot = pull8();
        INC8(OBJ->state[slot]);
        return;
    }
    DEC8(OBJ->work_d[slot]);
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    RMW8(ZP->mode_events, v, v | 0x02);
    WR8(ZP->fielda3, 0x0E);
}

void abi_WaitPlayerYThenFade0BFF(void)
{
    WaitPlayerYThenFade0BFF(cpu.x);
}
