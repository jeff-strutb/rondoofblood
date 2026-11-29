/*
 * More calling routines of stages $09 to $10 and the secret stages.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "enemy_objects.h"
#include "stage_enemies_l7.h"
#include "stage_enemies_l8.h"
#include "richter.h"
#include "calls_b.h"
#include "calls_b3.h"
#include "calls_b38.h"

static void lda(uint8_t value) { cpu.a = value; abi_nz(value); }

static void cmp(uint8_t reg, uint8_t value)
{
    abi_flag(P_C, reg >= value);
    abi_nz((uint8_t)(reg - value));
}

/* JSR LoadObjectRecord's vector. */
static void load_record(uint8_t slot, uint16_t ret)
{
    uint8_t nz, last;
    bool carry;

    jsr_push(ret);
    last = LoadObjectRecord(slot, &nz, &carry);
    load_record_exit_shim(last, nz, carry);
    jsr_pop();
}

/* LDA #command and JSR SoundCommand's vector. */
static void sound(uint8_t command, uint16_t ret)
{
    CommandCall call;

    lda(command);
    jsr_push(ret);
    call = SoundCommand(command, cpu.x, cpu.y);
    sound_command_exit_shim(command, call);
    jsr_pop();
}

/* The frame list's address into zTemp11 then zTemp10 (or the other way round), and JSR StepObjectFrames. */
static void step_list(uint8_t slot, uint16_t list, bool low_first, uint16_t ret)
{
    uint8_t y = cpu.y;
    FrameStep step;

    if (low_first) {
        lda((uint8_t)list);
        WR8(ZP->temp10, cpu.a);
        lda((uint8_t)(list >> 8));
        WR8(ZP->temp11, cpu.a);
    } else {
        lda((uint8_t)(list >> 8));
        WR8(ZP->temp11, cpu.a);
        lda((uint8_t)list);
        WR8(ZP->temp10, cpu.a);
    }
    jsr_push(ret);
    step = StepObjectFrames(slot, &y);
    step_frames_exit_shim(step, y);
    jsr_pop();
}

/* LDA #kind and JSR StartObjectAtPlace: the object at X's place, in slot Y. */
static void start_at_place(uint8_t kind, uint16_t ret)
{
    lda(kind);
    jsr_push(ret);
    copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
    jsr_pop();
}

static void gravity(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    gravity_exit_shim(ApplyGravity(slot));
    jsr_pop();
}

/* JSR FindFreeSlotFrom30's vector: true when a slot was found, in Y. */
static bool find_from30(uint16_t ret)
{
    uint8_t found_a, to;
    bool found;

    jsr_push(ret);
    to = FindFreeSlotFrom30(&found_a, &found);
    find_slot_exit_shim(to, found_a, found);
    jsr_pop();
    return found;
}

static void move(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    axis_move_exit_shim(ApplyVelocity(slot));
    jsr_pop();
}
static void add_a(uint8_t value, bool carry_in)
{
    Sum sum = add_bytes(cpu.a, value, carry_in);

    lda(sum.value);
    abi_flag(P_C, sum.carry);
    abi_flag(P_V, sum.overflow);
}

static void random_a(uint16_t ret)
{
    jsr_push(ret);
    random_exit_shim(NextRandom());
    jsr_pop();
}

static void ldy(uint8_t value)
{
    cpu.y = value;
    abi_nz(value);
}

/* LDA, ASL, TAY: a word index from an object column. */
static void word_index(uint8_t value)
{
    abi_flag(P_C, (value & 0x80) != 0);
    lda((uint8_t)(value << 1));
    cpu.y = cpu.a;
}

static void velocity_from_a(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    scale_exit_shim(SetVelocityFromAngle(cpu.a, slot));
    jsr_pop();
}

