/*
 * Routines of Stage 0A's overlays: object states, their jump tables and the pieces they fall or branch into, and the stage's scroll set-up.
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
#include "calls_b3.h"
#include "calls_b4.h"
#include "calls_b6.h"
#include "calls_b14.h"
#include "calls_b37.h"
#include "calls_b38.h"
#include "calls_b41.h"
#include "leaf_b3.h"
#include "stage0a_objects_c.h"

enum {
    SCROLL_CLEAR = 0x0030, COLUMN_BLOCKS_CLEAR = 0x0088,
    FRAME_STAND = 0x74
};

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

/* ListByRowThenBox101C with its row in Y, as it takes it; true (Z set) when the list ended. */
static bool list_ended_by_row(uint8_t slot, uint8_t row, uint16_t ret)
{
    FrameStep step;

    jsr_push(ret);
    step = ListByRowThenBox101C(slot, row);
    jsr_pop();
    return step == FRAME_LIST_ENDED;
}

/* Points zTemp10-11 at the frame list and steps it. */
static FrameStep step_list(uint8_t slot, uint16_t list, uint16_t ret, uint8_t *y)
{
    FrameStep step;

    WR8(ZP->temp10, (uint8_t)list);
    WR8(ZP->temp11, (uint8_t)(list >> 8));
    jsr_push(ret);
    step = StepObjectFrames(slot, y);
    jsr_pop();
    return step;
}

static void restart_animation_of(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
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

/* One load of the stage entry with zField8E kept on the stack around it; the registers as the code holds them. */
static StageRegs load_entry_keeping_flags(StageRegs r, uint16_t ret, StageExit (*load)(void))
{
    uint8_t flags = RD8(ZP->field8e);

    r.a = flags;
    r.nz = flags;
    stage_regs_load_shim(r);
    push8(flags);
    jsr_push(ret);
    r = stage_regs_after(load(), r);
    jsr_pop();
    flags = pull8();
    WR8(ZP->field8e, flags);
    r.a = flags;
    r.nz = flags;
    return r;
}

/* The two block moves that clear the scroll state; a block move pushes Y, A and X, so the registers go in first. */
static void clear_scroll_state(StageRegs r)
{
    stage_regs_load_shim(r);
    tai(KernelZeros, ADDR_OF(SCROLL->x_frac[0]), SCROLL_CLEAR);
    tai(KernelZeros, Scroll3E66, COLUMN_BLOCKS_CLEAR);
}

/* A set-up of the resident stage at run, entered with the registers as they stand. */
static StageRegs stage_set_up(StageRegs r, uint16_t ret, uint16_t run)
{
    stage_regs_load_shim(r);
    call_routine(ret, run);
    return stage_regs_from_cpu_shim(r);
}

/* DrawTileScript of item, group 0, as a call. */
static void draw_script(uint8_t item, uint16_t ret)
{
    jsr_push(ret);
    (void)DrawTileScript(item, 0);
    jsr_pop();
}

/* The object's tile script: item OBJ_WORK_F plus OBJ_WORK_E. */
static void draw_work_script(uint8_t slot, uint16_t ret)
{
    uint8_t item;

    item = RD8(OBJ->work_f[slot]);
    item = (uint8_t)(item + RD8(OBJ->work_e[slot]));
    draw_script(item, ret);
}

/* Adds a random -$10 to $0F, made in zTemp00-01, to one coordinate of the new object. */
static void scatter(uint16_t low_column, uint16_t high_column, uint8_t object, uint16_t ret)
{
    uint8_t value, coordinate;
    Sum sum;

    WR8(ZP->temp01, 0);
    value = random_byte(ret);
    sum = sub_bytes((uint8_t)(value & 0x1F), 0x10, true);
    WR8(ZP->temp00, sum.value);
    if (!sum.carry) {
        DEC8(ZP->temp01);
    }
    coordinate = RD8_IDX(low_column, object);
    sum = add_bytes(coordinate, RD8(ZP->temp00), false);
    WR8_IDX(low_column, object, sum.value);
    coordinate = RD8_IDX(high_column, object);
    sum = add_bytes(coordinate, RD8(ZP->temp01), sum.carry);
    WR8_IDX(high_column, object, sum.value);
}

StageExit SetUpStageScrollTwiceAt(StageRegs r, uint16_t effects, uint16_t first_set_up, uint16_t second_set_up,
                                  StageExit (*load)(void))
{
    StageExit end;
    ObjArm mapped;
    uint8_t a;

    a = RD8(SCROLLE->x_hi_screen[0]);
    WR8(ZP->bios_a.lo, a);
    a = RD8(SCROLL->x_lo[0]);
    WR8(ZP->bios_a.hi, a);
    r.a = a;
    r.nz = a;
    clear_scroll_state(r);
    WR8(OBJ->sprite_flip[0], 0);
    r = load_entry_keeping_flags(r, 0x891B, load);
    jsr_push(0x8921);
    mapped = MapOverlayBank7();
    jsr_pop();
    r.a = mapped.sum.value;
    r.nz = mapped.sum.value;
    r.c = mapped.sum.carry;
    r.v = mapped.sum.overflow;
    r = stage_set_up(r, 0x8924, first_set_up);
    r.y = RD8(ZP->raster_effect);
    a = rd8((uint16_t)(effects + r.y));
    r.a = a;
    r.nz = a;
    if (a != 0) {
        clear_scroll_state(r);
        r = load_entry_keeping_flags(r, 0x893E, load);
        r = stage_set_up(r, 0x8944, second_set_up);
    }
    clear_scroll_state(r);
    end = load();                                                        /* falls into $8952 */
    if ((end.set & EXIT_X) == 0) {
        end.x = r.x;
        end.set |= EXIT_X;
    }
    if ((end.set & EXIT_V) == 0) {
        end.v = r.v;
        end.set |= EXIT_V;
    }
    return end;
}

/*
 * @routine 100E:0FB SetUpStageScrollTwice100E
 * @run 6B:88FB
 * WHAT IT DOES: Keeps the camera's X (ScrollXHiScreen and ScrollXLo) in zBiosAl-Ah, clears the scroll state, the
 * column blocks and the player's sprite flip, loads the section's entry (zField8E kept), maps overlay bank 7 and
 * runs StageSetUpScroll; when the table gives 1 for zRasterEffect, clears and loads again and runs
 * StageSetUpScrollByEffect; then clears the scroll state once more and falls into LoadStageEntryQ (Stage 0A's
 * overlay).
 * HOW: TAI block clears from KernelZeros, LoadStageEntryQ between a PHA and PLA of zField8E, MapOverlayBank7,
 * StageSetUpScroll, a table read by zRasterEffect, StageSetUpScrollByEffect.
 * WAITS: no.
 * Entry: X and Y as the block moves push them. Exit: as LoadStageEntry; X and V as the set-up code left them.
 */
enum {
    SetUpStageScrollTwice100EEffects = 0x88CE,   /* 1 for each raster effect ($00 to $1D) that has the second set-up, else 0 */
};

StageExit SetUpStageScrollTwice100E(void)
{
    return SetUpStageScrollTwiceAt(stage_regs_entry_shim(), SetUpStageScrollTwice100EEffects, 0xA94C, 0xA9B1,
                                   LoadStageEntryQ);
}

void abi_SetUpStageScrollTwice100E(void)
{
    stage_exit_shim(SetUpStageScrollTwice100E());
}

/*
 * @routine 101B:4F0 SlowPlayB971AndLand101B
 * @run 70:B4F0
 * WHAT IT DOES: Takes the facing's step off the X speed (SlowByFacing101B) and plays the frame list at $B971
 * (ListByRowThenBox101C); when it ends restarts in state 2 (RestartIntoStateTwo101B), else moves and lands with
 * probe height 4 (Stage 0A's overlay).
 * HOW: Two calls, then a jump or MoveAndLand.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SlowPlayB971AndLand101B(uint8_t slot)
{
    uint8_t column;

    jsr_push(0xB4F3);
    SlowByFacing101B(slot);
    jsr_pop();
    if (list_ended_by_row(slot, 0x14, 0xB4F8)) {
        RestartIntoStateTwo101B(slot);
        return;
    }
    column = cpu.y;                                   /* Y and C as the list left them go into the move */
    jsr_push(0xB502);
    (void)MoveAndLand(4, slot, column, (cpu.p & P_C) != 0);
    jsr_pop();
}

