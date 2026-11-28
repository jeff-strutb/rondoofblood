/*
 * Routines of Stage 0B's overlays: object states, their jump tables and the pieces they fall or branch into, and the stage's scroll set-up.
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
#include "stage_map.h"
#include "calls_b2.h"
#include "calls_b3.h"
#include "calls_b7.h"
#include "calls_b18.h"
#include "leaf_b2.h"
#include "stage0a_objects_c.h"
#include "stage0b_objects_c.h"

enum { WALK_BOUNCE_HEIGHT = 6 };


/*
 * The indirect jump through zTemp00-01 by entry index of the word table at table, as the code makes it: the routine
 * there is entered with X the object, Y the doubled index, A the address's high byte (N and Z from it) and C the
 * index's bit 7.
 */
static void jump_through(uint16_t table, uint8_t index, uint8_t slot)
{
    uint8_t offset = (uint8_t)(index << 1);
    uint8_t lo, hi;

    lo = rd8((uint16_t)(table + offset));
    WR8(ZP->temp00, lo);
    hi = rd8((uint16_t)(table + 1 + offset));
    WR8(ZP->temp01, hi);
    cpu.x = slot;
    cpu.y = offset;
    cpu.a = hi;
    abi_nz(hi);
    abi_flag(P_C, (index & 0x80) != 0);
    run_routine(RD16_LH2(ZP->temp00, ZP->temp01));
}

static uint8_t side_of_player(uint8_t slot, uint16_t ret)
{
    SideResult side;

    jsr_push(ret);
    side = SideOfPlayer(slot);
    jsr_pop();
    return (uint8_t)(side.sides & 0x01);
}

static uint8_t random_byte(uint16_t ret)
{
    RandomResult r;

    jsr_push(ret);
    r = NextRandom();
    jsr_pop();
    return r.value;
}

static void apply_velocity(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocity(slot);
    jsr_pop();
}

static void apply_velocity_x(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocityX(slot);
    jsr_pop();
}

static void load_record(uint8_t slot, uint16_t ret)
{
    uint8_t nz;
    bool carry;

    jsr_push(ret);
    (void)LoadObjectRecord(slot, &nz, &carry);
    jsr_pop();
}

static void restart_animation_of(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
}

/* Points zTemp10-11 at the frame list, high byte first when high_first, and steps it; Y is left in cpu as the step
 * leaves it, for the routines that go on with it. */
static FrameStep step_list(uint8_t slot, uint16_t list, bool high_first, uint16_t ret)
{
    uint8_t y = cpu.y;
    FrameStep step;

    if (high_first) {
        WR8(ZP->temp11, (uint8_t)(list >> 8));
        WR8(ZP->temp10, (uint8_t)list);
    } else {
        WR8(ZP->temp10, (uint8_t)list);
        WR8(ZP->temp11, (uint8_t)(list >> 8));
    }
    jsr_push(ret);
    step = StepObjectFrames(slot, &y);
    jsr_pop();
    cpu.y = y;
    return step;
}

/* One step of the orbit: a velocity of 1 along the angle in OBJ_WORK_F, and one move. */
static void orbit_move(uint8_t slot, uint16_t angle_ret, uint16_t move_ret)
{
    uint8_t angle;

    WR8(ZP->temp00, 0);
    WR8(ZP->temp01, 0x01);
    angle = RD8(OBJ->work_f[slot]);
    jsr_push(angle_ret);
    (void)SetVelocityFromAngle(angle, slot);
    jsr_pop();
    apply_velocity(slot, move_ret);
}

/* WalkWhileFrameChangesD with this list index; gives the Y it leaves. */
static uint8_t walk(uint8_t slot, uint8_t index, uint16_t ret)
{
    ObjArm walked;

    jsr_push(ret);
    walked = WalkWhileFrameChangesD(slot, index);
    jsr_pop();
    return walked.step == FRAME_CHANGED ? walked.first : walked.y;
}

static bool wait_pattern(uint8_t slot, uint16_t ret)
{
    bool ran_out;

    jsr_push(ret);
    ran_out = WaitThenStepPattern117D(slot);
    jsr_pop();
    return ran_out;
}

/* Steps the list; when it has ended goes to state 3, and on a changed frame starts kind $32 at step 5. */
static void play_and_start_kind32(uint8_t slot, uint16_t list, uint16_t ret)
{
    FrameStep step = step_list(slot, list, false, ret);

    if (step == FRAME_LIST_ENDED) {
        ToState3_117D(slot);
        return;
    }
    if (step == FRAME_CHANGED) {
        StartKind32AtStep5_117D(slot, cpu.y);
    }
}

static void apply_velocity_by_facing(uint8_t slot, uint16_t speeds)
{
    uint8_t entry;

    entry = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(speeds + 1 + entry)));
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(speeds + entry)));
}

static void halt_speeds(uint8_t slot)
{
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
}

/* A free slot from $30: true with the slot when one was found. */
static bool find_slot(uint8_t *other, uint16_t ret)
{
    uint8_t a;
    bool found;

    jsr_push(ret);
    *other = FindFreeSlotFrom30(&a, &found);
    jsr_pop();
    return found;
}

static void start_at_place(uint8_t kind, uint8_t from, uint8_t to, uint16_t ret)
{
    jsr_push(ret);
    (void)StartObjectAtPlace(kind, from, to);
    jsr_pop();
}

static void sound(uint8_t command, uint8_t x, uint8_t y, uint16_t ret)
{
    jsr_push(ret);
    (void)SoundCommand(command, x, y);
    jsr_pop();
}

static uint8_t distance_x(uint8_t slot, uint16_t ret)
{
    PlayerDistance d;

    jsr_push(ret);
    d = DistanceXToPlayer(slot);
    jsr_pop();
    return d.distance;
}

/* Maps the bank so many above zRamBaseBank into MPR4; the flags of the add and A are the callee's at entry. */
static void map_bank4(uint8_t above)
{
    Sum sum = add_bytes(above, RD8(ZP->ram_base_bank), false);

    tam(0x10, sum.value);
    abi_ended(ended_of_sum(sum));
}

/*
 * One piece of the eight a count calls for: kept slot and count, a free slot, kind at this place, its sound, the X and
 * Y speed high bytes the count's entry of speeds gives, and one move. X is left as the code leaves it.
 */
static void shed_piece(uint8_t slot, uint8_t nth, uint8_t kind, uint8_t command, uint16_t speeds,
                       uint16_t find_ret, uint16_t start_ret, uint16_t sound_ret, uint16_t move_ret)
{
    uint8_t other, entry;

    WR8(ZP->richter_object, slot);
    WR8(ZP->hit_slot, nth);
    if (!find_slot(&other, find_ret)) {
        return;
    }
    start_at_place(kind, slot, other, start_ret);
    sound(command, slot, other, sound_ret);
    entry = (uint8_t)(RD8(ZP->hit_slot) << 1);
    WR8(OBJ->vx_hi[other], rd8((uint16_t)(speeds + entry)));
    WR8(OBJ->vy_hi[other], rd8((uint16_t)(speeds + 1 + entry)));
    apply_velocity(other, move_ret);
    cpu.x = RD8(ZP->richter_object);
}

/*
 * @routine 116E:0FB SetUpStageScrollTwice116E
 * @run 6B:88FB
 * WHAT IT DOES: Keeps the camera's X (ScrollXHiScreen and ScrollXLo) in zBiosAl-Ah, clears the scroll state, the
 * column blocks and the player's sprite flip, loads the section's entry (zField8E kept), maps overlay bank 7 and
 * runs StageSetUpScroll; when the table gives 1 for zRasterEffect, clears and loads again and runs
 * StageSetUpScrollByEffect; then clears the scroll state once more and falls into LoadStageEntryS (Stage 0B's
 * overlay).
 * HOW: TAI block clears from KernelZeros, LoadStageEntryS between a PHA and PLA of zField8E, MapOverlayBank7,
 * StageSetUpScroll, a table read by zRasterEffect, StageSetUpScrollByEffect.
 * WAITS: no.
 * Entry: X and Y as the block moves push them. Exit: as LoadStageEntry; X and V as the set-up code left them.
 */
enum {
    SetUpStageScrollTwice116EEffects = 0x88CE,   /* 1 for each raster effect ($00 to $1D) that has the second set-up, else 0 */
};

StageExit SetUpStageScrollTwice116E(void)
{
    return SetUpStageScrollTwiceAt(stage_regs_entry_shim(), SetUpStageScrollTwice116EEffects, 0xA94C, 0xA9B1,
                                   LoadStageEntryS);
}

void abi_SetUpStageScrollTwice116E(void)
{
    stage_exit_shim(SetUpStageScrollTwice116E());
}

/*
 * @routine 1173:110 RunThrowerByState1171
 * @run 6C:9110
 * WHAT IT DOES: In state 0 loads the object's record (LoadObjectRecordFromTable) and, for start argument 0, starts
 * two pieces (StartPieceInSlotsFrom28 for 0 and 1); otherwise runs WaitThenThrowByArg1171 (Stage 0B's bank-four
 * program).
 * HOW: A test of OBJ_STATE and a loop with Y kept on the stack.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void RunThrowerByState1171(uint8_t slot)
{
    uint8_t piece;

    if (RD8(OBJ->state[slot]) != 0) {
        WaitThenThrowByArg1171(slot);
        return;
    }
    jsr_push(0x911B);
    (void)LoadObjectRecordFromTable(slot);
    jsr_pop();
    if (RD8(OBJ->start_arg[slot]) != 0) {
        return;
    }
    piece = 0;
    do {
        push8(piece);
        jsr_push(0x9125);
        (void)StartPieceInSlotsFrom28(slot);
        jsr_pop();
        piece = pull8();
        piece++;
    } while (piece < 2);
}

void abi_RunThrowerByState1171(void)
{
    RunThrowerByState1171(cpu.x);
}

/*
 * @routine 1173:199 WaitThenThrowByArg1171
 * @run 6C:9199
 * WHAT IT DOES: Does nothing while slot $54 has frame 4. Counts the 16-bit OBJ_WORK_D:OBJ_WORK_E down to 0; at 0
 * runs the routine the table gives for the start argument (Stage 0B's bank-four program).
 * HOW: A 16-bit SBC and a jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    WaitThenThrowByArg1171Jumps = 0x91CC,   /* the routine for each start argument 0 to 4 */
};