static void near_x(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    abi_ended(ended_of_distance(DistanceXToPlayer(slot)));
    jsr_pop();
}
#include "ops6280.h"
#include "leaf_b3.h"
#include "leaf_b.h"
#include "calls_b4.h"
#include "calls_b5.h"
#include "calls_b9.h"
#include "calls_b11.h"
#include "calls_b14.h"
#include "calls_b22.h"
#include "calls_b26.h"
#include "calls_b34.h"
#include "calls_b37.h"
#include "hit_checks_b2.h"

/* SetTimersOf12To15 on the registers (object/enemies_l7). */
void abi_SetTimersOf12To15(void);

/* A routine of the same overlay called by the JSR whose return address is ret - 1. */
static void sub_(void (*to)(uint8_t), uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    to(slot);
    jsr_pop();
}

/* JSR to a vector for an angle: what it leaves on the registers. */
static void angle_(AngleExit (*to)(uint8_t), uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    angle_exit_shim(to(slot));
    jsr_pop();
}

static void state_(uint8_t slot, uint8_t state)
{
    lda(state);
    WR8(OBJ->state[slot], cpu.a);
}

static void sxy_(void)
{
    uint8_t t = cpu.x;

    cpu.x = cpu.y;
    cpu.y = t;
}

/* The state's handler from the word table at `table`, through zTemp00-zTemp01. */
static void run_by_a_(uint16_t table)
{
    word_index(cpu.a);
    lda(rd8((uint16_t)(table + cpu.y)));
    WR8(ZP->temp00, cpu.a);
    lda(rd8((uint16_t)(table + 1 + cpu.y)));
    WR8(ZP->temp01, cpu.a);
    run_routine(RD16_LH2(ZP->temp00, ZP->temp01));
}

static void jump_down_(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
}

/* A kind $9E piece for the entry Y of a count table matched, thrown with speed pair Y of `speeds`. */
static void throw_matched_(uint16_t ret_find, uint16_t ret_start, uint16_t ret_sound, uint8_t sound_no,
                           uint8_t kind, uint16_t speeds, uint16_t ret_move)
{
    wr8(zRichterObject, cpu.x);
    wr8(zHitSlot, cpu.y);
    if (find_from30(ret_find)) {
        start_at_place(kind, ret_start);
        if (ret_sound != 0) {
            sound(sound_no, ret_sound);
        }
        lda(rd8(zHitSlot));
        abi_flag(P_C, (cpu.a & 0x80) != 0);
        lda((uint8_t)(cpu.a << 1));
        cpu.x = cpu.a;
        lda(rd8((uint16_t)(speeds + cpu.x)));
        WR8(OBJ->vx_hi[cpu.y], cpu.a);
        lda(rd8((uint16_t)(speeds + 1 + cpu.x)));
        WR8(OBJ->vy_hi[cpu.y], cpu.a);
        sxy_();
        move(cpu.x, ret_move);
        sxy_();
        cpu.x = rd8(zRichterObject);
        abi_nz(cpu.x);
    }
}