void abi_SlowPlayB971AndLand101B(void)
{
    SlowPlayB971AndLand101B(cpu.x);
}

/*
 * @routine 101B:56D LandSlowPlayB913_101B
 * @run 70:B56D
 * WHAT IT DOES: Moves and lands with probe height 4, takes the facing's step off the X speed (SlowByFacing101B) and
 * plays the frame list at $B913; when it ends restarts in state 2 (RestartIntoStateTwo101B) (Stage 0A's overlay).
 * HOW: MoveAndLand, two calls, a call on Z.
 * WAITS: no.
 * Entry: X the object; Y and C as the caller left them (MoveAndLand takes them). Exit: X kept; no caller reads more
 * (it ends an object's handler).
 */
void LandSlowPlayB913_101B(uint8_t slot, uint8_t column, bool carry)
{
    jsr_push(0xB572);
    (void)MoveAndLand(4, slot, column, carry);
    jsr_pop();
    jsr_push(0xB575);
    SlowByFacing101B(slot);
    jsr_pop();
    if (list_ended_by_row(slot, 0x08, 0xB57A)) {
        jsr_push(0xB57F);
        RestartIntoStateTwo101B(slot);
        jsr_pop();
    }
}

void abi_LandSlowPlayB913_101B(void)
{
    LandSlowPlayB913_101B(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 101B:59F LandByRow16ThenLand101B
 * @run 70:B59F
 * WHAT IT DOES: In substate 0 plays list row $10 and lands as LandInTwoSteps101B does from $B5B5; in any other
 * substate runs PlayRow14ThenRestart101B (Stage 0A's overlay).
 * HOW: A test of OBJ_SUBSTATE and a branch into LandInTwoSteps101B's pieces.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LandByRow16ThenLand101B(uint8_t slot)
{
    if (RD8(OBJ->substate[slot]) != 0) {
        PlayRow14ThenRestart101B(slot);
        return;
    }
    (void)list_ended_by_row(slot, 0x10, 0xB5A9);
    StopOnLandingThenStep101B(slot, cpu.y, (cpu.p & P_C) != 0);   /* Y and C as the list left them */
}

void abi_LandByRow16ThenLand101B(void)
{
    LandByRow16ThenLand101B(cpu.x);
}

/*
 * @routine 101B:5D0 FacePlayerIntoState8_101B
 * @run 70:B5D0
 * WHAT IT DOES: Sets OBJ_WORK_E 6, faces the player with that side's X speed (SpeedByPlayerSide101B) and starts
 * state 8 with its animation from the start (Stage 0A's overlay).
 * HOW: A store, a call, stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FacePlayerIntoState8_101B(uint8_t slot)
{
    WR8(OBJ->work_e[slot], 6);
    jsr_push(0xB5D8);
    SpeedByPlayerSide101B(slot);
    jsr_pop();
    WR8(OBJ->state[slot], 8);
    WR8(OBJ->substate[slot], 0);
    restart_animation_of(slot);
}

void abi_FacePlayerIntoState8_101B(void)
{
    FacePlayerIntoState8_101B(cpu.x);
}

/*
 * @routine 101B:657 PlayB8E2ThenRestart101B
 * @run 70:B657
 * WHAT IT DOES: Plays the frame list at $B8E2; when it ends restarts in state 2 (RestartIntoStateTwo101B) (Stage
 * 0A's overlay).
 * HOW: ListByRowThenBox101C, then a call on Z.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void PlayB8E2ThenRestart101B(uint8_t slot)
{
    if (list_ended_by_row(slot, 0x06, 0xB65C)) {
        jsr_push(0xB661);
        RestartIntoStateTwo101B(slot);
        jsr_pop();
    }
}

void abi_PlayB8E2ThenRestart101B(void)
{
    PlayB8E2ThenRestart101B(cpu.x);
}

/*
 * @routine 101B:67A LandTwiceThenChoose101B
 * @run 70:B67A
 * WHAT IT DOES: Plays list row 0; when it ends counts OBJ_SUBSTATE up and, at 2, OBJ_WORK_E and sets the speed
 * again; then moves on as LandThenChoose101B does (Stage 0A's overlay).
 * HOW: CLY, the list, compares and branches into LandThenChoose101B's pieces.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LandTwiceThenChoose101B(uint8_t slot)
{
    uint8_t landings;

    /* MoveThenPounceOrChoose101B takes Y and C as they stand: from the list, or C from the compare below. */
    if (!list_ended_by_row(slot, 0, 0xB67E)) {
        if ((cpu.p & P_C) == 0) {
            ChooseByPlayer101B(slot);
            return;
        }
        MoveThenPounceOrChoose101B(slot, cpu.y, (cpu.p & P_C) != 0);
        return;
    }
    INC8(OBJ->substate[slot]);
    landings = RD8(OBJ->substate[slot]);
    abi_flag(P_C, landings >= 2);
    if (landings == 2) {
        Speed101B left;

        INC8(OBJ->work_e[slot]);
        jsr_push(0xB694);
        left = SpeedByPlayerSide101B(slot);
        jsr_pop();
        MoveThenPounceOrChoose101B(slot, left.y, left.carry);
        return;
    }
    MoveThenPounceOrChoose101B(slot, cpu.y, (cpu.p & P_C) != 0);
}

void abi_LandTwiceThenChoose101B(void)
{
    LandTwiceThenChoose101B(cpu.x);
}

/*
 * @routine 101B:725 PlayerMovesAsFacing101B
 * @run 70:B725
 * WHAT IT DOES: Says whether the player (slot 0) has an X speed and whether its sign matches the object's facing
 * (Stage 0A's overlay).
 * HOW: An ORA of slot 0's X speed bytes, two ROLs of the high byte, an EOR with OBJ_FACING_LEFT, AND #$01.
 * WAITS: no.
 * Entry: X the object. Exit: C clear (false) when the player's X speed is 0; else C set and A (differs) 0 (Z set)
 * when the speed is negative and the object faces left or the speed is positive and it faces right, 1 otherwise.
 * Callers (ChooseByPlayer101B, PounceChoice101B) read C and Z.
 */
bool PlayerMovesAsFacing101B(uint8_t slot, uint8_t *differs)
{
    uint8_t speed;

    speed = RD8(OBJ->vx_lo[0]);
    speed = (uint8_t)(speed | RD8(OBJ->vx_hi[0]));
    if (speed == 0) {
        *differs = 0;
        return false;
    }
    speed = (uint8_t)(RD8(OBJ->vx_hi[0]) >> 7);       /* two ROLs bring the sign into bit 0 */
    *differs = (uint8_t)((speed ^ RD8(OBJ->facing_left[slot])) & 0x01);
    return true;
}

void abi_PlayerMovesAsFacing101B(void)
{
    uint8_t differs;
    bool moving = PlayerMovesAsFacing101B(cpu.x, &differs);

    cpu.a = differs;
    abi_nz(differs);
    abi_flag(P_C, moving);
}

/*
 * @routine 101C:310 FacePlayerNextIfNear101C
 * @run 70:BB10
 * WHAT IT DOES: Turns the object to face the player; with the player less than $50 away steps the state on, else
 * runs CountWorkFThenState3_101C (Stage 0A's overlay).
 * HOW: SideOfPlayer's bit 0 into OBJ_FACING_LEFT, DistanceXToPlayer and a compare, INC or a jump.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FacePlayerNextIfNear101C(uint8_t slot)
{
    PlayerDistance d;

    WR8(OBJ->facing_left[slot], side_of_player(slot, 0xBB13));
    jsr_push(0xBB1B);
    d = DistanceXToPlayer(slot);
    jsr_pop();
    if (d.distance >= 0x50) {
        CountWorkFThenState3_101C(slot);
        return;
    }
    INC8(OBJ->state[slot]);
}

void abi_FacePlayerNextIfNear101C(void)
{
    FacePlayerNextIfNear101C(cpu.x);
}

/*
 * @routine 101C:326 WalkOnFrameChange101C
 * @run 70:BB26
 * @stop BB62
 * WHAT IT DOES: Plays the frame list at $BB62; on each frame change sets the X speed its facing gives and moves
 * with BounceAtWalls (zProduct1 6); on turning at a wall goes to state 3 (ToState3_101C), and once the player is
 * $5C or more away shows frame $74, sets OBJ_WORK_F $10 and steps the state back (Stage 0A's overlay).
 * HOW: StepObjectFrames, a speed read by twice the facing, BounceAtWalls, DistanceXToPlayer, stores and DEC.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    WalkOnFrameChange101CSpeeds = 0xBB6B,   /* the X speed for facing right ($0400) and left ($FC00), a word each */
};

void WalkOnFrameChange101C(uint8_t slot)
{
    uint8_t y = 0, speed;
    PlayerDistance d;

    if (step_list(slot, 0xBB62, 0xBB31, &y) != FRAME_CHANGED) {
        return;
    }
    speed = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(WalkOnFrameChange101CSpeeds + 1 + speed)));
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(WalkOnFrameChange101CSpeeds + speed)));
    WR8(ZP->product.mid, 6);
    cpu.x = slot;
    cpu.y = speed;
    call_routine(0xBB4B, 0xAB3A);                     /* the loaded stage's BounceAtWalls: C set when it turned */
    if ((cpu.p & P_C) != 0) {
        ToState3_101C(slot);
        return;
    }
    jsr_push(0xBB50);
    d = DistanceXToPlayer(slot);
    jsr_pop();
    if (d.distance >= 0x5C) {
        WR8(OBJ->frame[slot], FRAME_STAND);
        WR8(OBJ->work_f[slot], 0x10);
        DEC8(OBJ->state[slot]);
    }
}