void WaitThenThrowByArg1171(uint8_t slot)
{
    uint8_t any, low, high;
    Sum sum;

    if (RD8(OBJ->frame[0x54]) == 0x04) {            /* the byte four below the facings */
        return;
    }
    any = RD8(OBJ->work_d[slot]);
    any = (uint8_t)(any | RD8(OBJ->work_e[slot]));
    if (any != 0) {
        low = RD8(OBJ->work_e[slot]);
        sum = sub_bytes(low, 1, true);
        WR8(OBJ->work_e[slot], sum.value);
        high = RD8(OBJ->work_d[slot]);
        sum = sub_bytes(high, 0, sum.carry);
        WR8(OBJ->work_d[slot], sum.value);
        return;
    }
    jump_through(WaitThenThrowByArg1171Jumps, RD8(OBJ->start_arg[slot]), slot);
}

void abi_WaitThenThrowByArg1171(void)
{
    WaitThenThrowByArg1171(cpu.x);
}

/*
 * @routine 1173:22A ThrowByArg1171
 * @run 6C:922A
 * WHAT IT DOES: With a slot from $30 free (FindFreeSlotFrom30), starts a kind $38 object in it at this place, gives
 * it the start argument less 2 and reloads OBJ_WORK_E with a random 0 to $7F plus the table's byte for that value
 * (Stage 0B's bank-four program).
 * HOW: StartObjectAtPlace, NextRandom and a table read.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    ThrowByArg1171Waits = 0x924B,   /* the least wait for start argument 2 and 3: $48, $60 */
};

void ThrowByArg1171(uint8_t slot)
{
    uint8_t other, which, value;

    if (!find_slot(&other, 0x922D)) {
        return;
    }
    start_at_place(0x38, slot, other, 0x9234);
    which = (uint8_t)(RD8(OBJ->start_arg[slot]) - 2);
    WR8(OBJ->start_arg[other], which);
    value = (uint8_t)(random_byte(0x9241) & 0x7F);
    WR8(OBJ->work_e[slot], (uint8_t)(value + rd8((uint16_t)(ThrowByArg1171Waits + which))));
}

void abi_ThrowByArg1171(void)
{
    ThrowByArg1171(cpu.x);
}

/*
 * @routine 1173:24D RunLeaperByState1171
 * @run 6C:924D
 * WHAT IT DOES: Checks the hit (KnockedUpWhenHitB) and runs the routine the table gives for the state (Stage 0B's
 * bank-four program).
 * HOW: A JSR and a jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    RunLeaperByState1171Jumps = 0x9262,   /* states 0 to 2: StartAtRandomSpeedAndHeight, SwingOnCosineThenLeapAtPlayer, FallAnimated1171 */
};

void RunLeaperByState1171(uint8_t slot)
{
    jsr_push(0x9250);
    (void)KnockedUpWhenHitB(slot);
    jsr_pop();
    jump_through(RunLeaperByState1171Jumps, RD8(OBJ->state[slot]), slot);
}

void abi_RunLeaperByState1171(void)
{
    RunLeaperByState1171(cpu.x);
}

/*
 * @routine 1173:36F FallAnimated1171
 * @run 6C:936F
 * WHAT IT DOES: Steps the frame list at $9346, lands or breaks (LandOnRowThenDebris117C), adds $20/256 to the Y
 * speed and moves (Stage 0B's bank-four program).
 * HOW: StepObjectFrames, a 16-bit add and ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FallAnimated1171(uint8_t slot)
{
    uint8_t speed;
    Sum sum;

    (void)step_list(slot, 0x9346, true, 0x937A);
    cpu.x = slot;                                     /* LandOnRowThenDebris117C reads X and Y */
    jsr_push(0x937D);
    LandOnRowThenDebris117C(slot);
    jsr_pop();
    speed = RD8(OBJ->vy_lo[slot]);
    sum = add_bytes(speed, 0x20, false);
    WR8(OBJ->vy_lo[slot], sum.value);
    speed = RD8(OBJ->vy_hi[slot]);
    sum = add_bytes(speed, 0, sum.carry);
    WR8(OBJ->vy_hi[slot], sum.value);
    (void)ApplyVelocity(slot);                        /* a tail jump */
}

void abi_FallAnimated1171(void)
{
    FallAnimated1171(cpu.x);
}

/*
 * @routine 117A:3F8 RunLeaperInBank4_117A
 * @run 70:ABF8
 * WHAT IT DOES: Maps the bank four above zMmuBase at $8000, runs the stage's bank-four routine
 * RunLeaperByState1171, and maps bank three above zMmuBase back (Stage 0B's overlay).
 * HOW: TAM #$10 around a JSR.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void RunLeaperInBank4_117A(uint8_t slot)
{
    map_bank4(4);
    jsr_push(0xAC02);
    RunLeaperByState1171(slot);
    jsr_pop();
    MapBankThreeBack117A();                           /* falls into it */
}

void abi_RunLeaperInBank4_117A(void)
{
    RunLeaperInBank4_117A(cpu.x);
}

/*
 * @routine 117A:402 MapBankThreeBack117A
 * @run 70:AC02
 * WHAT IT DOES: Maps the bank three above zMmuBase back at $8000: the end of RunLeaperInBank4_117A and
 * RunThrowerInBank4_117A (Stage 0B's overlay).
 * HOW: LDA, ADC, TAM #$10.
 * WAITS: no.
 * Entry: none. Exit: bank three above zRamBaseBank back in MPR4; X kept.
 */
void MapBankThreeBack117A(void)
{
    map_bank4(3);
}

void abi_MapBankThreeBack117A(void)
{
    MapBankThreeBack117A();
}

/*
 * @routine 117A:40A RunThrowerInBank4_117A
 * @run 70:AC0A
 * WHAT IT DOES: Maps the bank four above zMmuBase at $8000, runs RunThrowerByState1171 and goes on into
 * RunLeaperInBank4_117A's end, which maps bank three above zMmuBase back (Stage 0B's overlay).
 * HOW: TAM #$10, a JSR and a branch to $AC02.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void RunThrowerInBank4_117A(uint8_t slot)
{
    map_bank4(4);
    jsr_push(0xAC14);
    RunThrowerByState1171(slot);
    jsr_pop();
    MapBankThreeBack117A();
}

void abi_RunThrowerInBank4_117A(void)
{
    RunThrowerInBank4_117A(cpu.x);
}

/*
 * @routine 117B:722 HalveSpeeds117B
 * @run 70:B722
 * WHAT IT DOES: Halves the signed X and Y speeds (Stage 0B's overlay).
 * HOW: ASL of the high byte into C, then ROR of both bytes.
 * WAITS: no.
 * Entry: X the object. Exit: nothing a caller reads (TurnAround117B, FlyTillLevel117C).
 */
void HalveSpeeds117B(uint8_t slot)
{
    bool sign;

    sign = (RD8(OBJ->vx_hi[slot]) & 0x80) != 0;
    sign = ROR8(OBJ->vx_hi[slot], sign);
    (void)ROR8(OBJ->vx_lo[slot], sign);
    sign = (RD8(OBJ->vy_hi[slot]) & 0x80) != 0;
    sign = ROR8(OBJ->vy_hi[slot], sign);
    (void)ROR8(OBJ->vy_lo[slot], sign);
}

void abi_HalveSpeeds117B(void)
{
    HalveSpeeds117B(cpu.x);
}

/*
 * @routine 117B:7CC ClampSpeedX117B
 * @run 70:B7CC
 * WHAT IT DOES: Keeps the X speed within -2 to 2 pixels: a high byte of 2 or more becomes 2, a negative one below
 * $FE becomes $FE, and then the low byte is cleared (Stage 0B's overlay).
 * HOW: Compares of OBJ_VX_HI by its sign.
 * WAITS: no.
 * Entry: X the object. Exit: nothing a caller reads (SwoopAndClimb117B).
 */
void ClampSpeedX117B(uint8_t slot)
{
    if ((RD8(OBJ->vx_hi[slot]) & 0x80) == 0) {
        if (RD8(OBJ->vx_hi[slot]) < 0x02) {
            return;
        }
        WR8(OBJ->vx_hi[slot], 0x02);
    } else {
        if (RD8(OBJ->vx_hi[slot]) >= 0xFE) {
            return;
        }
        WR8(OBJ->vx_hi[slot], 0xFE);
    }
    WR8(OBJ->vx_lo[slot], 0);
}

void abi_ClampSpeedX117B(void)
{
    ClampSpeedX117B(cpu.x);
}

/*
 * @routine 117B:7F1 CapRiseSpeed117B
 * @run 70:B7F1
 * WHAT IT DOES: When OBJ_VY_HI is below $FE as an unsigned byte, sets the Y speed to $FD00 (Stage 0B's overlay).
 * HOW: A compare and two stores.
 * WAITS: no.
 * Entry: X the object. Exit: nothing a caller reads (SwoopAndClimb117B).
 */
void CapRiseSpeed117B(uint8_t slot)
{
    if (RD8(OBJ->vy_hi[slot]) < 0xFE) {
        WR8(OBJ->vy_hi[slot], 0xFD);
        WR8(OBJ->vy_lo[slot], 0);
    }
}

void abi_CapRiseSpeed117B(void)
{
    CapRiseSpeed117B(cpu.x);
}