/*
 * @routine 0EBB:3CD FallToPushLine0EBB
 * @run 70:B3CD
 * @stop B3E4
 * WHAT IT DOES: Falls; from Y $9A the debris and the state on; pushes the player it hits.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallToPushLine0EBB(uint8_t slot)
{
    sub_(FallUpToSpeed7_0EBB, slot, 0xB3D0);
    jsr_push(0xB3D3);
    axis_move_exit_shim(ApplyVelocityY(slot));
    jsr_pop();
    lda(RD8(OBJ->y_lo[slot]));
    cmp(cpu.a, 0x9A);
    if (cpu.a >= 0x9A) {
        jsr_push(0xB3DD);
        DebrisBelow0EBB(slot, cpu.y);
        jsr_pop();
        abi_nz(INC8(OBJ->state[slot]));
    }
    jsr_push(0xB3E3);
    push_hit_exit_shim(PushOnWhenHit0EBC(cpu.x));
    jsr_pop();
}

void abi_FallToPushLine0EBB(void)
{
    FallToPushLine0EBB(cpu.x);
}

/*
 * @routine 12DD:74C CarryThenByState12DD
 * @run 71:C74C
 * @stop C761
 * WHAT IT DOES: Carries the player, then the state's handler.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CarryThenByState12DD(uint8_t slot)
{
    jsr_push(0xC74F);
    PlatformCarry12DD(slot, cpu.y);
    jsr_pop();
    lda(RD8(OBJ->state[slot]));
    run_by_a_(0xC761);
}

void abi_CarryThenByState12DD(void)
{
    CarryThenByState12DD(cpu.x);
}

/*
 * @routine 161C:77D ChecksThenByState161C
 * @run 70:BF7D
 * @stop BF9B
 * WHAT IT DOES: Counts, the hit checks, then the state's handler.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChecksThenByState161C(uint8_t slot)
{
    abi_nz(INC8(OBJ->work_e[slot]));
    sub_(HitCheckByState161C, slot, 0xBF83);
    sub_(StartByPlayerSide161D, slot, 0xBF86);
    sub_(HitStopToState5_161D, slot, 0xBF89);
    lda(RD8(OBJ->state[slot]));
    run_by_a_(0xBF9B);
}

void abi_ChecksThenByState161C(void)
{
    ChecksThenByState161C(cpu.x);
}

/*
 * @routine 0EBD:173 HitCheckThenByState0EBD
 * @run 71:C173
 * @stop C18B
 * WHAT IT DOES: The hit check, then the state's handler.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HitCheckThenByState0EBD(uint8_t slot)
{
    sub_(HitBecomesKind38_0EBD, slot, 0xC176);
    lda(RD8(OBJ->state[slot]));
    lda(RD8(OBJ->state[slot]));
    run_by_a_(0xC18B);
}

void abi_HitCheckThenByState0EBD(void)
{
    HitCheckThenByState0EBD(cpu.x);
}

/*
 * @routine 0EBE:087 ChooseActByDistance0EBE
 * @run 71:C887
 * @stop C8AD
 * WHAT IT DOES: A weak hit chooses 2; else by the distance along X in steps of 16, the table's handler.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChooseActByDistance0EBE(uint8_t slot)
{
    lda(RD8(OBJ->hit_taken[slot]));
    if (cpu.a != 0) {
        cmp(cpu.a, 0x05);
        if (cpu.a < 0x05) {
            lda(0x02);
            WR8(OBJ->work_d[slot], cpu.a);
            return;
        }
    }
    near_x(slot, 0xC896);
    cpu.y = (uint8_t)(cpu.a >> 4);
    lda(rd8((uint16_t)(0xC8AD + cpu.y)));
    run_by_a_(0xC8BD);
}

void abi_ChooseActByDistance0EBE(void)
{
    ChooseActByDistance0EBE(cpu.x);
}

/*
 * @routine 117B:3C0 CopyRowsThenClear117B
 * @run 70:B3C0
 * @stop B3DC
 * WHAT IT DOES: Copies $B3EC-$B4DB to $7D10 and is cleared.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CopyRowsThenClear117B(uint8_t slot)
{
    lda(0x00);
    WR8(ZP->temp00, cpu.a);
    lda(0x7D);
    WR8(ZP->temp01, cpu.a);
    lda(0xDC);
    WR8(ZP->temp08, cpu.a);
    lda(0xB3);
    WR8(ZP->temp09, cpu.a);
    cpu.y = 0x10;
    do {
        lda(rd8((uint16_t)(RD16_LH2(ZP->temp08, ZP->temp09) + cpu.y)));
        wr8((uint16_t)(RD16_LH2(ZP->temp00, ZP->temp01) + cpu.y), cpu.a);
        cpu.y = (uint8_t)(cpu.y + 1);
        abi_nz(cpu.y);
    } while ((cpu.p & P_Z) == 0);
    ClearObject(slot);
}

void abi_CopyRowsThenClear117B(void)
{
    CopyRowsThenClear117B(cpu.x);
}

/*
 * @routine 0F6D:2F5 MoveFallLand0F6D
 * @run 71:C2F5
 * @stop C316
 * WHAT IT DOES: Moves, speeds the fall by $20 and stops on a landing.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void MoveFallLand0F6D(uint8_t slot)
{
    lda(0x04);
    WR8(ZP->product.mid, cpu.a);
    move(slot, 0xC2FC);
    wr8(WorkByteA, 0);
    wr8(WorkByteB, 0);
    lda(0x20);
    add_a(RD8(OBJ->vy_lo[slot]), false);
    WR8(OBJ->vy_lo[slot], cpu.a);
    lda(0x00);
    add_a(RD8(OBJ->vy_hi[slot]), (cpu.p & P_C) != 0);
    WR8(OBJ->vy_hi[slot], cpu.a);
    mover_exit_shim(StopOnLandingNoMove(cpu.x, cpu.y, (cpu.p & P_C) != 0), 0x01);
}

void abi_MoveFallLand0F6D(void)
{
    MoveFallLand0F6D(cpu.x);
}

/*
 * @routine 101B:7CC LandThenRestart101B
 * @run 70:B7CC
 * @stop B7D8
 * WHAT IT DOES: Row 12 of the lists until it lands, then goes on into RestartIntoStateTwo101B.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LandThenRestart101B(uint8_t slot)
{
    ldy(0x0C);
    jsr_push(0xB7D1);
    (void)ListByRowThenBox101C(slot, cpu.y);
    jsr_pop();
    lda(0x04);
    jsr_push(0xB7D6);
    mover_exit_shim(StopOnLanding(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0), 0x01);
    jsr_pop();
    if ((cpu.p & P_C) == 0) {
        return;
    }
    RestartIntoStateTwo101B(slot);
}

void abi_LandThenRestart101B(void)
{
    LandThenRestart101B(cpu.x);
}

/*
 * @routine 101B:5C6 PlayRow14ThenRestart101B
 * @run 70:B5C6
 * WHAT IT DOES: Plays list row 14; at its end restarts into state 2.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PlayRow14ThenRestart101B(uint8_t slot)
{
    ldy(0x0E);
    jsr_push(0xB5CB);
    (void)ListByRowThenBox101C(slot, cpu.y);
    jsr_pop();
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    RestartIntoStateTwo101B(slot);
}

void abi_PlayRow14ThenRestart101B(void)
{
    PlayRow14ThenRestart101B(cpu.x);
}

/*
 * @routine 101B:5B5 StopOnLandingThenStep101B
 * @run 70:B5B5
 * WHAT IT DOES: Stops on landing; once landed counts OBJ_SUBSTATE on and restarts the list.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StopOnLandingThenStep101B(uint8_t slot)
{
    lda(0x04);
    jsr_push(0xB5BA);
    mover_exit_shim(StopOnLanding(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0), 0x01);
    jsr_pop();
    if ((cpu.p & P_C) == 0) {
        return;
    }
    abi_nz(INC8(OBJ->substate[slot]));
    jump_down_(slot);
}

void abi_StopOnLandingThenStep101B(void)
{
    StopOnLandingThenStep101B(cpu.x);
}

/*
 * @routine 101B:5AB LandInTwoSteps101B
 * @run 70:B5AB
 * WHAT IT DOES: Lands with list row 10, then plays row 14 and restarts into state 2.
 * HOW: The calls in turn; runs into StopOnLandingThenStep101B.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LandInTwoSteps101B(uint8_t slot)
{
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a != 0) {
        PlayRow14ThenRestart101B(slot);
        return;
    }
    ldy(0x0A);
    jsr_push(0xB5B5);
    (void)ListByRowThenBox101C(slot, cpu.y);
    jsr_pop();
    StopOnLandingThenStep101B(slot);
}

void abi_LandInTwoSteps101B(void)
{
    LandInTwoSteps101B(cpu.x);
}

/*
 * @routine 101E:2DB BobWhileList101E
 * @run 71:CADB
 * @stop CB01
 * WHAT IT DOES: Plays the list at $CB01, bobbing from its step 11; at its end state 2.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BobWhileList101E(uint8_t slot)
{
    lda(RD8(OBJ->anim_step[slot]));
    cmp(cpu.a, 0x0B);
    if (cpu.a >= 0x0B) {
        WR8(OBJ->work_m[slot], 0);
        sub_(SteerAndBob101E, slot, 0xCAE8);
    }
    step_list(slot, 0xCB01, true, 0xCAF3);
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    WR8(OBJ->work_m[slot], 0);
    state_(slot, 0x02);
    WR8(OBJ->substate[slot], 0);
}

void abi_BobWhileList101E(void)
{
    BobWhileList101E(cpu.x);
}

/*
 * @routine 101F:6F7 RearmWhenAllStarted101F
 * @run 71:D6F7
 * @stop D721
 * WHAT IT DOES: Every 192 frames, once it has none, starts pieces in the next three slots.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RearmWhenAllStarted101F(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record(slot, 0xD6FF);
        lda(0xC0);
        WR8(OBJ->work_d[slot], cpu.a);
        return;
    }
    lda(RD8(OBJ->work_d[slot]));
    if (cpu.a == 0) {
        WR8(ZP->temp00, 0);
        sub_(StartInNextThree101F, slot, 0xD70E);
        lda(RD8(ZP->temp00));
        if (cpu.a != 0) {
            lda(0xC0);
            WR8(OBJ->work_d[slot], cpu.a);
            return;
        }
    }
    lda(RD8(OBJ->work_d[slot]));
    if (cpu.a != 0) {
        abi_nz(DEC8(OBJ->work_d[slot]));
    }
}

void abi_RearmWhenAllStarted101F(void)
{
    RearmWhenAllStarted101F(cpu.x);
}

/*
 * @routine 16CC:184 ListThenAimOnCount16CC
 * @run 70:B984
 * @stop B9BD
 * WHAT IT DOES: Plays the list at $B901; on its count aims 64 above the player and takes substate 1 or 2.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenAimOnCount16CC(uint8_t slot)
{
    step_list(slot, 0xB901, true, 0xB98F);
    abi_nz(DEC8(OBJ->work_d[slot]));
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    WR8(ZP->temp08, 0);
    WR8(ZP->temp09, 0);
    lda(0x40);
    WR8(ZP->temp0a, cpu.a);
    WR8(ZP->temp0b, 0);
    angle_(AngleToPlayerOffset, slot, 0xB9A1);
    push8(cpu.a);
    lda(0xC0);
    WR8(ZP->temp00, cpu.a);
    lda(0x04);
    WR8(ZP->temp01, cpu.a);
    cpu.a = pull8();
    abi_nz(cpu.a);
    velocity_from_a(slot, 0xB9AE);
    lda(0x60);
    WR8(OBJ->work_d[slot], cpu.a);
    lda(RD8(OBJ->work_l[0x10]));
    lda((uint8_t)(cpu.a & 0x01));
    lda((uint8_t)(cpu.a + 1));
    WR8(OBJ->substate[slot], cpu.a);
}

void abi_ListThenAimOnCount16CC(void)
{
    ListThenAimOnCount16CC(cpu.x);
}

/*
 * @routine 088B:4A3 AimAtPoint088B
 * @run 70:B4A3
 * @stop B4DD
 * WHAT IT DOES: Speed 8 towards screen point ($80, $20), frame 8, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AimAtPoint088B(uint8_t slot)
{
    jsr_push(0xB4A6);
    abi_SetTimersOf12To15();
    jsr_pop();
    lda(0x80);
    add_a((uint8_t)~RD8(OBJ->x_lo[slot]), true);
    WR8(ZP->temp00, cpu.a);
    lda(0x00);
    add_a((uint8_t)~RD8(OBJ->x_hi[slot]), (cpu.p & P_C) != 0);
    WR8(ZP->temp01, cpu.a);
    lda(0x20);
    add_a((uint8_t)~RD8(OBJ->y_lo[slot]), true);
    WR8(ZP->temp02, cpu.a);
    lda(0x00);
    add_a((uint8_t)~RD8(OBJ->y_hi[slot]), (cpu.p & P_C) != 0);
    WR8(ZP->temp03, cpu.a);
    jsr_push(0xB4C7);
    angle_exit_shim(AngleFromDelta());
    jsr_pop();
    push8(cpu.a);
    lda(0x08);
    WR8(ZP->temp01, cpu.a);
    lda(0x00);
    WR8(ZP->temp00, cpu.a);
    cpu.a = pull8();
    abi_nz(cpu.a);
    velocity_from_a(slot, 0xB4D4);
    lda(0x08);
    WR8(OBJ->frame[slot], cpu.a);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_AimAtPoint088B(void)
{
    AimAtPoint088B(cpu.x);
}

/*
 * @routine 0B4C:689 ThrowOnCounts0B4C
 * @run 70:BE89
 * @stop BEC3
 * WHAT IT DOES: When OBJ_WORK_D is one of a table's counts, throws a piece with that entry's speeds and sounds.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ThrowOnCounts0B4C(uint8_t slot)
{
    cpu.y = 0;
    lda(RD8(OBJ->work_d[slot]));
    for (;;) {
        cmp(cpu.a, rd8((uint16_t)(0xBEC3 + cpu.y)));
        if (cpu.a == rd8((uint16_t)(0xBEC3 + cpu.y))) {
            break;
        }
        cpu.y = (uint8_t)(cpu.y + 1);
        cmp(cpu.y, 0x10);
        if (cpu.y >= 0x10) {
            return;
        }
    }
    throw_matched_(0xBE9F, 0xBEA6, 0xBEAB, 0x18, 0x9E, 0xBED3, 0xBEBF);
}

void abi_ThrowOnCounts0B4C(void)
{
    ThrowOnCounts0B4C(cpu.x);
}

/*
 * @routine 117D:799 ThrowOnCounts117D
 * @run 71:C799
 * @stop C7D3
 * WHAT IT DOES: When OBJ_WORK_D is one of a table's counts, throws a piece with that entry's speeds and sounds.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ThrowOnCounts117D(uint8_t slot)
{
    cpu.y = 0;
    lda(RD8(OBJ->work_d[slot]));
    for (;;) {
        cmp(cpu.a, rd8((uint16_t)(0xC7D3 + cpu.y)));
        if (cpu.a == rd8((uint16_t)(0xC7D3 + cpu.y))) {
            break;
        }
        cpu.y = (uint8_t)(cpu.y + 1);
        cmp(cpu.y, 0x08);
        if (cpu.y >= 0x08) {
            return;
        }
    }
    throw_matched_(0xC7AF, 0xC7B6, 0xC7BB, 0x15, 0x9C, 0xC7DB, 0xC7CF);
}

void abi_ThrowOnCounts117D(void)
{
    ThrowOnCounts117D(cpu.x);
}

/*
 * @routine 12DB:7DF ThrowOnCounts12DB
 * @run 70:B7DF
 * @stop B816
 * WHAT IT DOES: When OBJ_WORK_F's low six bits are one of a table's counts, throws a kind $9E piece with that entry's speeds.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ThrowOnCounts12DB(uint8_t slot)
{
    cpu.y = 0;
    lda(RD8(OBJ->work_f[slot]));
    lda((uint8_t)(cpu.a & 0x3F));
    for (;;) {
        cmp(cpu.a, rd8((uint16_t)(0xB816 + cpu.y)));
        if (cpu.a == rd8((uint16_t)(0xB816 + cpu.y))) {
            break;
        }
        cpu.y = (uint8_t)(cpu.y + 1);
        cmp(cpu.y, 0x08);
        if (cpu.y >= 0x08) {
            return;
        }
    }
    throw_matched_(0xB7F7, 0xB7FE, 0, 0, 0x9E, 0xB81E, 0xB812);
}

void abi_ThrowOnCounts12DB(void)
{
    ThrowOnCounts12DB(cpu.x);
}

/*
 * @routine 0E0C:347 FallShedding0E0C
 * @run 70:BB47
 * @stop BB81
 * WHAT IT DOES: Every fourth frame plays its list and falls; every eighth sheds a kind $9C piece; cleared after OBJ_WORK_E frames.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallShedding0E0C(uint8_t slot)
{
    abi_nz(DEC8(OBJ->work_e[slot]));
    if ((cpu.p & P_Z) != 0) {
        ClearObject(slot);
        return;
    }
    lda(RD8(ZP->wave_counter));
    lda((uint8_t)(cpu.a & 0x03));
    if (cpu.a != 0) {
        return;
    }
    step_list(slot, 0xB972, true, 0xBB60);
    gravity(slot, 0xBB63);
    jsr_push(0xBB66);
    axis_move_exit_shim(ApplyVelocityY(slot));
    jsr_pop();
    lda(RD8(ZP->wave_counter));
    lda((uint8_t)(cpu.a & 0x07));
    if (cpu.a != 0) {
        return;
    }
    if (!find_from30(0xBB6F)) {
        return;
    }
    start_at_place(0x9C, 0xBB76);
    lda(0xF0);
    WR8(OBJ->vy_hi[cpu.y], cpu.a);
    sxy_();
    jsr_push(0xBB7F);
    axis_move_exit_shim(ApplyVelocityY(cpu.x));
    jsr_pop();
    sxy_();
}

void abi_FallShedding0E0C(void)
{
    FallShedding0E0C(cpu.x);
}

/*
 * @routine 12DB:6D1 DripThenAim12DB
 * @run 70:B6D1
 * @stop B70B
 * WHAT IT DOES: Plays the list at $B682, rasters and drips; on its count aims at point ($80, $70) and substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DripThenAim12DB(uint8_t slot)
{
    step_list(slot, 0xB682, true, 0xB6DC);
    sub_(RasterWhenLow12DB, slot, 0xB6DF);
    sub_(DripWhenLow12DB, slot, 0xB6E2);
    abi_nz(DEC8(OBJ->work_e[slot]));
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    lda(0x00);
    WR8(ZP->temp09, cpu.a);
    lda(0x80);
    WR8(ZP->temp08, cpu.a);
    lda(0x00);
    WR8(ZP->temp0b, cpu.a);
    lda(0x70);
    WR8(ZP->temp0a, cpu.a);
    angle_(AngleToPoint, slot, 0xB6FA);
    push8(cpu.a);
    lda(0x80);
    WR8(ZP->temp00, cpu.a);
    lda(0x02);
    WR8(ZP->temp01, cpu.a);
    cpu.a = pull8();
    abi_nz(cpu.a);
    velocity_from_a(slot, 0xB707);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_DripThenAim12DB(void)
{
    DripThenAim12DB(cpu.x);
}

/*
 * @routine 101D:37B SpillThenClear101D
 * @run 71:C37B
 * @stop C3B4
 * WHAT IT DOES: Every 16 frames throws a kind $9C piece at random; cleared after OBJ_WORK_D frames.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpillThenClear101D(uint8_t slot)
{
    lda(0x10);
    WR8(OBJ->sprite_attr[slot], cpu.a);
    abi_nz(DEC8(OBJ->work_d[slot]));
    if ((cpu.p & P_Z) != 0) {
        ClearObject(slot);
        return;
    }
    lda(RD8(ZP->wave_counter));
    lda((uint8_t)(cpu.a & 0x0F));
    if (cpu.a != 0) {
        return;
    }
    if (!find_from30(0xC391)) {
        return;
    }
    start_at_place(0x9C, 0xC398);
    random_a(0xC39B);
    lda((uint8_t)(cpu.a & 0x0F));
    add_a((uint8_t)~0x08, true);
    WR8(OBJ->vx_hi[cpu.y], cpu.a);
    random_a(0xC3A6);
    lda((uint8_t)(cpu.a & 0x0F));
    add_a((uint8_t)~0x10, true);
    WR8(OBJ->vy_hi[cpu.y], cpu.a);
    sxy_();
    move(cpu.x, 0xC3B2);
    sxy_();
}

void abi_SpillThenClear101D(void)
{
    SpillThenClear101D(cpu.x);
}

/*
 * @routine 0CAC:075 AimUntilInWindow0CAC
 * @run 70:B875
 * @stop B8AB
 * WHAT IT DOES: Plays its list flying to point ($80, $20); once in the window, OBJ_WORK_E 192 and substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AimUntilInWindow0CAC(uint8_t slot)
{
    step_list(slot, 0xB8AB, true, 0xB880);
    WR8(ZP->temp09, 0);
    lda(0x80);
    WR8(ZP->temp08, cpu.a);
    WR8(ZP->temp0b, 0);
    lda(0x20);
    WR8(ZP->temp0a, cpu.a);
    angle_(AngleToPoint, slot, 0xB88F);
    push8(cpu.a);
    WR8(ZP->temp00, 0);
    lda(0x01);
    WR8(ZP->temp01, cpu.a);
    cpu.a = pull8();
    abi_nz(cpu.a);
    velocity_from_a(slot, 0xB89A);
    move(slot, 0xB89D);
    jsr_push(0xB8A0);
    leaf_b3_carry_exit_shim(InWindow0CAC(slot));
    jsr_pop();
    if ((cpu.p & P_C) == 0) {
        return;
    }
    lda(0xC0);
    WR8(OBJ->work_e[slot], cpu.a);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_AimUntilInWindow0CAC(void)
{
    AimUntilInWindow0CAC(cpu.x);
}

/*
 * @routine 13FD:39D MoveTurningToSlot0_13FD
 * @run 71:C39D
 * @stop C3D5
 * WHAT IT DOES: Moves at its angle and turns it by up to 8 towards the point above slot 0.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void MoveTurningToSlot0_13FD(uint8_t slot)
{
    lda(0xC0);
    WR8(ZP->temp00, cpu.a);
    lda(0x01);
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_j[slot]));
    velocity_from_a(slot, 0xC3AB);
    move(slot, 0xC3AE);
    lda(RD8(OBJ->x_lo[0]));
    WR8(ZP->temp08, cpu.a);
    lda(RD8(OBJ->x_hi[0]));
    WR8(ZP->temp09, cpu.a);
    lda(0x30);
    WR8(ZP->temp0a, cpu.a);
    WR8(ZP->temp0b, 0);
    angle_(AngleToPoint, slot, 0xC3C1);
    WR8(ZP->temp02, cpu.a);
    lda(0x08);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_j[slot]));
    WR8(ZP->temp01, cpu.a);
    {
        TurnAngleResult turned;

        jsr_push(0xC3CF);
        turned = TurnAngleToward();
        turn_angle_exit_shim(turned);
        jsr_pop();
    }
    lda((uint8_t)(cpu.a & 0xF8));
    WR8(OBJ->work_j[slot], cpu.a);
}

void abi_MoveTurningToSlot0_13FD(void)
{
    MoveTurningToSlot0_13FD(cpu.x);
}

/*
 * @routine 161E:53C FillFourColumns161E
 * @run 71:CD3C
 * @stop CD5A
 * WHAT IT DOES: Four rows of four cells of tile word $0110 at the address by its argument.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FillFourColumns161E(uint8_t slot)
{
    lda(0x04);
    WR8(ZP->temp00, cpu.a);
    WR8(ZP->temp08, 0);
    do {
        sub_(VramWriteByArg161E, slot, 0xCD45);
        cpu.y = 0x04;
        do {
            st1(0x10);
            st2(0x01);
            cpu.y = (uint8_t)(cpu.y - 1);
            abi_nz(cpu.y);
        } while ((cpu.p & P_Z) == 0);
        lda(RD8(ZP->temp08));
        add_a(0x40, false);
        WR8(ZP->temp08, cpu.a);
        abi_nz(DEC8(ZP->temp00));
    } while ((cpu.p & P_Z) == 0);
}

void abi_FillFourColumns161E(void)
{
    FillFourColumns161E(cpu.x);
}