void abi_WalkOnFrameChange101C(void)
{
    WalkOnFrameChange101C(cpu.x);
}

/*
 * @routine 101C:36F CountWorkFThenState3_101C
 * @run 70:BB6F
 * WHAT IT DOES: Counts OBJ_WORK_F down (CountDownWorkF101C); when it is already 0 falls into ToState3_101C (Stage
 * 0A's overlay).
 * HOW: A test, then one of the two pieces.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CountWorkFThenState3_101C(uint8_t slot)
{
    if (RD8(OBJ->work_f[slot]) != 0) {
        CountDownWorkF101C(slot);
        return;
    }
    ToState3_101C(slot);                              /* falls into $BB74 */
}

void abi_CountWorkFThenState3_101C(void)
{
    CountWorkFThenState3_101C(cpu.x);
}

/*
 * @routine 101C:374 ToState3_101C
 * @run 70:BB74
 * WHAT IT DOES: Puts the object in state 3, substate 0 (Stage 0A's overlay).
 * HOW: Two stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ToState3_101C(uint8_t slot)
{
    WR8(OBJ->state[slot], 3);
    WR8(OBJ->substate[slot], 0);
}

void abi_ToState3_101C(void)
{
    ToState3_101C(cpu.x);
}

/*
 * @routine 101C:37D CountDownWorkF101C
 * @run 70:BB7D
 * WHAT IT DOES: Counts OBJ_WORK_F down by one (Stage 0A's overlay).
 * HOW: DEC.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CountDownWorkF101C(uint8_t slot)
{
    DEC8(OBJ->work_f[slot]);
}

void abi_CountDownWorkF101C(void)
{
    CountDownWorkF101C(cpu.x);
}

/*
 * @routine 101C:686 BySubstateUnlessWorkL101C
 * @run 70:BE86
 * WHAT IT DOES: With OBJ_WORK_L not 0 runs FacePlayerNextIfNear101C; else runs the routine for the object's
 * substate (Stage 0A's overlay).
 * HOW: A test, then a jump or a jump table by the substate.
 * WAITS: no.
 * Entry: X the object. Exit: as the routine it goes to.
 */
enum {
    BySubstateUnlessWorkL101CJumps = 0xBEA0,   /* the routine for each substate 0 to 3, a word each ($BEA8, $BEC0, $BEED, $BF02) */
};

void BySubstateUnlessWorkL101C(uint8_t slot)
{
    if (RD8(OBJ->work_l[slot]) != 0) {
        FacePlayerNextIfNear101C(slot);
        return;
    }
    jump_through(BySubstateUnlessWorkL101CJumps, RD8(OBJ->substate[slot]), slot);
}

void abi_BySubstateUnlessWorkL101C(void)
{
    BySubstateUnlessWorkL101C(cpu.x);
}

/*
 * @routine 101C:702 CountAnimTimerThenNextState101C
 * @run 70:BF02
 * WHAT IT DOES: Counts OBJ_ANIM_TIMER down; at zero sets OBJ_WORK_L 1 and steps the state on with substate 0 and
 * the animation from the start (Stage 0A's overlay).
 * HOW: DEC, then stores and INC.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CountAnimTimerThenNextState101C(uint8_t slot)
{
    if (DEC8(OBJ->anim_timer[slot]) != 0) {
        return;                                       /* the branch to the RTS at $BF01 */
    }
    WR8(OBJ->work_l[slot], 1);
    INC8(OBJ->state[slot]);
    WR8(OBJ->substate[slot], 0);
    restart_animation_of(slot);
}

void abi_CountAnimTimerThenNextState101C(void)
{
    CountAnimTimerThenNextState101C(cpu.x);
}

/*
 * @routine 101C:719 HopBackOrWalk101C
 * @run 70:BF19
 * WHAT IT DOES: In substate 0: with the X low byte from $18 to $E7, faces the player and runs
 * WalkOnFrameChange101C; else sets a Y speed of $FA00 and an X speed of $FE40 (turned round when facing left),
 * frame $81, and steps the substate on. In substate 1 runs LandThenFrame74_101C; later counts OBJ_ANIM_TIMER down
 * and at zero goes back to substate 0 with the animation from the start (Stage 0A's overlay).
 * HOW: Compares of OBJ_X_LO, SideOfPlayer, a jump; stores and NegateVelocityX; DEC and stores.
 * WAITS: no.
 * Entry: X the object; Y and C as the caller left them (LandThenFrame74_101C takes them). Exit: X kept; no caller
 * reads more (it ends an object's handler).
 */
void HopBackOrWalk101C(uint8_t slot, uint8_t y, bool carry)
{
    uint8_t substate, x;

    substate = RD8(OBJ->substate[slot]);
    if (substate == 0) {
        x = RD8(OBJ->x_lo[slot]);
        if (x < 0xE8 && x >= 0x18) {
            WR8(OBJ->facing_left[slot], side_of_player(slot, 0xBF2C));
            WalkOnFrameChange101C(slot);
            return;
        }
        WR8(OBJ->vy_lo[slot], 0x00);
        WR8(OBJ->vy_hi[slot], 0xFA);                  /* Y speed $FA00 */
        WR8(OBJ->vx_lo[slot], 0x40);
        WR8(OBJ->vx_hi[slot], 0xFE);                  /* X speed $FE40 */
        if (RD8(OBJ->facing_left[slot]) != 0) {
            jsr_push(0xBF50);
            (void)NegateVelocityX(slot);
            jsr_pop();
        }
        WR8(OBJ->frame[slot], 0x81);
        INC8(OBJ->substate[slot]);
        return;
    }
    if (substate == 1) {
        cpu.y = y;
        abi_flag(P_C, carry);
        LandThenFrame74_101C(slot, cpu.y);
        return;
    }
    if (DEC8(OBJ->anim_timer[slot]) == 0) {
        WR8(OBJ->substate[slot], 0);
        restart_animation_of(slot);
    }
}