/*
 * @routine 117C:10A OrbitStepBack117C
 * @run 70:B90A
 * WHAT IT DOES: Moves the object 1 pixel at angle OBJ_WORK_F and turns the angle back by 4; when it reaches $E0 it
 * starts again at $40 and the state steps on (Stage 0B's overlay).
 * HOW: SetVelocityFromAngle with speed $0100, ApplyVelocity, a subtract and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void OrbitStepBack117C(uint8_t slot)
{
    uint8_t angle;

    orbit_move(slot, 0xB916, 0xB919);
    angle = (uint8_t)(RD8(OBJ->work_f[slot]) - 0x04);
    WR8(OBJ->work_f[slot], angle);
    if (angle == 0xE0) {
        WR8(OBJ->work_f[slot], 0x40);
        INC8(OBJ->state[slot]);
    }
}

void abi_OrbitStepBack117C(void)
{
    OrbitStepBack117C(cpu.x);
}

/*
 * @routine 117C:12F OrbitStepForward117C
 * @run 70:B92F
 * WHAT IT DOES: Moves the object 1 pixel at angle OBJ_WORK_F and turns the angle on by 4; when it reaches $A0 it
 * starts again at $40 and the state steps back (Stage 0B's overlay).
 * HOW: SetVelocityFromAngle with speed $0100, ApplyVelocity, an add and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void OrbitStepForward117C(uint8_t slot)
{
    uint8_t angle;

    orbit_move(slot, 0xB93B, 0xB93E);
    angle = (uint8_t)(RD8(OBJ->work_f[slot]) + 0x04);
    WR8(OBJ->work_f[slot], angle);
    if (angle == 0xA0) {
        WR8(OBJ->work_f[slot], 0x40);
        DEC8(OBJ->state[slot]);
    }
}

void abi_OrbitStepForward117C(void)
{
    OrbitStepForward117C(cpu.x);
}

/*
 * @routine 117C:450 ToState3WhenOffFloor117C
 * @run 70:BC50
 * WHAT IT DOES: Probes the terrain with height 8 (floor and walls, lifted out and pushed out); with no floor under
 * it stops the object dead and puts it in state 3, then falls into NoOpStateA (Stage 0B's overlay).
 * HOW: ProbeTerrain with request $2B, a test of bit 0, four stores of 0 and a store.
 * WAITS: no.
 * Entry: X the object; Y and C as the caller left them (ProbeTerrain takes them). Exit: X kept; no caller reads more
 * (it ends an object's handler).
 */
void ToState3WhenOffFloor117C(uint8_t slot, uint8_t column, bool carry)
{
    Probe probe;

    WR8(ZP->product.mid, 0x08);
    jsr_push(0xBC59);
    probe = ProbeTerrain(0x2B, slot, column, carry);
    jsr_pop();
    if ((probe.answer & 0x01) != 0) {
        return;                                       /* the branch to NoOpStateA */
    }
    halt_speeds(slot);
    WR8(OBJ->state[slot], 0x03);
}

void abi_ToState3WhenOffFloor117C(void)
{
    ToState3WhenOffFloor117C(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 117C:46F StepAlongXUntilWorkE117C
 * @run 70:BC6F
 * @stop BC96
 * WHAT IT DOES: Plays the frame list at $BC47 and counts OBJ_WORK_E down; at 0 runs PickNextMoveByRandom117C;
 * otherwise moves along X by the speed its facing gives and checks the floor (ToState3WhenOffFloor117C) (Stage 0B's
 * overlay).
 * HOW: StepObjectFrames, DEC, a table read by twice OBJ_FACING_LEFT, ApplyVelocityX, a jump.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    StepAlongXUntilWorkE117CSpeeds = 0xBC96,   /* the X speed for each facing, a word each: $FF40 facing right, $00C0 facing left */
};

void StepAlongXUntilWorkE117C(uint8_t slot)
{
    uint8_t entry;
    AxisMove move;

    (void)step_list(slot, 0xBC47, false, 0xBC7A);
    if (DEC8(OBJ->work_e[slot]) == 0) {
        PickNextMoveByRandom117C(slot);
        return;
    }
    entry = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(StepAlongXUntilWorkE117CSpeeds + 1 + entry)));
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(StepAlongXUntilWorkE117CSpeeds + entry)));
    jsr_push(0xBC93);
    move = ApplyVelocityX(slot);
    jsr_pop();
    (void)axis_move_flags_shim(move);                 /* the move's C goes on into the probe */
    ToState3WhenOffFloor117C(slot, entry, (cpu.p & P_C) != 0);
}

void abi_StepAlongXUntilWorkE117C(void)
{
    StepAlongXUntilWorkE117C(cpu.x);
}

/*
 * @routine 117C:49A PickNextMoveByRandom117C
 * @run 70:BC9A
 * WHAT IT DOES: Sets OBJ_FACING_LEFT from SideOfPlayer's bit 0, stops along X and picks by a random number: state
 * 6; state 4, substate 0; or a Y speed of -2, hit box half sizes $16 by 8, frame $16, OBJ_WORK_K 0 and state 7,
 * substate 0, falling into SetXSpeedFromFacing (Stage 0B's overlay).
 * HOW: SideOfPlayer, NextRandom shifted right four times indexing the table, a DEC to tell 1 from 2, stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    PickNextMoveByRandom117CChoices = 0xBCFF,   /* the choice for each of 16 random values: 0 state 6 (nine of them), 1 state 4 (three), 2 the rise into state 7 (four) */
};