void abi_HopBackOrWalk101C(void)
{
    HopBackOrWalk101C(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 101D:58A SetSpeedAwayFromPlayer101D
 * @run 71:C58A
 * @stop C5B9
 * WHAT IT DOES: Plays the frame list at $C5F0; in substate 0 keeps the side of the player in OBJ_WORK_H, takes an X
 * speed of 4 pixels away from the player, sets OBJ_WORK_G $40 and steps the substate on; in any other substate runs
 * MoveXAndAccelerate101D (Stage 0A's overlay).
 * HOW: StepObjectFrames, SideOfPlayer's bit 0, a word read by it, stores and INC; or the piece.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    SetSpeedAwayFromPlayer101DSpeeds = 0xC5B9,   /* the X speed when right of the player ($0400) and when left ($FC00), a word each */
};

void SetSpeedAwayFromPlayer101D(uint8_t slot)
{
    uint8_t y = 0, side, entry;

    (void)step_list(slot, 0xC5F0, 0xC595, &y);
    if (RD8(OBJ->substate[slot]) != 0) {
        MoveXAndAccelerate101D(slot);
        return;
    }
    side = side_of_player(slot, 0xC59D);
    WR8(OBJ->work_h[slot], side);
    entry = (uint8_t)(side << 1);
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(SetSpeedAwayFromPlayer101DSpeeds + entry)));
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(SetSpeedAwayFromPlayer101DSpeeds + 1 + entry)));
    WR8(OBJ->work_g[slot], 0x40);
    INC8(OBJ->substate[slot]);
}

void abi_SetSpeedAwayFromPlayer101D(void)
{
    SetSpeedAwayFromPlayer101D(cpu.x);
}

/*
 * @routine 101D:5BD MoveXAndAccelerate101D
 * @run 71:C5BD
 * WHAT IT DOES: Moves the object along X and adds to its X speed the step its side of the player (OBJ_WORK_H)
 * gives, back toward the player; when OBJ_WORK_G counts to zero sets OBJ_HITBOX_ON 2, restarts the animation and
 * steps the state back (Stage 0A's overlay).
 * HOW: ApplyVelocityX, a 16-bit add of a word by twice OBJ_WORK_H, DEC, stores.
 * WAITS: no.
 * Entry: X the object; D clear. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    MoveXAndAccelerate101DSteps = 0xC5EC,   /* the X speed step when right of the player (-$0020) and when left (+$0020), a word each */
};

void MoveXAndAccelerate101D(uint8_t slot)
{
    uint8_t entry, speed;
    Sum sum;

    apply_velocity_x(slot, 0xC5C0);
    entry = (uint8_t)(RD8(OBJ->work_h[slot]) << 1);
    speed = RD8(OBJ->vx_lo[slot]);
    sum = add_bytes(speed, rd8((uint16_t)(MoveXAndAccelerate101DSteps + entry)), false);
    WR8(OBJ->vx_lo[slot], sum.value);
    speed = RD8(OBJ->vx_hi[slot]);
    sum = add_bytes(speed, rd8((uint16_t)(MoveXAndAccelerate101DSteps + 1 + entry)), sum.carry);
    WR8(OBJ->vx_hi[slot], sum.value);
    if (DEC8(OBJ->work_g[slot]) == 0) {
        WR8(OBJ->hitbox_on[slot], 2);
        restart_animation_of(slot);
        DEC8(OBJ->state[slot]);
    }
}

void abi_MoveXAndAccelerate101D(void)
{
    MoveXAndAccelerate101D(cpu.x);
}

/*
 * @routine 101D:6F3 StartBySlotThenFall101D
 * @run 71:C6F3
 * WHAT IT DOES: In state 0 starts the object from its record, moves it once by the offset its slot ($10 to $18)
 * gives, which sets the nine slots in a three by three square, and gives it the speed its slot gives; in any other
 * state runs PlayC792AndFall101D (Stage 0A's overlay).
 * HOW: LoadObjectRecord, four reads by four times the slot less $10, ApplyVelocity, four more reads.
 * WAITS: no.
 * Entry: X the object; D clear. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    StartBySlotThenFall101DOffsets = 0xC739,   /* the first move's X then Y (8.8 words) for each slot $10 to $18: X -6, 0 or 6 and Y -8, 0 or 8 */
    StartBySlotThenFall101DSpeeds = 0xC75D,   /* the X then Y speed (8.8 words) for each slot $10 to $18, e.g. $FED0,$FE00 for slot $10 */
};

void StartBySlotThenFall101D(uint8_t slot)
{
    uint8_t entry;

    if (RD8(OBJ->state[slot]) != 0) {
        PlayC792AndFall101D(slot);
        return;
    }
    load_record(slot, 0xC6FE);
    entry = (uint8_t)((uint8_t)(slot - 0x10) << 2);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(StartBySlotThenFall101DOffsets + 1 + entry)));
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(StartBySlotThenFall101DOffsets + entry)));
    WR8(OBJ->vy_hi[slot], rd8((uint16_t)(StartBySlotThenFall101DOffsets + 3 + entry)));
    WR8(OBJ->vy_lo[slot], rd8((uint16_t)(StartBySlotThenFall101DOffsets + 2 + entry)));
    apply_velocity(slot, 0xC720);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(StartBySlotThenFall101DSpeeds + 1 + entry)));
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(StartBySlotThenFall101DSpeeds + entry)));
    WR8(OBJ->vy_hi[slot], rd8((uint16_t)(StartBySlotThenFall101DSpeeds + 3 + entry)));
    WR8(OBJ->vy_lo[slot], rd8((uint16_t)(StartBySlotThenFall101DSpeeds + 2 + entry)));
}

void abi_StartBySlotThenFall101D(void)
{
    StartBySlotThenFall101D(cpu.x);
}

/*
 * @routine 101D:781 PlayC792AndFall101D
 * @run 71:C781
 * WHAT IT DOES: Plays the frame list at $C792, then falls under gravity and moves (Stage 0A's overlay).
 * HOW: StepObjectFrames, ApplyGravity, then a jump to ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void PlayC792AndFall101D(uint8_t slot)
{
    uint8_t y = 0;

    (void)step_list(slot, 0xC792, 0xC78C, &y);
    jsr_push(0xC78F);
    (void)ApplyGravity(slot);
    jsr_pop();
    (void)ApplyVelocity(slot);                        /* a tail jump */
}

void abi_PlayC792AndFall101D(void)
{
    PlayC792AndFall101D(cpu.x);
}

/*
 * @routine 101D:7D1 StartInState0_101D
 * @run 71:C7D1
 * WHAT IT DOES: In state 0 starts the object from its record; in any other state does nothing (Stage 0A's overlay).
 * HOW: A test and a jump to LoadObjectRecord.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartInState0_101D(uint8_t slot)
{
    uint8_t nz;
    bool carry;

    if (RD8(OBJ->state[slot]) == 0) {
        (void)LoadObjectRecord(slot, &nz, &carry);    /* a tail jump */
    }
}

void abi_StartInState0_101D(void)
{
    StartInState0_101D(cpu.x);
}