void PickNextMoveByRandom117C(uint8_t slot)
{
    uint8_t choice;

    WR8(OBJ->facing_left[slot], side_of_player(slot, 0xBC9D));
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    choice = rd8((uint16_t)(PickNextMoveByRandom117CChoices + (random_byte(0xBCAB) >> 4)));
    if (choice == 0) {
        WR8(OBJ->state[slot], 0x06);
        return;
    }
    if (choice == 1) {
        WR8(OBJ->state[slot], 0x04);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    WR8(OBJ->vy_hi[slot], 0xFE);
    WR8(OBJ->vy_lo[slot], 0x00);
    WR8(OBJ->hitbox_half_w[slot], 0x16);
    WR8(OBJ->hitbox_half_h[slot], 0x08);
    WR8(OBJ->frame[slot], 0x16);
    WR8(OBJ->work_k[slot], 0);
    WR8(OBJ->state[slot], 0x07);
    WR8(OBJ->substate[slot], 0);
}

void abi_PickNextMoveByRandom117C(void)
{
    PickNextMoveByRandom117C(cpu.x);
}

/*
 * @routine 117C:548 BounceTwiceOnLanding117C
 * @run 70:BD48
 * @stop BD77
 * WHAT IT DOES: In substate 0 falls and stops dead on landing with probe height $0A; on landing sets the X speed by
 * its facing (SetXSpeedFromFacing) and, for its first two landings, gives it the Y speed the table gives by
 * OBJ_WORK_K; after that steps the substate on. In any other substate runs SlowSlideThenState3_117C (Stage 0B's
 * overlay).
 * HOW: StopOnLanding's carry, a call, a compare of OBJ_WORK_K and a table read by twice it, INC.
 * WAITS: no.
 * Entry: X the object; Y and C as the caller left them (StopOnLanding takes them). Exit: X kept; no caller reads more
 * (it ends an object's handler).
 */
enum {
    BounceTwiceOnLanding117CSpeeds = 0xBD77,   /* the Y speed for each bounce, a word each: $FF00, then $FF80 */
};

void BounceTwiceOnLanding117C(uint8_t slot, uint8_t column, bool carry)
{
    Mover mover;
    uint8_t bounces, entry;

    if (RD8(OBJ->substate[slot]) != 0) {
        SlowSlideThenState3_117C(slot);
        return;
    }
    jsr_push(0xBD52);
    mover = StopOnLanding(0x0A, slot, column, carry);
    jsr_pop();
    if ((mover.hits & 0x01) == 0) {
        return;
    }
    jsr_push(0xBD57);
    (void)SetXSpeedFromFacing(slot);
    jsr_pop();
    if (RD8(OBJ->work_k[slot]) >= 2) {
        INC8(OBJ->substate[slot]);
        return;
    }
    bounces = RD8(OBJ->work_k[slot]);
    entry = (uint8_t)(bounces << 1);
    WR8(OBJ->vy_hi[slot], rd8((uint16_t)(BounceTwiceOnLanding117CSpeeds + 1 + entry)));
    WR8(OBJ->vy_lo[slot], rd8((uint16_t)(BounceTwiceOnLanding117CSpeeds + entry)));
    INC8(OBJ->work_k[slot]);
}

void abi_BounceTwiceOnLanding117C(void)
{
    BounceTwiceOnLanding117C(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 117C:57B SlowSlideThenState3_117C
 * @run 70:BD7B
 * WHAT IT DOES: Adds the step its facing gives to the X speed; while the speed is not 0 moves and lands with probe
 * height $0A, and once off the floor stops dead in state 3, substate 0. When the speed reaches 0 or it meets a
 * wall, restarts its animation, stops along X, gets Y speed -3, hit box half sizes $0C by $10 and state 3 (Stage
 * 0B's overlay).
 * HOW: A 16-bit add from the table by twice OBJ_FACING_LEFT, MoveAndLand's carry and bit 0, stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    SlowSlideThenState3_117CSteps = 0xBDDD,   /* the X speed's step for each facing, a word each: $0004 facing right, $FFFC facing left */
};

void SlowSlideThenState3_117C(uint8_t slot)
{
    uint8_t entry, speed;
    Sum sum;
    Mover mover;

    entry = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    speed = RD8(OBJ->vx_lo[slot]);
    sum = add_bytes(speed, rd8((uint16_t)(SlowSlideThenState3_117CSteps + entry)), false);
    WR8(OBJ->vx_lo[slot], sum.value);
    speed = RD8(OBJ->vx_hi[slot]);
    sum = add_bytes(speed, rd8((uint16_t)(SlowSlideThenState3_117CSteps + 1 + entry)), sum.carry);
    WR8(OBJ->vx_hi[slot], sum.value);
    speed = (uint8_t)(sum.value | RD8(OBJ->vx_lo[slot]));
    if (speed != 0) {
        jsr_push(0xBD9D);
        mover = MoveAndLand(0x0A, slot, entry, sum.carry);
        jsr_pop();
        if ((mover.hits & 0x02) == 0) {               /* no wall */
            if ((mover.hits & 0x01) == 0) {           /* off the floor */
                halt_speeds(slot);
                WR8(OBJ->state[slot], 0x03);
                WR8(OBJ->substate[slot], 0);
            }
            return;
        }
    }
    restart_animation_of(slot);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0xFD);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->hitbox_half_w[slot], 0x0C);
    WR8(OBJ->hitbox_half_h[slot], 0x10);
    WR8(OBJ->state[slot], 0x03);
}

void abi_SlowSlideThenState3_117C(void)
{
    SlowSlideThenState3_117C(cpu.x);
}

/*
 * @routine 117C:721 WalkForwardUntilNear117C
 * @run 70:BF21
 * WHAT IT DOES: Walks with the lists at offset 0 (WalkWhileFrameChangesD), sets OBJ_WORK_E to its facing, goes to
 * state 3 once the player is less than $4C away along X, and checks the ground (StopAtEdgeOrWall117C) (Stage 0B's
 * overlay).
 * HOW: CLY and a call, a store, DistanceXToPlayer and a compare, a jump.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void WalkForwardUntilNear117C(uint8_t slot)
{
    uint8_t column, distance;

    column = walk(slot, 0, 0xBF25);
    WR8(OBJ->work_e[slot], RD8(OBJ->facing_left[slot]));
    distance = distance_x(slot, 0xBF2E);
    if (distance < 0x4C) {
        WR8(OBJ->state[slot], 0x03);
    }
    StopAtEdgeOrWall117C(slot, column, distance >= 0x4C);
}

void abi_WalkForwardUntilNear117C(void)
{
    WalkForwardUntilNear117C(cpu.x);
}

/*
 * @routine 117C:775 StopAtEdgeOrWall117C
 * @run 70:BF75
 * WHAT IT DOES: Probes the floor with height $0C: unless all three columns under it are floor, and then the walls
 * with height $0C: if the side OBJ_WORK_E picks has a wall bit, restarts its animation in state 4, substate 0.
 * Otherwise counts OBJ_WORK_D down and at 0 restarts its animation in state 5, substate 0, falling into NoOpStateB
 * (Stage 0B's overlay).
 * HOW: ProbeTerrain with request 9 and an AND of TileHit's first three bytes, ProbeTerrain with request $22 and an
 * ORA of two TileHit bytes by twice OBJ_WORK_E, DEC.
 * WAITS: no.
 * Entry: X the object; Y and C as the caller left them (ProbeTerrain takes them). Exit: X kept; no caller reads more
 * (it ends an object's handler).
 */
void StopAtEdgeOrWall117C(uint8_t slot, uint8_t column, bool carry)
{
    uint8_t tile;
    bool blocked = true;

    WR8(ZP->product.mid, 0x0C);
    cpu.y = column;
    abi_flag(P_C, carry);
    jsr_push(0xBF7E);
    probe_exit_shim(ProbeTerrain(0x09, slot, column, carry));    /* leaves the Y and C the second probe takes */
    jsr_pop();
    tile = RD8(LEVEL->tile_hit[0]);
    tile = (uint8_t)(tile & RD8(LEVEL->tile_hit[1]));
    tile = (uint8_t)(tile & RD8(LEVEL->tile_hit[2]));
    if ((tile & 0x01) != 0) {
        uint8_t side;

        WR8(ZP->product.mid, 0x0C);
        jsr_push(0xBF94);
        (void)ProbeTerrain(0x22, slot, cpu.y, (cpu.p & P_C) != 0);
        jsr_pop();
        side = (uint8_t)(RD8(OBJ->work_e[slot]) << 1);
        tile = RD8(LEVEL->tile_hit[side]);
        tile = (uint8_t)(tile | RD8(LEVEL->tile_hit[side + 1]));
        blocked = (tile & 0x02) != 0;
    }
    if (!blocked) {
        if (DEC8(OBJ->work_d[slot]) != 0) {
            return;                                   /* the branch to the RTS at $BFC5 */
        }
        restart_animation_of(slot);
        WR8(OBJ->state[slot], 0x05);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    restart_animation_of(slot);
    WR8(OBJ->state[slot], 0x04);
    WR8(OBJ->substate[slot], 0);
}

void abi_StopAtEdgeOrWall117C(void)
{
    StopAtEdgeOrWall117C(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 117C:7C6 WalkBackUntilFar117C
 * @run 70:BFC6
 * WHAT IT DOES: Walks with the lists at offset 2 (WalkWhileFrameChangesD), sets OBJ_WORK_E to its facing flipped,
 * goes to state 2 once the player is $6C or more away along X, and checks the ground (StopAtEdgeOrWall117C) (Stage
 * 0B's overlay).
 * HOW: LDY #2 and a call, an EOR and a store, DistanceXToPlayer and a compare, a jump.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void WalkBackUntilFar117C(uint8_t slot)
{
    uint8_t column, distance;

    column = walk(slot, 2, 0xBFCB);
    WR8(OBJ->work_e[slot], (uint8_t)(RD8(OBJ->facing_left[slot]) ^ 0x01));
    distance = distance_x(slot, 0xBFD6);
    if (distance >= 0x6C) {
        WR8(OBJ->state[slot], 0x02);
    }
    StopAtEdgeOrWall117C(slot, column, distance >= 0x6C);
}

void abi_WalkBackUntilFar117C(void)
{
    WalkBackUntilFar117C(cpu.x);
}

/*
 * @routine 117D:33E FrameByWorkDThenFall117D
 * @run 71:C33E
 * @stop C35A
 * WHAT IT DOES: In state 0 starts the object from its record with the frame the table gives by OBJ_WORK_D, its X
 * speed turned round when it is left of the player; in any other state runs FallThenBecomeKind9B117D (Stage 0B's
 * overlay).
 * HOW: LoadObjectRecord, a table read, SideOfPlayer, NegateVelocityX.
 * WAITS: no.
 * Entry: X the object; Y as the caller left it. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    FrameByWorkDThenFall117DFrames = 0xC35A,   /* the frame for OBJ_WORK_D 0 to 4: $3C to $40 */
};

void FrameByWorkDThenFall117D(uint8_t slot, uint8_t y)
{
    if (RD8(OBJ->state[slot]) != 0) {
        FallThenBecomeKind9B117D(slot, y);
        return;
    }
    load_record(slot, 0xC346);
    WR8(OBJ->frame[slot], rd8((uint16_t)(FrameByWorkDThenFall117DFrames + RD8(OBJ->work_d[slot]))));
    if (side_of_player(slot, 0xC352) != 0) {
        jsr_push(0xC359);
        (void)NegateVelocityX(slot);
        jsr_pop();
    }
}

void abi_FrameByWorkDThenFall117D(void)
{
    FrameByWorkDThenFall117D(cpu.x, cpu.y);
}

/*
 * @routine 117D:35F FallThenBecomeKind9B117D
 * @run 71:C35F
 * WHAT IT DOES: Counts OBJ_WORK_E down; at 0 turns the object into kind $9B in state 0; otherwise runs
 * LandOnRowThenDebris117C and falls under gravity (Stage 0B's overlay).
 * HOW: DEC, stores, a call, ApplyGravity and ApplyVelocity.
 * WAITS: no.
 * Entry: X the object; Y as the caller left it (the landing's debris saves it). Exit: X kept; no caller reads more
 * (it ends an object's handler).
 */
void FallThenBecomeKind9B117D(uint8_t slot, uint8_t y)
{
    if (DEC8(OBJ->work_e[slot]) == 0) {
        WR8(OBJ->kind[slot], 0x9B);
        WR8(OBJ->state[slot], 0);
        return;
    }
    cpu.x = slot;                                     /* LandOnRowThenDebris117C reads X and Y */
    cpu.y = y;
    jsr_push(0xC370);
    LandOnRowThenDebris117C(slot);
    jsr_pop();
    jsr_push(0xC373);
    (void)ApplyGravity(slot);
    jsr_pop();
    (void)ApplyVelocity(slot);                        /* a tail jump */
}

void abi_FallThenBecomeKind9B117D(void)
{
    FallThenBecomeKind9B117D(cpu.x, cpu.y);
}

/*
 * @routine 117D:376 BlinkWorkDFrameThenClear117D
 * @run 71:C376
 * WHAT IT DOES: In state 0 starts the object from its record with OBJ_WORK_E $10; after that counts OBJ_WORK_E down
 * and clears the object at 0, otherwise shows frame 0, or frame OBJ_WORK_D on every fourth count (Stage 0B's
 * overlay).
 * HOW: LoadObjectRecord, DEC, ClearObject, an AND of the count.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void BlinkWorkDFrameThenClear117D(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xC37E);
        WR8(OBJ->work_e[slot], 0x10);
        return;
    }
    if (DEC8(OBJ->work_e[slot]) == 0) {
        ClearObject(slot);                            /* a tail jump */
        return;
    }
    WR8(OBJ->frame[slot], 0);
    if ((RD8(OBJ->work_e[slot]) & 0x03) == 0) {
        WR8(OBJ->frame[slot], RD8(OBJ->work_d[slot]));
    }
}

void abi_BlinkWorkDFrameThenClear117D(void)
{
    BlinkWorkDFrameThenClear117D(cpu.x);
}

/*
 * @routine 117D:444 ActByStateHoldingKind33_117D
 * @run 71:C444
 * WHAT IT DOES: Counts OBJ_WORK_G up, faces the player in some states (FacePlayerInStates117D_496), handles a hit
 * (KnockedLoose117D), sets its hit box width (HitBoxWidthByFrame117D) and runs its state's routine
 * (JumpByStateTable117D4F7); then, while the slot before it holds kind $33 in state 0 or 1, puts that slot at its
 * place with its facing and moves it once by the X and Y speed high bytes the table gives by its frame less $42, X
 * turned round when facing left (Stage 0B's overlay).
 * HOW: INC, four calls, compares of the slot before, CopyObjectPlace, a table read by twice the frame less $42, an
 * 8-bit negate, ApplyVelocity with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    ActByStateHoldingKind33_117DOffsets = 0xC95B,   /* the X then Y speed high byte for each frame from $42, two bytes each, e.g. $F6 0 for $42, $F6 8 for $4B, $14 4 for $53 */
};

void ActByStateHoldingKind33_117D(uint8_t slot)
{
    uint8_t previous, entry;

    INC8(OBJ->work_g[slot]);
    cpu.x = slot;                                     /* the routines called read X */
    jsr_push(0xC44A);
    FacePlayerInStates117D_496(slot);
    jsr_pop();
    jsr_push(0xC44D);
    KnockedLoose117D(slot);
    jsr_pop();
    jsr_push(0xC450);
    HitBoxWidthByFrame117D(slot);
    jsr_pop();
    call_routine(0xC453, 0xC4F7);                     /* JumpByStateTable117D4F7 */
    slot = cpu.x;
    if (RD8(OBJ->kind[slot - 1]) != 0x33) {
        return;
    }
    if (RD8(OBJ->state[slot - 1]) >= 2) {
        return;
    }
    previous = (uint8_t)(slot - 1);
    jsr_push(0xC467);
    (void)CopyObjectPlace(slot, previous);
    jsr_pop();
    WR8(ZP->richter_object, slot);
    entry = (uint8_t)((uint8_t)(RD8(OBJ->frame[slot]) - 0x42) << 1);
    WR8(OBJ->vx_hi[previous], rd8((uint16_t)(ActByStateHoldingKind33_117DOffsets + entry)));
    WR8(OBJ->vy_hi[previous], rd8((uint16_t)(ActByStateHoldingKind33_117DOffsets + 1 + entry)));
    slot = RD8(ZP->richter_object);
    cpu.x = slot;
    {
        uint8_t facing;

        facing = RD8(OBJ->facing_left[slot]);
        WR8(OBJ->facing_left[slot - 1], facing);
        if (facing != 0) {
            WR8(OBJ->vx_hi[previous], (uint8_t)((RD8(OBJ->vx_hi[previous]) ^ 0xFF) + 1));
        }
    }
    apply_velocity(previous, 0xC494);
}

void abi_ActByStateHoldingKind33_117D(void)
{
    ActByStateHoldingKind33_117D(cpu.x);
}

/*
 * @routine 117D:4E5 HitBoxWidthByFrame117D
 * @run 71:C4E5
 * WHAT IT DOES: Sets the object's hit box half width to 8, or to $13 at frame $53 (Stage 0B's overlay).
 * HOW: Stores and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: nothing its caller reads.
 */
void HitBoxWidthByFrame117D(uint8_t slot)
{
    WR8(OBJ->hitbox_half_w[slot], 0x08);
    if (RD8(OBJ->frame[slot]) == 0x53) {
        WR8(OBJ->hitbox_half_w[slot], 0x13);
    }
}

void abi_HitBoxWidthByFrame117D(void)
{
    HitBoxWidthByFrame117D(cpu.x);
}

/*
 * @routine 117D:53D LandThenStateOn117D
 * @run 71:C53D
 * WHAT IT DOES: Falls and stops dead on landing with probe height 6; on landing steps the state on (Stage 0B's
 * overlay).
 * HOW: StopOnLanding and INC.
 * WAITS: no.
 * Entry: X the object; Y and C as the caller left them (StopOnLanding takes them). Exit: X kept; no caller reads more
 * (it ends an object's handler).
 */
void LandThenStateOn117D(uint8_t slot, uint8_t column, bool carry)
{
    Mover mover;

    jsr_push(0xC542);
    mover = StopOnLanding(0x06, slot, column, carry);
    jsr_pop();
    if ((mover.hits & 0x01) != 0) {
        INC8(OBJ->state[slot]);
    }
}

void abi_LandThenStateOn117D(void)
{
    LandThenStateOn117D(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 117D:548 WalkForwardUntilNear117D
 * @run 71:C548
 * WHAT IT DOES: Walks by ListSpeedProbe117D (with OBJ_WORK_F as last set), then sets OBJ_WORK_F to its facing for
 * the next frame; while waiting on its pattern (WaitThenStepPattern117D C clear), goes to state 3 once the player
 * is less than $4E away along X (Stage 0B's overlay).
 * HOW: A call, a store, a call, DistanceXToPlayer and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void WalkForwardUntilNear117D(uint8_t slot)
{
    cpu.x = slot;                                     /* ListSpeedProbe117D reads X and Y */
    jsr_push(0xC54B);
    ListSpeedProbe117D(slot);
    jsr_pop();
    WR8(OBJ->work_f[slot], RD8(OBJ->facing_left[slot]));
    if (!wait_pattern(slot, 0xC554) && distance_x(slot, 0xC559) < 0x4E) {
        WR8(OBJ->state[slot], 0x03);
    }
}

void abi_WalkForwardUntilNear117D(void)
{
    WalkForwardUntilNear117D(cpu.x);
}

/*
 * @routine 117D:598 WaitThenStepPattern117D
 * @run 71:C598
 * WHAT IT DOES: Counts OBJ_WORK_D down, returning with C clear; once it is 0, takes the next wait from the table by
 * OBJ_WORK_I, restarts the animation in state 4, substate 0 and returns with C set (Stage 0B's overlay).
 * HOW: DEC, or OBJ_WORK_I's low three bits indexing the waits.
 * WAITS: no.
 * Entry: X the object. Exit: C set (true) when the wait had run out and the object went to state 4; its callers read
 * C only.
 */
enum {
    WaitThenStepPattern117DWaits = 0xC5BE,   /* eight waits for OBJ_WORK_D: $40, $28, $30, $20, $30, $28, $40, $30 */
};

bool WaitThenStepPattern117D(uint8_t slot)
{
    uint8_t nth;

    if (RD8(OBJ->work_d[slot]) != 0) {
        DEC8(OBJ->work_d[slot]);
        return false;
    }
    nth = (uint8_t)(RD8(OBJ->work_i[slot]) & 0x07);
    WR8(OBJ->work_d[slot], rd8((uint16_t)(WaitThenStepPattern117DWaits + nth)));
    restart_animation_of(slot);
    WR8(OBJ->state[slot], 0x04);
    WR8(OBJ->substate[slot], 0);
    return true;
}

void abi_WaitThenStepPattern117D(void)
{
    abi_flag(P_C, WaitThenStepPattern117D(cpu.x));
}

/*
 * @routine 117D:5C6 WalkBackUntilFar117D
 * @run 71:C5C6
 * WHAT IT DOES: Walks by ListSpeedProbe117D (with OBJ_WORK_F as last set), then sets OBJ_WORK_F to its facing
 * flipped for the next frame; while waiting on its pattern (WaitThenStepPattern117D C clear), goes to state 2 once
 * the player is $60 or more away along X (Stage 0B's overlay).
 * HOW: A call, an EOR and a store, a call, DistanceXToPlayer and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void WalkBackUntilFar117D(uint8_t slot)
{
    cpu.x = slot;                                     /* ListSpeedProbe117D reads X and Y */
    jsr_push(0xC5C9);
    ListSpeedProbe117D(slot);
    jsr_pop();
    WR8(OBJ->work_f[slot], (uint8_t)(RD8(OBJ->facing_left[slot]) ^ 0x01));
    if (!wait_pattern(slot, 0xC5D4) && distance_x(slot, 0xC5D9) >= 0x60) {
        WR8(OBJ->state[slot], 0x02);
    }
}

void abi_WalkBackUntilFar117D(void)
{
    WalkBackUntilFar117D(cpu.x);
}

/*
 * @routine 117D:668 PlayC684AndStartKind32_117D
 * @run 71:C668
 * WHAT IT DOES: Plays the frame list at $C684; when it ends goes to state 3 (ToState3_117D), and when the frame
 * changes runs StartKind32AtStep5_117D (Stage 0B's overlay).
 * HOW: StepObjectFrames, then a jump or the piece.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void PlayC684AndStartKind32_117D(uint8_t slot)
{
    play_and_start_kind32(slot, 0xC684, 0xC673);
}

void abi_PlayC684AndStartKind32_117D(void)
{
    PlayC684AndStartKind32_117D(cpu.x);
}

/*
 * @routine 117D:67B ToState3_117D
 * @run 71:C67B
 * WHAT IT DOES: Puts the object in state 3, substate 0 (Stage 0B's overlay).
 * HOW: Two stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ToState3_117D(uint8_t slot)
{
    WR8(OBJ->state[slot], 0x03);
    WR8(OBJ->substate[slot], 0);
}

void abi_ToState3_117D(void)
{
    ToState3_117D(cpu.x);
}

/*
 * @routine 117D:691 StartKind32AtStep5_117D
 * @run 71:C691
 * WHAT IT DOES: At step 5 of the object's frame list, plays sound 6 and starts an object of kind $32 at its place
 * in a free slot from $30, with its facing and the substate less 1 in OBJ_WORK_E (Stage 0B's overlay).
 * HOW: A compare, SoundCommand, FindFreeSlotFrom30, StartObjectAtPlace, stores.
 * WAITS: no.
 * Entry: X the object; Y as the caller left it (the sound command saves it). Exit: X kept; no caller reads more (it
 * ends an object's handler).
 */
void StartKind32AtStep5_117D(uint8_t slot, uint8_t y)
{
    uint8_t other;

    if (RD8(OBJ->anim_step[slot]) != 0x05) {
        return;
    }
    sound(0x06, slot, y, 0xC69D);
    if (!find_slot(&other, 0xC6A0)) {
        return;
    }
    start_at_place(0x32, slot, other, 0xC6A7);
    WR8(OBJ->facing_left[other], RD8(OBJ->facing_left[slot]));
    WR8(OBJ->work_e[other], (uint8_t)(RD8(OBJ->substate[slot]) - 1));
}

void abi_StartKind32AtStep5_117D(void)
{
    StartKind32AtStep5_117D(cpu.x, cpu.y);
}

/*
 * @routine 117D:6B5 PlayC6C8AndStartKind32_117D
 * @run 71:C6B5
 * WHAT IT DOES: Plays the frame list at $C6C8; when it ends goes to state 3 (ToState3_117D), and when the frame
 * changes runs StartKind32AtStep5_117D (Stage 0B's overlay).
 * HOW: StepObjectFrames, then a jump or the piece.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void PlayC6C8AndStartKind32_117D(uint8_t slot)
{
    play_and_start_kind32(slot, 0xC6C8, 0xC6C0);
}

void abi_PlayC6C8AndStartKind32_117D(void)
{
    PlayC6C8AndStartKind32_117D(cpu.x);
}

/*
 * @routine 117D:6D3 PlayC6E6AndStartKind32_117D
 * @run 71:C6D3
 * WHAT IT DOES: Plays the frame list at $C6E6; when it ends goes to state 3 (ToState3_117D), and when the frame
 * changes runs StartKind32AtStep5_117D (Stage 0B's overlay).
 * HOW: StepObjectFrames, then a jump or the piece.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void PlayC6E6AndStartKind32_117D(uint8_t slot)
{
    play_and_start_kind32(slot, 0xC6E6, 0xC6DE);
}

void abi_PlayC6E6AndStartKind32_117D(void)
{
    PlayC6E6AndStartKind32_117D(cpu.x);
}

/*
 * @routine 117D:6F5 PlayC725MovingAlongX117D
 * @run 71:C6F5
 * WHAT IT DOES: Plays the frame list at $C725; when it ends goes to state 3 (ToState3_117D); otherwise sets the X
 * speed its facing gives and, from step 2 of the list, moves along X with probe height 6, turning round at walls
 * (BounceAtWalls) (Stage 0B's overlay).
 * HOW: StepObjectFrames, a table read by twice OBJ_FACING_LEFT, a compare of OBJ_ANIM_STEP, BounceAtWalls.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    PlayC725MovingAlongX117DSpeeds = 0xC73E,   /* the X speed for each facing, a word each: $FE00 facing right, $0200 facing left */
};

void PlayC725MovingAlongX117D(uint8_t slot)
{
    uint8_t entry;

    if (step_list(slot, 0xC725, false, 0xC700) == FRAME_LIST_ENDED) {
        ToState3_117D(slot);
        return;
    }
    entry = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(PlayC725MovingAlongX117DSpeeds + 1 + entry)));
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(PlayC725MovingAlongX117DSpeeds + entry)));
    if (RD8(OBJ->anim_step[slot]) >= 0x02) {
        WR8(ZP->product.mid, WALK_BOUNCE_HEIGHT);
        cpu.x = slot;
        cpu.y = entry;
        call_routine(0xC724, 0xAB3A);                 /* the loaded stage's BounceAtWalls */
    }
}

void abi_PlayC725MovingAlongX117D(void)
{
    PlayC725MovingAlongX117D(cpu.x);
}

/*
 * @routine 117E:189 LeapByNextFacing117E
 * @run 71:C989
 * WHAT IT DOES: Gives the object a Y speed high byte of -2 and an X speed high byte by the facing of the next slot,
 * and steps the state on (Stage 0B's overlay).
 * HOW: A store, a table read by the next slot's OBJ_FACING_LEFT, INC.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    LeapByNextFacing117ESpeeds = 0xC99B,   /* the X speed's high byte for each facing of the next slot: 2 facing right, $FE facing left */
};

void LeapByNextFacing117E(uint8_t slot)
{
    uint8_t facing;

    WR8(OBJ->vy_hi[slot], 0xFE);
    facing = RD8(OBJ->facing_left[slot + 1]);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(LeapByNextFacing117ESpeeds + facing)));
    INC8(OBJ->state[slot]);
}

void abi_LeapByNextFacing117E(void)
{
    LeapByNextFacing117E(cpu.x);
}

/*
 * @routine 117E:19D FallUnlimited117E
 * @run 71:C99D
 * WHAT IT DOES: Adds gravity to the object's Y speed with no limit and moves it by its speed (Stage 0B's overlay).
 * HOW: ApplyGravityUnlimited and ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FallUnlimited117E(uint8_t slot)
{
    jsr_push(0xC9A0);
    (void)ApplyGravityUnlimited(slot);
    jsr_pop();
    (void)ApplyVelocity(slot);                        /* a tail jump */
}