/*
 * @routine 101E:24E RestartAndCountWorkN101E
 * @run 71:CA4E
 * WHAT IT DOES: Restarts the animation, clears OBJ_WORK_P, steps the substate and OBJ_WORK_N on and sets OBJ_WORK_M
 * 1 (Stage 0A's overlay).
 * HOW: Stores and two INCs.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
void RestartAndCountWorkN101E(uint8_t slot)
{
    restart_animation_of(slot);
    WR8(OBJ->work_p[slot], 0);
    INC8(OBJ->substate[slot]);
    INC8(OBJ->work_n[slot]);
    WR8(OBJ->work_m[slot], 1);
}

void abi_RestartAndCountWorkN101E(void)
{
    RestartAndCountWorkN101E(cpu.x);
}

/*
 * @routine 101E:385 ByStateWhileSlot10IsC1_101E
 * @run 71:CB85
 * WHAT IT DOES: While slot $10 holds kind $C1 runs the routine for the object's state; else turns the object into
 * kind $9C in state 0 (Stage 0A's overlay).
 * HOW: A compare of slot $10's kind, two stores or a jump table by the state.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    ByStateWhileSlot10IsC1_101EJumps = 0xCBA7,   /* the routine for each state 0 to 3, a word each ($CBAF, $CBE5, $CCA5, $CCF5) */
};

void ByStateWhileSlot10IsC1_101E(uint8_t slot)
{
    if (RD8(OBJ->kind[0x10]) != 0xC1) {
        WR8(OBJ->kind[slot], 0x9C);
        WR8(OBJ->state[slot], 0);
        return;
    }
    jump_through(ByStateWhileSlot10IsC1_101EJumps, RD8(OBJ->state[slot]), slot);
}

void abi_ByStateWhileSlot10IsC1_101E(void)
{
    ByStateWhileSlot10IsC1_101E(cpu.x);
}

/*
 * @routine 101E:579 StartBySlotFrom11_101E
 * @run 71:CD79
 * WHAT IT DOES: In state 0 starts the object from its record with sprite set 7, sprite attribute $10 and frame $14
 * plus its slot less $11, moves it once by the speed high bytes its slot gives, then gives it the full speed its
 * slot gives; in any other state runs SpawnInTurnAndFall101E (Stage 0A's overlay).
 * HOW: LoadObjectRecord, stores, two reads by twice the slot less $11, ApplyVelocity, four reads by four times it.
 * WAITS: no.
 * Entry: X the object; D clear. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    StartBySlotFrom11_101EMoves = 0xCC82,   /* the first move's X speed high byte then Y speed high byte for each slot from $11, two bytes each (nine pairs stand before the code at $CC94) */
    StartBySlotFrom11_101ESpeeds = 0xCDCB,   /* the X then Y speed (8.8 words) for each slot $11 to $18, e.g. $FF20,$FE00 for slot $11 */
};

void StartBySlotFrom11_101E(uint8_t slot)
{
    uint8_t nth, entry;

    if (RD8(OBJ->state[slot]) != 0) {
        SpawnInTurnAndFall101E(slot);
        return;
    }
    load_record(slot, 0xCD84);
    WR8(OBJ->sprite_set[slot], 0x07);
    WR8(OBJ->sprite_attr[slot], 0x10);
    nth = (uint8_t)(slot - 0x11);
    push8(nth);                                       /* kept on the stack across the frame store */
    WR8(OBJ->frame[slot], (uint8_t)(nth + 0x14));
    nth = pull8();
    entry = (uint8_t)(nth << 1);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(StartBySlotFrom11_101EMoves + entry)));
    WR8(OBJ->vy_hi[slot], rd8((uint16_t)(StartBySlotFrom11_101EMoves + 1 + entry)));
    apply_velocity(slot, 0xCDAB);
    entry = (uint8_t)((uint8_t)(slot - 0x11) << 2);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(StartBySlotFrom11_101ESpeeds + 1 + entry)));
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(StartBySlotFrom11_101ESpeeds + entry)));
    WR8(OBJ->vy_hi[slot], rd8((uint16_t)(StartBySlotFrom11_101ESpeeds + 3 + entry)));
    WR8(OBJ->vy_lo[slot], rd8((uint16_t)(StartBySlotFrom11_101ESpeeds + 2 + entry)));
}

void abi_StartBySlotFrom11_101E(void)
{
    StartBySlotFrom11_101E(cpu.x);
}

/*
 * @routine 101E:5EB SpawnInTurnAndFall101E
 * @run 71:CDEB
 * WHAT IT DOES: Runs SpawnInTurn101E, then falls under gravity and moves (Stage 0A's overlay).
 * HOW: A call, ApplyGravity, then a jump to ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SpawnInTurnAndFall101E(uint8_t slot)
{
    cpu.x = slot;                                     /* SpawnInTurn101E reads X */
    jsr_push(0xCDEE);
    SpawnInTurn101E(slot);
    jsr_pop();
    jsr_push(0xCDF1);
    (void)ApplyGravity(slot);
    jsr_pop();
    (void)ApplyVelocity(slot);                        /* a tail jump */
}

void abi_SpawnInTurnAndFall101E(void)
{
    SpawnInTurnAndFall101E(cpu.x);
}

/*
 * @routine 101F:047 ShiftAwayFromPlayer101F
 * @run 71:D047
 * WHAT IT DOES: In state 0 starts the object from its record, counts OBJ_WORK_E up, sets OBJ_WORK_F from a table by
 * OBJ_START_ARG and draws tile script OBJ_WORK_F plus 1. In state 1, with its X from -$40 on, draws tile script
 * OBJ_WORK_F plus OBJ_WORK_E; then, when the object is on the side of the player OBJ_START_ARG gives, less than $10
 * away in Y and $46 to $51 in X, with the player in state 1, counts OBJ_WORK_D up, and at $10 sets X speed high
 * bytes $F8, counts OBJ_WORK_E and steps states on for this slot and its neighbours (the slot after it for
 * OBJ_START_ARG 0, the slot before it otherwise), then moves them along X with ApplyVelocityX (only itself when the
 * next slot's state is 2 or more): with OBJ_START_ARG 0 only while OBJ_WORK_E is below the limit the table gives by
 * the slot below's OBJ_WORK_D (by 2 when bit 2 of zField8F is set), with it not 0 only while OBJ_WORK_E is not 0;
 * any failed test clears OBJ_WORK_D. In state 2 draws tile script $0F (OBJ_START_ARG 0) and tile script OBJ_WORK_F
 * plus OBJ_WORK_E, and steps the state back (Stage 0A's overlay).
 * HOW: LoadObjectRecord and DrawTileScript; compares of the X bytes, SideOfPlayer, DistanceYToPlayer,
 * DistanceXToPlayer, a compare of slot 0's state, INC and DEC of the slots' OBJ_WORK_E and states, X speed high
 * bytes of $08 or $F8, ApplyVelocityX on each slot.
 * WAITS: no.
 * Entry: X the object; D clear. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    ShiftAwayFromPlayer101FLimits = 0xD145,   /* the highest OBJ_WORK_E for OBJ_START_ARG 0, by the slot below's OBJ_WORK_D 0 to 2: 0, 2, 4 */
    ShiftAwayFromPlayer101FScripts = 0xD148,   /* OBJ_WORK_F, the first tile script, for OBJ_START_ARG 0 ($0A) and 1 ($10) */
};

void ShiftAwayFromPlayer101F(uint8_t slot)
{
    uint8_t state, script, limit_row, shifts, side;
    PlayerDistance d;

    state = RD8(OBJ->state[slot]);
    if (state == 0) {
        load_record(slot, 0xD04F);
        INC8(OBJ->work_e[slot]);
        script = rd8((uint16_t)(ShiftAwayFromPlayer101FScripts + RD8(OBJ->start_arg[slot])));
        WR8(OBJ->work_f[slot], script);
        (void)DrawTileScript((uint8_t)(script + 1), 0);          /* a tail jump */
        return;
    }
    if (state != 1) {
        if (RD8(OBJ->start_arg[slot]) == 0) {
            draw_script(0x0F, 0xD06E);
        }
        draw_work_script(slot, 0xD079);
        DEC8(OBJ->state[slot]);
        return;
    }
    {
        uint8_t high = RD8(OBJ->x_hi[slot]);

        if ((high & 0x80) != 0) {
            if (high != 0xFF) {
                return;
            }
            if (RD8(OBJ->x_lo[slot]) < 0xC0) {
                return;
            }
        }
    }
    draw_work_script(slot, 0xD09B);
    side = side_of_player(slot, 0xD09E);
    if (side != RD8(OBJ->start_arg[slot])) {
        WR8(OBJ->work_d[slot], 0);
        return;
    }
    jsr_push(0xD0A8);
    d = DistanceYToPlayer(slot);
    jsr_pop();
    if (d.distance >= 0x10) {
        WR8(OBJ->work_d[slot], 0);
        return;
    }
    jsr_push(0xD0AF);
    d = DistanceXToPlayer(slot);
    jsr_pop();
    if (d.distance < 0x46 || d.distance >= 0x52 || RD8(OBJ->state[0]) != 1) {
        WR8(OBJ->work_d[slot], 0);
        return;
    }
    INC8(OBJ->work_d[slot]);
    if (RD8(OBJ->work_d[slot]) != 0x10) {
        return;
    }
    if (RD8(OBJ->start_arg[slot]) != 0) {
        if (RD8(OBJ->work_e[slot]) != 0) {
            DEC8(OBJ->work_e[slot]);
            DEC8(OBJ->work_e[slot + 1]);
            WR8(OBJ->vx_hi[slot], 0xF8);
            WR8(OBJ->vx_hi[slot - 1], 0xF8);
            WR8(OBJ->vx_hi[slot + 1], 0xF8);
            INC8(OBJ->state[slot]);
            INC8(OBJ->state[slot - 1]);
            if (RD8(OBJ->state[slot + 1]) >= 2) {
                apply_velocity_x(slot, 0xD105);
            } else {
                DEC8(OBJ->work_e[slot - 1]);
                apply_velocity_x((uint8_t)(slot - 1), 0xD0F7);
                apply_velocity_x(slot, 0xD0FB);
                apply_velocity_x((uint8_t)(slot + 1), 0xD0FF);
            }
        }
    } else {
        limit_row = RD8(OBJ->work_d[slot - 1]);
        if ((RD8(ZP->field8f) & 0x04) != 0) {
            limit_row = 2;
        }
        shifts = RD8(OBJ->work_e[slot]);
        if (shifts < rd8((uint16_t)(ShiftAwayFromPlayer101FLimits + limit_row))) {
            INC8(OBJ->work_e[slot]);
            INC8(OBJ->work_e[slot + 1]);
            INC8(OBJ->work_e[slot + 2]);
            WR8(OBJ->vx_hi[slot], 0x08);
            WR8(OBJ->vx_hi[slot + 1], 0x08);
            WR8(OBJ->vx_hi[slot + 2], 0x08);
            INC8(OBJ->state[slot]);
            INC8(OBJ->state[slot + 1]);
            apply_velocity_x(slot, 0xD137);
            apply_velocity_x((uint8_t)(slot + 1), 0xD13B);
            apply_velocity_x((uint8_t)(slot + 2), 0xD13F);
        }
    }
    WR8(OBJ->work_d[slot], 0);
}

void abi_ShiftAwayFromPlayer101F(void)
{
    ShiftAwayFromPlayer101F(cpu.x);
}

/*
 * @routine 101F:1A8 BurstAfterHitsThenBecomeKind101F
 * @run 71:D1A8
 * WHAT IT DOES: In state 0 starts the object from its record with OBJ_WORK_D $10. In state 1, on each damaging hit,
 * plays sound $10, jolts it by a random move and back, starts a debris burst (StartDebrisBurst, timer 1), sets its
 * invulnerability timer $18 and counts OBJ_WORK_D down; at zero draws tile script 0, puts $13 in
 * StageVramBuffer+98, records its event, plays sound $4E, starts kind $9E at its place in a free slot from $50,
 * sets OBJ_WORK_E $50 and steps the state on. In state 2 counts OBJ_WORK_E down and on each count of 16 plays sound
 * $4E and starts kind $9E at a random place up to $10 around it; when that count is 0 and a slot was found, becomes
 * the kind the table gives by zField92 (which steps on) in state 0, with an X speed of $0100, a Y speed of $FB00
 * and invulnerability timer $16 (Stage 0A's overlay).
 * HOW: LoadObjectRecord; a compare of OBJ_HIT_TAKEN, SoundCommand, NextRandom, ApplyVelocity, StartDebrisBurst,
 * negates, DrawTileScript, RecordObjectEvent, FindFreeSlotFrom50, StartObjectAtPlace; 16-bit adds of random
 * offsets, a table read by zField92. A store of kind $93 just before the table read is overwritten.
 * WAITS: no.
 * Entry: X the object; Y as the caller left it (the sound command and the debris burst save it); D clear. Exit: X
 * kept; no caller reads more (it ends an object's handler).
 */
enum {
    BurstAfterHitsThenBecomeKind101FKinds = 0xD2B3,   /* the new kind for each zField92 0 to 7: $93, then $84 seven times */
};

void BurstAfterHitsThenBecomeKind101F(uint8_t slot, uint8_t y)
{
    uint8_t state, value, other, stored, event, byte, kind;
    TileRun run;

    state = RD8(OBJ->state[slot]);
    if (state == 0) {
        load_record(slot, 0xD1B0);
        WR8(OBJ->work_d[slot], 0x10);
        return;
    }
    if (state == 1) {
        if (RD8(OBJ->hit_taken[slot]) < 0x05) {
            return;
        }
        jsr_push(0xD1C5);
        (void)SoundCommand(0x10, slot, y);
        jsr_pop();
        value = random_byte(0xD1C8);
        WR8(OBJ->vx_hi[slot], (uint8_t)((value & 0x1F) - 0x10));
        value = random_byte(0xD1D3);
        WR8(OBJ->vy_hi[slot], (uint8_t)((value & 0x1F) - 0x10));
        apply_velocity(slot, 0xD1DE);
        cpu.a = 1;                                    /* the burst's timer */
        cpu.x = slot;
        cpu.y = y;
        call_routine(0xD1E3, 0xA90B);                 /* the loaded stage's StartDebrisBurst */
        WR8(OBJ->vx_hi[slot], (uint8_t)(0 - RD8(OBJ->vx_hi[slot])));
        WR8(OBJ->vy_hi[slot], (uint8_t)(0 - RD8(OBJ->vy_hi[slot])));
        apply_velocity(slot, 0xD1F6);
        WR8(OBJ->invuln_timer[slot], 0x18);
        if (DEC8(OBJ->work_d[slot]) != 0) {
            return;
        }
        jsr_push(0xD205);
        run = DrawTileScript(0, 0);
        jsr_pop();
        y = tile_run_y_shim(run, 1);                  /* Y goes on to the sound command */
        WR8(STAGEVRAM->buffer[98], 0x13);
        jsr_push(0xD20D);
        if (RecordObjectEvent(slot, &stored, &event, &byte)) {
            y = byte;
        }
        jsr_pop();
        jsr_push(0xD212);
        (void)SoundCommand(0x4E, slot, y);
        jsr_pop();
        {
            uint8_t a;
            bool found;

            jsr_push(0xD215);
            other = FindFreeSlotFrom50(&a, &found);
            jsr_pop();
            if (!found) {
                return;
            }
        }
        jsr_push(0xD21C);
        (void)StartObjectAtPlace(0x9E, slot, other);
        jsr_pop();
        WR8(OBJ->work_e[slot], 0x50);
        INC8(OBJ->state[slot]);
        return;
    }
    DEC8(OBJ->work_e[slot]);
    if ((RD8(OBJ->work_e[slot]) & 0x0F) != 0) {
        return;
    }
    jsr_push(0xD234);
    (void)SoundCommand(0x4E, slot, y);
    jsr_pop();
    {
        uint8_t a;
        bool found;

        jsr_push(0xD237);
        other = FindFreeSlotFrom50(&a, &found);
        jsr_pop();
        if (!found) {
            return;
        }
    }
    jsr_push(0xD23E);
    (void)StartObjectAtPlace(0x9E, slot, other);
    jsr_pop();
    scatter(COL(OBJ->x_lo), COL(OBJ->x_hi), other, 0xD243);
    scatter(COL(OBJ->y_lo), COL(OBJ->y_hi), other, 0xD264);
    if (RD8(OBJ->work_e[slot]) != 0) {
        return;
    }
    WR8(OBJ->kind[slot], 0x93);                       /* overwritten below */
    kind = (uint8_t)(RD8(ZP->field92) & 0x07);
    WR8(OBJ->kind[slot], rd8((uint16_t)(BurstAfterHitsThenBecomeKind101FKinds + kind)));
    INC8(ZP->field92);
    WR8(OBJ->state[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vx_hi[slot], 0x01);
    WR8(OBJ->vy_hi[slot], 0xFB);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->invuln_timer[slot], 0x16);
}