void abi_FallUnlimited117E(void)
{
    FallUnlimited117E(cpu.x);
}

/*
 * @routine 117E:1A3 CountFaceBreakAndAct117E
 * @run 71:C9A3
 * WHAT IT DOES: Counts OBJ_WORK_D up, faces the player in some states (FacePlayerInStates117E_1AF), breaks once
 * dead (BreakWhenDead117E), then runs its state's routine (JumpByState117E) (Stage 0B's overlay).
 * HOW: INC, two calls, a jump.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CountFaceBreakAndAct117E(uint8_t slot)
{
    INC8(OBJ->work_d[slot]);
    cpu.x = slot;
    jsr_push(0xC9A9);
    FacePlayerInStates117E_1AF(slot);
    jsr_pop();
    jsr_push(0xC9AC);
    BreakWhenDead117E(slot);
    jsr_pop();
    JumpByState117E(slot);
}

void abi_CountFaceBreakAndAct117E(void)
{
    CountFaceBreakAndAct117E(cpu.x);
}

/*
 * @routine 117E:1D0 BreakWhenDead117E
 * @run 71:C9D0
 * WHAT IT DOES: An object in a state below $0B with OBJ_HIT_STATUS bit 7 set clears the slot after it, stops being
 * hit-tested, restarts its animation, sets OBJ_WORK_L to $40 and goes to state $0B (Stage 0B's overlay).
 * HOW: A compare of the state, a test of bit 7, ClearObject on the next slot, stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its caller reads nothing more.
 */
void BreakWhenDead117E(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) >= 0x0B) {
        return;
    }
    if ((RD8(OBJ->hit_status[slot]) & 0x80) == 0) {
        return;
    }
    jsr_push(0xC9E2);
    ClearObject((uint8_t)(slot + 1));
    jsr_pop();
    WR8(OBJ->hitbox_on[slot], 0);
    restart_animation_of(slot);
    WR8(OBJ->work_l[slot], 0x40);
    WR8(OBJ->state[slot], 0x0B);
}

void abi_BreakWhenDead117E(void)
{
    BreakWhenDead117E(cpu.x);
}

/*
 * @routine 117E:1F7 JumpByState117E
 * @run 71:C9F7
 * WHAT IT DOES: Runs the routine the table gives for the object's state (Stage 0B's overlay).
 * HOW: A jump table by the state through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as the routine it goes to.
 */
enum {
    JumpByState117EJumps = 0xCA09,   /* the routine for each state 0 to $0B, a word each: $CA21, $CA4B, $CA5C, $CB1F, $CB40 (GuardThenRush117E), $CB6D (ListCheckThenRush117E), $CBE6, $CC25, $CC5E, $CCD9, $CD21, $CD95 (ShedKind9CThenClear117E) */
};

void JumpByState117E(uint8_t slot)
{
    jump_through(JumpByState117EJumps, RD8(OBJ->state[slot]), slot);
}

void abi_JumpByState117E(void)
{
    JumpByState117E(cpu.x);
}

/*
 * @routine 117E:2CF SlowToPlayer117E
 * @run 71:CACF
 * WHAT IT DOES: When the player is less than 5 pixels away along X, sets the X speed to that many pixels and
 * OBJ_WORK_H to SideOfPlayer's bit 0 flipped (Stage 0B's overlay).
 * HOW: DistanceXToPlayer and a compare, stores, SideOfPlayer and an EOR.
 * WAITS: no.
 * Entry: X the object. Exit: Y kept; no flag or A its caller (ListByAThenCheck117E) reads.
 */
void SlowToPlayer117E(uint8_t slot)
{
    uint8_t distance;

    distance = distance_x(slot, 0xCAD2);
    if (distance < 0x05) {
        WR8(OBJ->vx_hi[slot], distance);
        WR8(OBJ->vx_lo[slot], 0);
        WR8(OBJ->work_h[slot], (uint8_t)(side_of_player(slot, 0xCADF) ^ 0x01));
    }
}

void abi_SlowToPlayer117E(void)
{
    SlowToPlayer117E(cpu.x);
}

/*
 * @routine 117E:2EF State4Or7ByPlayerNear117E
 * @run 71:CAEF
 * WHAT IT DOES: When the player is less than $20 away along Y, restarts the animation with OBJ_WORK_K 1 in state 4;
 * else when less than $18 away along X, restarts it with OBJ_WORK_K 2 in state 7 (Stage 0B's overlay).
 * HOW: DistanceYToPlayer, DistanceXToPlayer, compares and stores.
 * WAITS: no.
 * Entry: X the object. Exit: nothing its callers (PatrolList0_117E, PatrolList3_117E) read.
 */
void State4Or7ByPlayerNear117E(uint8_t slot)
{
    PlayerDistance d;

    jsr_push(0xCAF2);
    d = DistanceYToPlayer(slot);
    jsr_pop();
    if (d.distance < 0x20) {
        restart_animation_of(slot);
        WR8(OBJ->work_k[slot], 0x01);
        WR8(OBJ->state[slot], 0x04);
        return;
    }
    if (distance_x(slot, 0xCB0A) < 0x18) {
        restart_animation_of(slot);
        WR8(OBJ->work_k[slot], 0x02);
        WR8(OBJ->state[slot], 0x07);
    }
}

void abi_State4Or7ByPlayerNear117E(void)
{
    State4Or7ByPlayerNear117E(cpu.x);
}

/*
 * @routine 117E:446 State8WhenWorkFEnds117E
 * @run 71:CC46
 * WHAT IT DOES: Counts OBJ_WORK_F down; at 0 restarts the animation, sets OBJ_WORK_I to SideOfPlayer's bit 1 (above
 * the player) and goes to state 8 (Stage 0B's overlay).
 * HOW: DEC, stores, SideOfPlayer and an LSR.
 * WAITS: no.
 * Entry: X the object. Exit: nothing its caller (TurnToAttack117E) reads.
 */
void State8WhenWorkFEnds117E(uint8_t slot)
{
    SideResult side;

    if (DEC8(OBJ->work_f[slot]) == 0) {
        restart_animation_of(slot);
        jsr_push(0xCC54);
        side = SideOfPlayer(slot);
        jsr_pop();
        WR8(OBJ->work_i[slot], (uint8_t)(side.sides >> 1));
        WR8(OBJ->state[slot], 0x08);
    }
}

void abi_State8WhenWorkFEnds117E(void)
{
    State8WhenWorkFEnds117E(cpu.x);
}

/*
 * @routine 117E:595 ShedKind9CThenClear117E
 * @run 71:CD95
 * @stop CDBC
 * WHAT IT DOES: Sets sprite attribute $8F, plays the frame list at $CDBC and counts OBJ_WORK_L down, clearing the
 * object at 0; when the count matches one of eight values runs StartKind9CByIndex117E (Stage 0B's overlay).
 * HOW: A store, StepObjectFrames, DEC, ClearObject, a search of the counts by Y.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    ShedKind9CThenClear117ECounts = 0xCDF6,   /* the eight counts: $3F, $38, $30, $28, $20, $18, $10, $08 */
};