void abi_BurstAfterHitsThenBecomeKind101F(void)
{
    BurstAfterHitsThenBecomeKind101F(cpu.x, cpu.y);
}

/*
 * @routine 101F:2BB StartWithFrameFromArg101F
 * @run 71:D2BB
 * WHAT IT DOES: In state 0 starts the object from its record with frame OBJ_START_ARG and sprite set 6; in any
 * other state does nothing (Stage 0A's overlay).
 * HOW: LoadObjectRecord and two stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartWithFrameFromArg101F(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xD2C3);
        WR8(OBJ->frame[slot], RD8(OBJ->start_arg[slot]));
        WR8(OBJ->sprite_set[slot], 0x06);
    }
}

void abi_StartWithFrameFromArg101F(void)
{
    StartWithFrameFromArg101F(cpu.x);
}

/*
 * @routine 101F:649 TriggerWithHalfHeight4_101F
 * @run 71:D649
 * WHAT IT DOES: Runs StageTriggerObjectB, then sets the hit box's half height to 4 (Stage 0A's overlay).
 * HOW: A call and a store.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void TriggerWithHalfHeight4_101F(uint8_t slot)
{
    cpu.x = slot;
    call_routine(0xD64C, 0x8AFC);                     /* the loaded stage's StageTriggerObjectB */
    WR8(OBJ->hitbox_half_h[slot], 0x04);
}

void abi_TriggerWithHalfHeight4_101F(void)
{
    TriggerWithHalfHeight4_101F(cpu.x);
}

/*
 * @routine 101F:73E CrossFromRandomSide101F
 * @run 71:D73E
 * WHAT IT DOES: In state 0 starts the object from its record with sprite flip $80, OBJ_WORK_D $10 to $13, a random
 * substate 0 to 3, a Y low byte of $99 to $D8, its facing from bit 0 of the substate, the X place and X speed that
 * facing gives and sprite set 6, then plays its frame list (StepListByWorkF1020). In state 1 plays the list and,
 * each time it ends with substate bit 1 set, counts OBJ_WORK_D down and at zero steps OBJ_WORK_F and the state on;
 * in state 2 plays the list and, when it ends, flips substate bit 0 (clearing the others) and its facing, clears
 * OBJ_WORK_F and steps the state back, else adds the X speed step that substate bit 0 gives. Unless it stepped the
 * state back, it then moves along X and with the scroll (MoveWithScrollY1020) (Stage 0A's overlay).
 * HOW: LoadObjectRecord, NextRandom three times, word reads by twice the facing or substate bit,
 * StepListByWorkF1020, TST, DEC and INC, a 16-bit add, ApplyVelocityX, a jump to MoveWithScrollY1020.
 * WAITS: no.
 * Entry: X the object; D clear. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    CrossFromRandomSide101FSpeeds = 0xD7F3,   /* the X speed for facing 0 ($FF00) and 1 ($0100), a word each */
    CrossFromRandomSide101FPlaces = 0xD7F7,   /* the X place for facing 0 ($0110) and 1 (-$0010), a word each */
    CrossFromRandomSide101FSteps = 0xD7FB,   /* the X speed step for substate bit 0 clear ($0018) and set (-$0018), a word each */
};

void CrossFromRandomSide101F(uint8_t slot)
{
    uint8_t state, value, side, entry, speed;
    Sum sum;
    FrameStep step;
    uint8_t list_y;

    state = RD8(OBJ->state[slot]);
    if (state == 0) {
        load_record(slot, 0xD746);
        WR8(OBJ->sprite_flip[slot], 0x80);
        value = random_byte(0xD74E);
        WR8(OBJ->work_d[slot], (uint8_t)((value & 0x03) + 0x10));
        value = random_byte(0xD759);
        WR8(OBJ->substate[slot], (uint8_t)(value & 0x03));
        value = random_byte(0xD761);
        WR8(OBJ->y_lo[slot], (uint8_t)((value & 0x3F) - 0x1F + 0xB8));
        side = (uint8_t)(RD8(OBJ->substate[slot]) & 0x01);
        WR8(OBJ->facing_left[slot], side);
        entry = (uint8_t)(side << 1);
        WR8(OBJ->x_lo[slot], rd8((uint16_t)(CrossFromRandomSide101FPlaces + entry)));
        WR8(OBJ->x_hi[slot], rd8((uint16_t)(CrossFromRandomSide101FPlaces + 1 + entry)));
        WR8(OBJ->vx_lo[slot], rd8((uint16_t)(CrossFromRandomSide101FSpeeds + entry)));
        WR8(OBJ->vx_hi[slot], rd8((uint16_t)(CrossFromRandomSide101FSpeeds + 1 + entry)));
        WR8(OBJ->sprite_set[slot], 0x06);
        (void)StepListByWorkF1020(slot, &list_y);     /* a tail jump */
        return;
    }
    if (state == 1) {
        jsr_push(0xD79C);
        step = StepListByWorkF1020(slot, &list_y);
        jsr_pop();
        if (step == FRAME_LIST_ENDED && (RD8(OBJ->substate[slot]) & 0x02) != 0) {
            if (DEC8(OBJ->work_d[slot]) == 0) {
                INC8(OBJ->work_f[slot]);
                INC8(OBJ->state[slot]);
            }
        }
        apply_velocity_x(slot, 0xD7B2);
        MoveWithScrollY1020(slot);                    /* a tail jump */
        return;
    }
    jsr_push(0xD7B8);
    step = StepListByWorkF1020(slot, &list_y);
    jsr_pop();
    if (step == FRAME_LIST_ENDED) {
        value = RD8(OBJ->substate[slot]);
        WR8(OBJ->substate[slot], (uint8_t)((value ^ 0x01) & 0x01));
        value = RD8(OBJ->facing_left[slot]);
        WR8(OBJ->facing_left[slot], (uint8_t)(value ^ 0x01));
        WR8(OBJ->work_f[slot], 0);
        DEC8(OBJ->state[slot]);
        return;
    }
    entry = (uint8_t)((RD8(OBJ->substate[slot]) & 0x01) << 1);
    speed = RD8(OBJ->vx_lo[slot]);
    sum = add_bytes(speed, rd8((uint16_t)(CrossFromRandomSide101FSteps + entry)), false);
    WR8(OBJ->vx_lo[slot], sum.value);
    speed = RD8(OBJ->vx_hi[slot]);
    sum = add_bytes(speed, rd8((uint16_t)(CrossFromRandomSide101FSteps + 1 + entry)), sum.carry);
    WR8(OBJ->vx_hi[slot], sum.value);
    apply_velocity_x(slot, 0xD7F0);
    MoveWithScrollY1020(slot);                        /* a tail jump */
}

void abi_CrossFromRandomSide101F(void)
{
    CrossFromRandomSide101F(cpu.x);
}

/*
 * @routine 1020:063 StartAtOffsetByWorkG1020
 * @run 71:D863
 * WHAT IT DOES: Starts the object from its record (sprite flip $80 when OBJ_WORK_H bit 0 is clear) with, by the low
 * three bits of OBJ_WORK_G, its OBJ_WORK_F, an X offset added to its place and its OBJ_WORK_I-J from tables, a Y
 * low byte of $DC, then falls into StepListByWorkF1020; in any other state runs DriftUpWavingUntilTile1020 (Stage
 * 0A's overlay).
 * HOW: LoadObjectRecord, a store, three table reads by OBJ_WORK_G and twice it, a 16-bit add.
 * WAITS: no.
 * Entry: X the object; Y as the caller left it. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    StartAtOffsetByWorkG1020Lists = 0xD962,   /* OBJ_WORK_F for each OBJ_WORK_G 0 to 7: 2 or 3 */
    StartAtOffsetByWorkG1020Offsets = 0xD970,   /* the X offset for each OBJ_WORK_G 0 to 7, a word each: 0, -$10, 8, $10, 0, -$18, $10, -8 */
    StartAtOffsetByWorkG1020Steps = 0xD980,   /* OBJ_WORK_I then OBJ_WORK_J for each OBJ_WORK_G 0 to 7: the step of the angle OBJ_WORK_D-E, $0840, $F9C0, $0800 or $F8C0 */
};

void StartAtOffsetByWorkG1020(uint8_t slot, uint8_t y)
{
    uint8_t place, entry, offset;
    Sum sum;

    if (RD8(OBJ->state[slot]) != 0) {
        DriftUpWavingUntilTile1020(slot, y);
        return;
    }
    load_record(slot, 0xD86B);
    if ((RD8(OBJ->work_h[slot]) & 0x01) == 0) {
        WR8(OBJ->sprite_flip[slot], 0x80);
    }
    place = (uint8_t)(RD8(OBJ->work_g[slot]) & 0x07);
    WR8(OBJ->work_f[slot], rd8((uint16_t)(StartAtOffsetByWorkG1020Lists + place)));
    WR8(OBJ->y_lo[slot], 0xDC);
    entry = (uint8_t)(place << 1);
    offset = rd8((uint16_t)(StartAtOffsetByWorkG1020Offsets + entry));
    sum = add_bytes(offset, RD8(OBJ->x_lo[slot]), false);
    WR8(OBJ->x_lo[slot], sum.value);
    offset = rd8((uint16_t)(StartAtOffsetByWorkG1020Offsets + 1 + entry));
    sum = add_bytes(offset, RD8(OBJ->x_hi[slot]), sum.carry);
    WR8(OBJ->x_hi[slot], sum.value);
    WR8(OBJ->work_i[slot], rd8((uint16_t)(StartAtOffsetByWorkG1020Steps + entry)));
    WR8(OBJ->work_j[slot], rd8((uint16_t)(StartAtOffsetByWorkG1020Steps + 1 + entry)));
    DriftUpWavingUntilTile1020(slot, entry);          /* falls into it, Y the doubled place */
}

void abi_StartAtOffsetByWorkG1020(void)
{
    StartAtOffsetByWorkG1020(cpu.x, cpu.y);
}

/*
 * @routine 1020:0BD DriftUpWavingUntilTile1020
 * @run 71:D8BD
 * WHAT IT DOES: With OBJ_WORK_H 0, clears the object when the terrain tile $10 below it is not 0 (TerrainTileRead
 * through StageVec8006_050D, Y high byte 0 only); with OBJ_WORK_H bit 0 set and its Y above $58, clears OBJ_WORK_H
 * and sets sprite flip $80. Clears it when its Y is negative or its X high byte is not 0 with the low byte $30 to
 * $CF. Else plays its frame list (StepListByWorkF1020), moves by an X speed of $FEC0 and with the scroll
 * (MoveWithScrollY1020), then by an X speed of $20 times the sine of OBJ_WORK_D and a Y speed of $FE40, and adds
 * OBJ_WORK_I-J to the angle OBJ_WORK_D-E (Stage 0A's overlay).
 * HOW: A tile read and AND #$FF, compares of the Y and X bytes, ClearObject, two calls, ApplyVelocityX,
 * ScaleBySine, ApplyVelocity, a 16-bit add.
 * WAITS: no.
 * Entry: X the object; Y as the caller left it (the tile read is entered with it); D clear. Exit: X kept; no caller
 * reads more (it ends an object's handler).
 */
void DriftUpWavingUntilTile1020(uint8_t slot, uint8_t y)
{
    uint8_t list_y;
    uint8_t value, high;
    Sum sum;

    if (RD8(OBJ->work_h[slot]) == 0) {
        WR8(ZP->temp00, RD8(OBJ->x_lo[slot]));
        WR8(ZP->temp01, 0);
        value = RD8(OBJ->y_lo[slot]);
        sum = add_bytes(value, 0x10, false);
        WR8(ZP->temp02, sum.value);
        sum = add_bytes(0, RD8(OBJ->y_hi[slot]), sum.carry);
        WR8(ZP->temp01, sum.value);
        if (sum.value == 0) {
            cpu.x = slot;                             /* the tile read is entered with the add's A and flags */
            cpu.y = y;
            cpu.a = 0;
            abi_nz(0);
            abi_flag(P_C, sum.carry);
            abi_flag(P_V, sum.overflow);
            call_routine(0xD8DC, 0x8006);             /* StageVec8006_050D */
            if (cpu.a != 0) {
                ClearObject(slot);                    /* a tail jump */
                return;
            }
        }
    }
    if ((RD8(OBJ->work_h[slot]) & 0x01) != 0 && RD8(OBJ->y_hi[slot]) == 0 && RD8(OBJ->y_lo[slot]) < 0x58) {
        WR8(OBJ->work_h[slot], 0);
        WR8(OBJ->sprite_flip[slot], 0x80);
    }
    if ((RD8(OBJ->y_hi[slot]) & 0x80) != 0) {
        ClearObject(slot);
        return;
    }
    high = RD8(OBJ->x_hi[slot]);
    if (high != 0) {
        value = RD8(OBJ->x_lo[slot]);
        if (value < 0xD0 && value >= 0x30) {
            ClearObject(slot);
            return;
        }
    }
    jsr_push(0xD919);
    (void)StepListByWorkF1020(slot, &list_y);
    jsr_pop();
    WR8(OBJ->vx_lo[slot], 0xC0);
    WR8(OBJ->vx_hi[slot], 0xFE);
    apply_velocity_x(slot, 0xD926);
    jsr_push(0xD929);
    MoveWithScrollY1020(slot);
    jsr_pop();
    WR8(ZP->temp00, 0x20);
    WR8(ZP->temp01, 0x00);
    value = RD8(OBJ->work_d[slot]);
    jsr_push(0xD937);
    (void)ScaleBySine(value);
    jsr_pop();
    WR8(OBJ->vx_hi[slot], RD8(ZP->product.hi));
    WR8(OBJ->vx_lo[slot], RD8(ZP->product.mid));
    WR8(OBJ->vy_hi[slot], 0xFE);
    WR8(OBJ->vy_lo[slot], 0x40);
    apply_velocity(slot, 0xD94E);
    value = RD8(OBJ->work_e[slot]);
    sum = add_bytes(value, RD8(OBJ->work_i[slot]), false);
    WR8(OBJ->work_e[slot], sum.value);
    value = RD8(OBJ->work_d[slot]);
    sum = add_bytes(value, RD8(OBJ->work_j[slot]), sum.carry);
    WR8(OBJ->work_d[slot], sum.value);
}

void abi_DriftUpWavingUntilTile1020(void)
{
    DriftUpWavingUntilTile1020(cpu.x, cpu.y);
}