void ShedKind9CThenClear117E(uint8_t slot)
{
    uint8_t nth;

    WR8(OBJ->sprite_attr[slot], 0x8F);
    (void)step_list(slot, 0xCDBC, false, 0xCDA5);
    if (DEC8(OBJ->work_l[slot]) == 0) {
        ClearObject(slot);                            /* a tail jump */
        return;
    }
    for (nth = 0; nth < 0x08; nth++) {
        uint8_t count;

        count = RD8(OBJ->work_l[slot]);
        if (count == rd8((uint16_t)(ShedKind9CThenClear117ECounts + nth))) {
            StartKind9CByIndex117E(slot, nth);
            return;
        }
    }
}

void abi_ShedKind9CThenClear117E(void)
{
    ShedKind9CThenClear117E(cpu.x);
}

/*
 * @routine 117E:5CB StartKind9CByIndex117E
 * @run 71:CDCB
 * WHAT IT DOES: Starts an object of kind $9C at the object's place in a free slot from $30, plays sound $15, gives
 * the new object the X and Y speed high bytes of the pair for index Y and moves it once by its speed (Stage 0B's
 * overlay).
 * HOW: FindFreeSlotFrom30, StartObjectAtPlace, SoundCommand, a table read by twice the index, ApplyVelocity with X
 * and Y swapped; X kept in zClimbStepBefore, the index in zBurstCount.
 * WAITS: no.
 * Entry: X the object, Y which of the eight pieces. Exit: X the object, read back from zRichterObject when a slot was
 * found.
 */
enum {
    StartKind9CByIndex117ESpeeds = 0xCDFE,   /* the X then Y speed high byte for each of the eight counts, two bytes each, e.g. $F8 $FC for the first */
};

void StartKind9CByIndex117E(uint8_t slot, uint8_t nth)
{
    shed_piece(slot, nth, 0x9C, 0x15, StartKind9CByIndex117ESpeeds, 0xCDD2, 0xCDD9, 0xCDDE, 0xCDF2);
}

void abi_StartKind9CByIndex117E(void)
{
    StartKind9CByIndex117E(cpu.x, cpu.y);
}

/*
 * @routine 117E:724 CrossScreenOnWave117E
 * @run 71:CF24
 * WHAT IT DOES: In state 0 starts the object from its record at Y $C0 (OBJ_START_ARG not 0) or the player's Y plus
 * $0C, and by the player's X and facing either at X $FFF0 facing left with X speed $0110 or at X $0110 with X speed
 * $FEF0; when PlayerDistanceSum's low two bits are 0 also sets OBJ_WORK_C $21, OBJ_WORK_F 1 and sprite attribute
 * $8C. After that plays the frame list at $CFF2 (2 added to a new frame while moving up), moves along X and along Y
 * by $0240 scaled by the cosine of OBJ_WORK_D, and adds $0280 to OBJ_WORK_D-E (Stage 0B's overlay).
 * HOW: LoadObjectRecord, reads of slot 0's Y, X and facing with compares of X against $78 and $88,
 * PlayerDistanceSum; then StepObjectFrames, ApplyVelocityX, ScaleByCosine, ApplyVelocityY and a 16-bit add.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CrossScreenOnWave117E(uint8_t slot)
{
    uint8_t x, value;
    bool from_left, carry = false;
    Sum sum;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xCF2C);
        if (RD8(OBJ->start_arg[slot]) != 0) {
            WR8(OBJ->y_hi[slot], 0);
            WR8(OBJ->y_lo[slot], 0xC0);
        } else {
            sum = add_bytes(RD8(OBJ->y_lo[0]), 0x0C, false);
            WR8(OBJ->y_lo[slot], sum.value);
            sum = add_bytes(RD8(OBJ->y_hi[0]), 0, sum.carry);
            WR8(OBJ->y_hi[slot], sum.value);
        }
        x = RD8(OBJ->x_lo[0]);
        from_left = false;
        if (x >= 0x88) {
            from_left = true;
            carry = true;
        } else if (x >= 0x78) {
            from_left = RD8(OBJ->facing_left[0]) != 0;
        }
        if (from_left) {
            WR8(OBJ->facing_left[slot], 0x01);
            WR8(OBJ->x_hi[slot], 0xFF);
            WR8(OBJ->x_lo[slot], 0xF0);
            WR8(OBJ->vx_hi[slot], 0x01);
            WR8(OBJ->vx_lo[slot], 0x10);
        } else {
            WR8(OBJ->x_hi[slot], 0x01);
            WR8(OBJ->x_lo[slot], 0x10);
            WR8(OBJ->vx_hi[slot], 0xFE);
            WR8(OBJ->vx_lo[slot], 0xF0);
        }
        jsr_push(0xCF8E);
        sum = PlayerDistanceSum(slot, carry);
        jsr_pop();
        if ((sum.value & 0x03) == 0) {
            WR8(OBJ->work_c[slot], 0x21);
            WR8(OBJ->work_f[slot], 0x01);
            WR8(OBJ->sprite_attr[slot], 0x8C);
        }
        return;
    }
    if (step_list(slot, 0xCFF2, true, 0xCFAD) == FRAME_CHANGED && (RD8(OBJ->vy_hi[slot]) & 0x80) != 0) {
        WR8(OBJ->frame[slot], (uint8_t)(RD8(OBJ->frame[slot]) + 0x02));
    }
    apply_velocity_x(slot, 0xCFC0);
    WR8(ZP->temp00, 0x40);
    WR8(ZP->temp01, 0x02);
    value = RD8(OBJ->work_d[slot]);
    jsr_push(0xCFCE);
    (void)ScaleByCosine(value);
    jsr_pop();
    WR8(OBJ->vy_hi[slot], RD8(ZP->product.hi));
    WR8(OBJ->vy_lo[slot], RD8(ZP->product.mid));
    jsr_push(0xCFDB);
    (void)ApplyVelocityY(slot);
    jsr_pop();
    (void)RD8(OBJ->work_f[slot]);                     /* read, and not used */
    value = RD8(OBJ->work_e[slot]);
    sum = add_bytes(value, 0x80, false);
    WR8(OBJ->work_e[slot], sum.value);
    value = RD8(OBJ->work_d[slot]);
    sum = add_bytes(value, 0x02, sum.carry);
    WR8(OBJ->work_d[slot], sum.value);
}

void abi_CrossScreenOnWave117E(void)
{
    CrossScreenOnWave117E(cpu.x);
}

/*
 * @routine 117F:152 StartFromRecord117F
 * @run 71:D152
 * WHAT IT DOES: Starts the object from its record (Stage 0B's overlay).
 * HOW: LoadObjectRecord.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartFromRecord117F(uint8_t slot)
{
    load_record(slot, 0xD155);
}

void abi_StartFromRecord117F(void)
{
    StartFromRecord117F(cpu.x);
}

/*
 * @routine 117F:266 ActByStateThenHoldPrevious117F
 * @run 71:D266
 * WHAT IT DOES: Counts OBJ_WORK_I up, faces the player in some states (FacePlayerInStates117F_296), goes to state 5
 * once dead (State5WhenDead117F), takes its frame's hit box (HitBoxByFrameRow117F), runs its state's routine
 * (JumpByStateTable117F278) and then HoldPreviousWhileHealth17_117F (Stage 0B's overlay).
 * HOW: INC, four calls, a jump.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ActByStateThenHoldPrevious117F(uint8_t slot)
{
    INC8(OBJ->work_i[slot]);
    cpu.x = slot;                                     /* the routines called read X */
    jsr_push(0xD26C);
    FacePlayerInStates117F_296(slot);
    jsr_pop();
    jsr_push(0xD26F);
    State5WhenDead117F(slot);
    jsr_pop();
    jsr_push(0xD272);
    HitBoxByFrameRow117F(slot);
    jsr_pop();
    call_routine(0xD275, 0xD278);                     /* JumpByStateTable117F278 */
    HoldPreviousWhileHealth17_117F(cpu.x);
}

void abi_ActByStateThenHoldPrevious117F(void)
{
    ActByStateThenHoldPrevious117F(cpu.x);
}

/*
 * @routine 117F:2B7 State5WhenDead117F
 * @run 71:D2B7
 * WHAT IT DOES: An object in a state below 5 with OBJ_HIT_STATUS bit 7 set restarts its animation in state 5,
 * substate 0 (Stage 0B's overlay).
 * HOW: A compare of the state, a test of bit 7, stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its caller reads nothing more.
 */
void State5WhenDead117F(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) < 0x05 && (RD8(OBJ->hit_status[slot]) & 0x80) != 0) {
        restart_animation_of(slot);
        WR8(OBJ->state[slot], 0x05);
        WR8(OBJ->substate[slot], 0);
    }
}

void abi_State5WhenDead117F(void)
{
    State5WhenDead117F(cpu.x);
}

/*
 * @routine 117F:328 HoldPreviousWhileHealth17_117F
 * @run 71:D328
 * WHAT IT DOES: With OBJ_WORK_J 0: while its health is $17 or more, puts the slot before it at its place with its
 * facing and sprite attribute and moves that slot once by the X and Y speed high bytes the table gives by its frame
 * less 2 (X turned round when facing left); once its health is below $17, steps that slot's state on, sets
 * OBJ_WORK_J to 1 and clears bits 0 and 1 of its OBJ_PACE (Stage 0B's overlay).
 * HOW: A compare of OBJ_HEALTH, INC, an AND, CopyObjectPlace, a table read by twice the frame less 2,
 * NegateVelocityX and ApplyVelocity with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    HoldPreviousWhileHealth17_117FOffsets = 0xD810,   /* the X then Y speed high byte for each frame from 2, two bytes each, e.g. $F2 5 for frame 2, $FE 7 for frame 3 */
};

void HoldPreviousWhileHealth17_117F(uint8_t slot)
{
    uint8_t previous, entry, kept;

    if (RD8(OBJ->work_j[slot]) != 0) {
        return;
    }
    if (RD8(OBJ->health[slot]) < 0x17) {
        INC8(OBJ->state[slot - 1]);
        INC8(OBJ->work_j[slot]);
        WR8(OBJ->pace[slot], (uint8_t)(RD8(OBJ->pace[slot]) & 0xFC));
        return;
    }
    previous = (uint8_t)(slot - 1);
    jsr_push(0xD349);
    (void)CopyObjectPlace(slot, previous);
    jsr_pop();
    WR8(OBJ->facing_left[previous], RD8(OBJ->facing_left[slot]));
    WR8(OBJ->sprite_attr[previous], RD8(OBJ->sprite_attr[slot]));
    push8(slot);
    entry = (uint8_t)((uint8_t)(RD8(OBJ->frame[slot]) - 0x02) << 1);
    WR8(OBJ->vx_hi[previous], rd8((uint16_t)(HoldPreviousWhileHealth17_117FOffsets + entry)));
    WR8(OBJ->vy_hi[previous], rd8((uint16_t)(HoldPreviousWhileHealth17_117FOffsets + 1 + entry)));
    kept = pull8();
    if (RD8(OBJ->facing_left[previous]) != 0) {
        jsr_push(0xD374);
        (void)NegateVelocityX(previous);
        jsr_pop();
    }
    apply_velocity(previous, 0xD377);
    cpu.x = kept;
}

void abi_HoldPreviousWhileHealth17_117F(void)
{
    HoldPreviousWhileHealth17_117F(cpu.x);
}

/*
 * @routine 117F:3BE LockScrollAtScreen3_117F
 * @run 71:D3BE
 * WHAT IT DOES: Once ScrollXHiScreen is 3, sets the scroll's start along X (ScrollXMinHi) to 3, OBJ_WORK_D to $60
 * and HitAttackFlags to 2, and steps the substate on (Stage 0B's overlay).
 * HOW: A compare, stores, INC.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LockScrollAtScreen3_117F(uint8_t slot)
{
    if (RD8(SCROLLE->x_hi_screen[0]) == 0x03) {
        WR8(SCROLLLIM->x_min_hi, 0x03);
        WR8(OBJ->work_d[slot], 0x60);
        wr8((uint16_t)(HitAttackFlags), 0x02);
        INC8(OBJ->substate[slot]);
    }
}

void abi_LockScrollAtScreen3_117F(void)
{
    LockScrollAtScreen3_117F(cpu.x);
}

/*
 * @routine 117F:6AB PlayD6D2ShedKind9E117F
 * @run 71:D6AB
 * WHAT IT DOES: Sets sprite attribute $10 and plays the frame list at $D6D2; while it runs counts OBJ_WORK_D down
 * and starts its $9E objects on their counts (StartKind9EOnCount117F); when it ends clears the object with
 * OBJ_START_ARG not 0, or else sets frame 0 and steps the substate on (Stage 0B's overlay).
 * HOW: A store, StepObjectFrames, DEC and a jump, or ClearObject, or stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void PlayD6D2ShedKind9E117F(uint8_t slot)
{
    WR8(OBJ->sprite_attr[slot], 0x10);
    if (step_list(slot, 0xD6D2, false, 0xD6BB) != FRAME_LIST_ENDED) {
        DEC8(OBJ->work_d[slot]);
        StartKind9EOnCount117F(slot);
        return;
    }
    if (RD8(OBJ->start_arg[slot]) != 0) {
        ClearObject(slot);                            /* a tail jump */
        return;
    }
    WR8(OBJ->frame[slot], 0);
    INC8(OBJ->substate[slot]);
}

void abi_PlayD6D2ShedKind9E117F(void)
{
    PlayD6D2ShedKind9E117F(cpu.x);
}

/*
 * @routine 117F:6DD StartKind9EOnCount117F
 * @run 71:D6DD
 * WHAT IT DOES: When OBJ_WORK_D matches one of eight counts, starts an object of kind $9E at the object's place in
 * a free slot from $30, plays sound $18, gives the new object the X and Y speed high bytes of that count's pair and
 * moves it once by its speed (Stage 0B's overlay).
 * HOW: A search of the counts by Y, FindFreeSlotFrom30, StartObjectAtPlace, SoundCommand, a table read by twice the
 * index, ApplyVelocity with X and Y swapped; X kept in zClimbStepBefore, the index in zBurstCount.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    StartKind9EOnCount117FCounts = 0xD717,   /* the eight counts: $3F, $38, $30, $28, $20, $18, $10, $08 */
    StartKind9EOnCount117FSpeeds = 0xD71F,   /* the X then Y speed high byte for each count, two bytes each, e.g. $F8 4 for $3F */
};

void StartKind9EOnCount117F(uint8_t slot)
{
    uint8_t nth;

    for (nth = 0; nth < 0x08; nth++) {
        uint8_t count;

        count = RD8(OBJ->work_d[slot]);
        if (count == rd8((uint16_t)(StartKind9EOnCount117FCounts + nth))) {
            shed_piece(slot, nth, 0x9E, 0x18, StartKind9EOnCount117FSpeeds, 0xD6F3, 0xD6FA, 0xD6FF, 0xD713);
            return;
        }
    }
}

void abi_StartKind9EOnCount117F(void)
{
    StartKind9EOnCount117F(cpu.x);
}

/*
 * @routine 117F:764 StartOffsetByFacing117F
 * @run 71:D764
 * @stop D77E
 * WHAT IT DOES: In state 0 starts the object from its record, sets its X speed's high byte by its facing and its Y
 * speed's high byte to $1B, and moves it once by its speed; in any other state runs PlayD7B2HitBoxByFrame117F
 * (Stage 0B's overlay).
 * HOW: LoadObjectRecord, a table read by OBJ_FACING_LEFT, a store, ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    StartOffsetByFacing117FSpeeds = 0xD77E,   /* the X speed's high byte for each facing: $E0 facing right, $20 facing left */
};

void StartOffsetByFacing117F(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) != 0) {
        PlayD7B2HitBoxByFrame117F(slot);
        return;
    }
    load_record(slot, 0xD76C);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(StartOffsetByFacing117FSpeeds + RD8(OBJ->facing_left[slot]))));
    WR8(OBJ->vy_hi[slot], 0x1B);
    apply_velocity(slot, 0xD77D);
}

void abi_StartOffsetByFacing117F(void)
{
    StartOffsetByFacing117F(cpu.x);
}

/*
 * @routine 117F:780 PlayD7B2HitBoxByFrame117F
 * @run 71:D780
 * WHAT IT DOES: Plays the frame list at $D7B2, clearing the object when it ends; otherwise gives it the hit box
 * offsets and half sizes of the record its frame less $2C picks (Stage 0B's overlay).
 * HOW: StepObjectFrames, ClearObject, four table reads by four times the frame less $2C.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    PlayD7B2HitBoxByFrame117FBoxes = 0xD966,   /* for each frame from $2C to $33, four bytes: OBJ_HITBOX_DX, OBJ_HITBOX_DY, OBJ_HITBOX_HALF_W, OBJ_HITBOX_HALF_H, e.g. 0 4 4 4 for $2C, $EF 4 $0B 4 for $2D */
};

void PlayD7B2HitBoxByFrame117F(uint8_t slot)
{
    uint8_t box;

    if (step_list(slot, 0xD7B2, false, 0xD78B) == FRAME_LIST_ENDED) {
        ClearObject(slot);                            /* a tail jump */
        return;
    }
    box = (uint8_t)((uint8_t)(RD8(OBJ->frame[slot]) - 0x2C) << 2);
    WR8(OBJ->hitbox_dx[slot], rd8((uint16_t)(PlayD7B2HitBoxByFrame117FBoxes + box)));
    WR8(OBJ->hitbox_dy[slot], rd8((uint16_t)(PlayD7B2HitBoxByFrame117FBoxes + 1 + box)));
    WR8(OBJ->hitbox_half_w[slot], rd8((uint16_t)(PlayD7B2HitBoxByFrame117FBoxes + 2 + box)));
    WR8(OBJ->hitbox_half_h[slot], rd8((uint16_t)(PlayD7B2HitBoxByFrame117FBoxes + 3 + box)));
}

void abi_PlayD7B2HitBoxByFrame117F(void)
{
    PlayD7B2HitBoxByFrame117F(cpu.x);
}

/*
 * @routine 117F:7DF LeapByFacing117F
 * @run 71:D7DF
 * @stop D806
 * WHAT IT DOES: In substate 0 sets the X speed its facing gives and the Y speed's high byte to -2, clears bit 1 of
 * OBJ_LOOP_FLAGS (so it can be cleared far off screen) and steps the substate on; in any other substate runs
 * FallUnderGravity1180 (Stage 0B's overlay).
 * HOW: A table read by twice OBJ_FACING_LEFT, stores, an AND, INC.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    LeapByFacing117FSpeeds = 0xD806,   /* the X speed for each facing, a word each: $0180 facing right, $FE80 facing left */
};

void LeapByFacing117F(uint8_t slot)
{
    if (RD8(OBJ->substate[slot]) != 0) {
        FallUnderGravity1180(slot);
        return;
    }
    apply_velocity_by_facing(slot, LeapByFacing117FSpeeds);
    WR8(OBJ->vy_hi[slot], 0xFE);
    RMW8(OBJ->loop_flags[slot], flags, flags & 0xFD);
    INC8(OBJ->substate[slot]);
}

void abi_LeapByFacing117F(void)
{
    LeapByFacing117F(cpu.x);
}

/*
 * @routine 1180:00A FallUnderGravity1180
 * @run 71:D80A
 * WHAT IT DOES: Adds gravity to the object's Y speed and moves it by its speed (Stage 0B's overlay).
 * HOW: ApplyGravity and ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FallUnderGravity1180(uint8_t slot)
{
    jsr_push(0xD80D);
    (void)ApplyGravity(slot);
    jsr_pop();
    (void)ApplyVelocity(slot);                        /* a tail jump */
}

void abi_FallUnderGravity1180(void)
{
    FallUnderGravity1180(cpu.x);
}

/*
 * @routine 1180:18E FrameByStartArg1180
 * @run 71:D98E
 * WHAT IT DOES: In state 0 starts the object from its record with frame OBJ_START_ARG and sprite set 6 (Stage 0B's
 * overlay).
 * HOW: LoadObjectRecord and stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FrameByStartArg1180(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xD996);
        WR8(OBJ->frame[slot], RD8(OBJ->start_arg[slot]));
        WR8(OBJ->sprite_set[slot], 0x06);
    }
}

void abi_FrameByStartArg1180(void)
{
    FrameByStartArg1180(cpu.x);
}
