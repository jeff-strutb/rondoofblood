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
#include "calls_b44.h"

static void lda(uint8_t value) { cpu.a = value; abi_nz(value); }

static void cmp(uint8_t reg, uint8_t value)
{
    abi_flag(P_C, reg >= value);
    abi_nz((uint8_t)(reg - value));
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

static void clear_slot_in_y(uint16_t ret)
{
    jsr_push(ret);
    ClearObjectInY(cpu.y);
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

static void pull_x(void)
{
    cpu.x = pull8();
    abi_nz(cpu.x);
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
#include "stage_enemies_l7.h"
#include "calls_b10.h"
#include "calls_b3.h"
#include "calls_b4.h"
#include "calls_b8.h"
#include "calls_b11.h"
#include "calls_b39.h"
#include "calls_b38.h"
#include "calls_b43.h"
#include "common_objects.h"

/* Resident routines on the registers. */
void abi_SetTimersOf12To15(void);
void abi_SpeedBySideOfScreen(void);
void abi_SpeedFromRandomRow(void);
void abi_PlaySoundTwo(void);
void abi_ClearStageTimers(void);

/* A routine of the same overlay called by the JSR whose return address is ret - 1. */
static void sub_(void (*to)(uint8_t), uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    to(slot);
    jsr_pop();
}

static void put_(uint16_t column, uint8_t slot, uint8_t value)
{
    lda(value);
    WR8_IDX(column, slot, cpu.a);
}

/* Byte `at` + Y of a table to a column. */
static void from_(uint16_t column, uint8_t slot, uint16_t at)
{
    lda(rd8((uint16_t)(at + cpu.y)));
    WR8_IDX(column, slot, cpu.a);
}

static void asl_(void)
{
    abi_flag(P_C, (cpu.a & 0x80) != 0);
    lda((uint8_t)(cpu.a << 1));
}

static void lsr_(void)
{
    abi_flag(P_C, (cpu.a & 0x01) != 0);
    lda((uint8_t)(cpu.a >> 1));
}

static void tay_(void)
{
    cpu.y = cpu.a;
}

/* A step of the Y speed: 8.8 `add` to it. */
static void vy_add_(uint8_t slot, uint8_t add)
{
    lda(RD8(OBJ->vy_lo[slot]));
    add_a(add, false);
    WR8(OBJ->vy_lo[slot], cpu.a);
    lda(RD8(OBJ->vy_hi[slot]));
    add_a(0x00, (cpu.p & P_C) != 0);
    WR8(OBJ->vy_hi[slot], cpu.a);
}

static void state_(uint8_t slot, uint8_t state)
{
    put_(COL(OBJ->state), slot, state);
}

static void y_from_arg_(uint8_t base)
{
    cpu.a = cpu.x;
    add_a((uint8_t)~base, true);
}

static void stop_here_(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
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

/* JSR to a routine on the registers. */
static void abi_(void (*to)(void), uint16_t ret)
{
    jsr_push(ret);
    to();
    jsr_pop();
}

static void probe_(uint8_t slot, uint8_t height, uint8_t request, uint16_t ret)
{
    lda(height);
    WR8(ZP->product.mid, cpu.a);
    lda(request);
    jsr_push(ret);
    probe_exit_shim(ProbeTerrain(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0));
    jsr_pop();
}

static void row_(uint8_t y, uint16_t ret)
{
    ldy(y);
    jsr_push(ret);
    abi_ended(frame_step_exit_shim(StepListByIndex088A(cpu.x, cpu.y)));
    jsr_pop();
}

/* LandWithRow4_088B from its landing probe on. */
static void land_tail_(uint8_t slot)
{
    lda(0x04);
    jsr_push(0xB133);
    mover_exit_shim(StopOnLanding(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0), 0x01);
    jsr_pop();
    if ((cpu.p & P_C) == 0) {
        LeaveWhenOff088B(slot, cpu.y);
        return;
    }
    abi_(abi_ClearStageTimers, 0xB138);
    state_(slot, 0x03);
    abi_(abi_PlaySoundTwo, 0xB140);
}

static void zero_speeds_(uint8_t slot)
{
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
}

/* A raised dot of the mask each other count: the routine at $BC72 with OBJ_WORK_K, which counts up to `end`. */
static bool dots_until_(uint8_t slot, uint8_t end, uint16_t ret)
{
    lda(RD8(OBJ->work_j[slot]));
    lda((uint8_t)(cpu.a & 0x01));
    if (cpu.a != 0) {
        return false;
    }
    lda(RD8(OBJ->work_k[slot]));
    jsr_push(ret);
    DotsRowByA088C();
    jsr_pop();
    abi_nz(INC8(OBJ->work_k[slot]));
    lda(RD8(OBJ->work_k[slot]));
    cmp(cpu.a, end);
    return cpu.a == end;
}

/*
 * @routine 05CC:362 CarryIfOffSides05CC
 * @run 70:BB62
 * @stop BB76
 * WHAT IT DOES: Carry set when the object is off the first screen or within 16 dots of its sides.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CarryIfOffSides05CC(uint8_t slot)
{
    lda(RD8(OBJ->x_hi[slot]));
    if (cpu.a == 0) {
        lda(RD8(OBJ->x_lo[slot]));
        cmp(cpu.a, 0xF0);
        if (cpu.a < 0xF0) {
            cmp(cpu.a, 0x10);
            if (cpu.a >= 0x10) {
                abi_flag(P_C, false);
                return;
            }
        }
    }
    abi_flag(P_C, true);
}

void abi_CarryIfOffSides05CC(void)
{
    CarryIfOffSides05CC(cpu.x);
}

/*
 * @routine 05CB:6D0 StopAndFlag05CB
 * @run 70:B6D0
 * @stop B6E5
 * WHAT IT DOES: Sets $3E0F, stops the fall and the animation, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StopAndFlag05CB(uint8_t slot)
{
    lda(0x01);
    wr8(ScrollXLo + 7, cpu.a);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    stop_here_(slot);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_StopAndFlag05CB(void)
{
    StopAndFlag05CB(cpu.x);
}

/*
 * @routine 05CB:77F AttrByWork05CB
 * @run 70:B77F
 * @stop B795
 * WHAT IT DOES: At three counts of OBJ_WORK_E, changes the sprite attribute.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AttrByWork05CB(uint8_t slot)
{
    lda(RD8(OBJ->work_e[slot]));
    cpu.y = 0;
    for (;;) {
        cmp(cpu.a, rd8((uint16_t)(0xB795 + cpu.y)));
        if (cpu.a == rd8((uint16_t)(0xB795 + cpu.y))) {
            break;
        }
        cpu.y = (uint8_t)(cpu.y + 1);
        cmp(cpu.y, 0x03);
        if (cpu.y >= 0x03) {
            return;
        }
    }
    from_(COL(OBJ->sprite_attr), slot, 0xB798);
}

void abi_AttrByWork05CB(void)
{
    AttrByWork05CB(cpu.x);
}

/*
 * @routine 05CB:756 SinkThrowThenFall05CB
 * @run 70:B756
 * @stop B77F
 * WHAT IT DOES: Sinks, changing attributes and throwing, until Y $B8; then rises slowly with substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SinkThrowThenFall05CB(uint8_t slot)
{
    sub_(SinkToB8_05CB, slot, 0xB759);
    sub_(AttrByWork05CB, slot, 0xB75C);
    jsr_push(0xB75F);
    throw_exit_shim(ThrowOnCounts05CB(slot));
    jsr_pop();
    lda(RD8(OBJ->work_e[slot]));
    if (cpu.a != 0) {
        abi_nz(DEC8(OBJ->work_e[slot]));
    }
    lda(RD8(OBJ->y_lo[slot]));
    cmp(cpu.a, 0xB8);
    if (cpu.a < 0xB8) {
        return;
    }
    WR8(OBJ->vy_hi[slot], 0);
    put_(COL(OBJ->vy_lo), slot, 0x40);
    put_(COL(OBJ->work_g), slot, 0x01);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_SinkThrowThenFall05CB(void)
{
    SinkThrowThenFall05CB(cpu.x);
}

/*
 * @routine 072C:6BF HideThenFall072C
 * @run 70:BEBF
 * @stop BEC4
 * WHAT IT DOES: Hit box off, then FallAndGo072C.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HideThenFall072C(uint8_t slot)
{
    WR8(OBJ->hitbox_on[slot], 0);
    FallAndGo072C(slot);
}

void abi_HideThenFall072C(void)
{
    HideThenFall072C(cpu.x);
}

/*
 * @routine 09EC:125 ScatterBySlot09EC
 * @run 70:B925
 * @stop B950
 * WHAT IT DOES: Takes a speed by its slot, hit box off, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ScatterBySlot09EC(uint8_t slot)
{
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a != 0) {
        FallThenClear09EC_170(slot);
        return;
    }
    y_from_arg_(0x12);
    asl_();
    asl_();
    tay_();
    from_(COL(OBJ->vx_hi), slot, 0xB951);
    from_(COL(OBJ->vx_lo), slot, 0xB950);
    from_(COL(OBJ->vy_hi), slot, 0xB953);
    from_(COL(OBJ->vy_lo), slot, 0xB952);
    WR8(OBJ->hitbox_on[slot], 0);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_ScatterBySlot09EC(void)
{
    ScatterBySlot09EC(cpu.x);
}

/*
 * @routine 09EC:170 FallThenClear09EC_170
 * @run 70:B970
 * @stop B98D
 * WHAT IT DOES: Falls; cleared below the screen.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallThenClear09EC_170(uint8_t slot)
{
    vy_add_(slot, 0x18);
    move(slot, 0xB984);
    lda(RD8(OBJ->y_hi[slot]));
    if (cpu.a != 0) {
        ClearObject(slot);
    }
}

void abi_FallThenClear09EC_170(void)
{
    FallThenClear09EC_170(cpu.x);
}

/*
 * @routine 088C:4B0 FourMaskedRows088C
 * @run 70:BCB0
 * @stop BCDB
 * WHAT IT DOES: Masks four VRAM tiles of a column from the address table's entry Y; nothing when its high byte is 0.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void FourMaskedRows088C(void)
{
    lda(RD8(ZP->bios_d.lo));
    lda((uint8_t)(cpu.a & 0x0F));
    abi_flag(P_C, false);
    add_a(rd8((uint16_t)(RD16_LH2(ZP->bios_b.lo, ZP->bios_b.hi) + cpu.y)), false);
    WR8(ZP->bios_c.lo, cpu.a);
    cpu.y = (uint8_t)(cpu.y + 1);
    abi_nz(cpu.y);
    lda(rd8((uint16_t)(RD16_LH2(ZP->bios_b.lo, ZP->bios_b.hi) + cpu.y)));
    if (cpu.a == 0) {
        return;
    }
    WR8(ZP->bios_c.hi, cpu.a);
    jsr_push(0xBCC2);
    AndVramWithMask088C(cpu.x);
    jsr_pop();
    lda(RD8(ZP->bios_c.lo));
    add_a(0x10, false);
    WR8(ZP->bios_c.lo, cpu.a);
    jsr_push(0xBCCB);
    AndVramWithMask088C(cpu.x);
    jsr_pop();
    lda(RD8(ZP->bios_c.lo));
    add_a(0x10, false);
    WR8(ZP->bios_c.lo, cpu.a);
    jsr_push(0xBCD4);
    AndVramWithMask088C(cpu.x);
    jsr_pop();
    lda(RD8(ZP->bios_c.lo));
    add_a(0x10, false);
    WR8(ZP->bios_c.lo, cpu.a);
    AndVramWithMask088C(cpu.x);
}

void abi_FourMaskedRows088C(void)
{
    FourMaskedRows088C();
}

/*
 * @routine 088C:472 DotsRowByA088C
 * @run 70:BC72
 * @stop BCB0
 * WHAT IT DOES: Masks eight rows of VRAM tiles below row A with a random mask.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void DotsRowByA088C(void)
{
    push8(cpu.x);
    abi_flag(P_C, false);
    add_a(0x09, false);
    WR8(ZP->bios_a.lo, cpu.a);
    lsr_();
    lsr_();
    lsr_();
    lda((uint8_t)(cpu.a & 0x10));
    add_a(0x0B, false);
    WR8(ZP->bios_b.lo, cpu.a);
    cpu.a = 0;
    add_a(0xBD, (cpu.p & P_C) != 0);
    WR8(ZP->bios_b.hi, cpu.a);
    cpu.x = 0x07;
    abi_nz(cpu.x);
    do {
        random_a(0xBC8C);
        lda((uint8_t)(cpu.a | rd8(zRandom2)));
        wr8((uint16_t)(0x3B40 + cpu.x), cpu.a);
        cpu.x = (uint8_t)(cpu.x - 1);
        abi_nz(cpu.x);
    } while ((cpu.p & P_Z) == 0);
    wr8(0x3B40, 0);
    cpu.x = 0x07;
    abi_nz(cpu.x);
    do {
        lda(cpu.x);
        abi_flag(P_C, false);
        add_a(RD8(ZP->bios_a.lo), false);
        WR8(ZP->bios_d.lo, cpu.a);
        lsr_();
        lsr_();
        lda((uint8_t)(cpu.a & 0x1C));
        tay_();
        jsr_push(0xBCA7);
        FourMaskedRows088C();
        jsr_pop();
        cpu.y = (uint8_t)(cpu.y + 1);
        abi_nz(cpu.y);
        jsr_push(0xBCAB);
        FourMaskedRows088C();
        jsr_pop();
        cpu.x = (uint8_t)(cpu.x - 1);
        abi_nz(cpu.x);
    } while ((cpu.p & P_N) == 0);
    pull_x();
}

void abi_DotsRowByA088C(void)
{
    DotsRowByA088C();
}

/*
 * @routine 088B:60F DotsUntil37_088B
 * @run 70:B60F
 * @stop B630
 * WHAT IT DOES: Every other count raises dots to row $37, then substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DotsUntil37_088B(uint8_t slot)
{
    if (!dots_until_(slot, 0x37, 0xB61C)) {
        return;
    }
    stop_here_(slot);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_DotsUntil37_088B(void)
{
    DotsUntil37_088B(cpu.x);
}

/*
 * @routine 088B:640 DotsUntilB7ThenHand088B
 * @run 70:B640
 * @stop B665
 * WHAT IT DOES: Every other count raises dots to row $B7, then hands over to a kind $2D in slot $16.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DotsUntilB7ThenHand088B(uint8_t slot)
{
    if (!dots_until_(slot, 0xB7, 0xB64D)) {
        return;
    }
    ldy(0x16);
    clear_slot_in_y(0xB65C);
    start_at_place(0x2D, 0xB661);
    ClearObject(slot);
}

void abi_DotsUntilB7ThenHand088B(void)
{
    DotsUntilB7ThenHand088B(cpu.x);
}

/*
 * @routine 088A:737 NearElsePatrol088A
 * @run 70:AF37
 * @stop AF50
 * WHAT IT DOES: Within 108 dots of the player state 5, else PatrolThenNextState088A.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void NearElsePatrol088A(uint8_t slot)
{
    sub_(PushByAnswer088A, slot, 0xAF3A);
    lda(RD8(OBJ->facing_left[slot]));
    WR8(OBJ->work_h[slot], cpu.a);
    near_x(slot, 0xAF43);
    cmp(cpu.a, 0x6C);
    if (cpu.a >= 0x6C) {
        PatrolThenNextState088A(slot);
        return;
    }
    state_(slot, 5);
}

void abi_NearElsePatrol088A(void)
{
    NearElsePatrol088A(cpu.x);
}

/*
 * @routine 088B:016 FarElsePatrol088B
 * @run 70:B016
 * @stop B031
 * WHAT IT DOES: From 176 dots of the player state 4, else PatrolThenNextState088A.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FarElsePatrol088B(uint8_t slot)
{
    sub_(PushByAnswer088A, slot, 0xB019);
    lda(RD8(OBJ->facing_left[slot]));
    lda((uint8_t)(cpu.a ^ 0x01));
    WR8(OBJ->work_h[slot], cpu.a);
    near_x(slot, 0xB024);
    cmp(cpu.a, 0xB0);
    if (cpu.a < 0xB0) {
        PatrolThenNextState088A(slot);
        return;
    }
    state_(slot, 4);
}

void abi_FarElsePatrol088B(void)
{
    FarElsePatrol088B(cpu.x);
}

/*
 * @routine 088A:788 PatrolThenNextState088A
 * @run 70:AF88
 * @stop AFDA
 * WHAT IT DOES: Off the sides state 9; else after OBJ_WORK_D takes the next time and a state by health and chance.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PatrolThenNextState088A(uint8_t slot)
{
    lda(RD8(OBJ->x_hi[slot]));
    if (cpu.a == 0) {
        lda(RD8(OBJ->x_lo[slot]));
        cmp(cpu.a, 0x0E);
        if (cpu.a >= 0x0E) {
            cmp(cpu.a, 0xF2);
            if (cpu.a < 0xF2) {
                abi_nz(DEC8(OBJ->work_d[slot]));
                if ((cpu.p & P_Z) == 0) {
                    return;
                }
                stop_here_(slot);
                WR8(OBJ->substate[slot], 0);
                abi_nz(INC8(OBJ->work_i[slot]));
                lda(RD8(OBJ->work_i[slot]));
                lda((uint8_t)(cpu.a & 0x03));
                tay_();
                    from_(COL(OBJ->work_d), slot, 0xAFE2);
                lda(RD8(OBJ->health[slot]));
                lsr_();
                lda((uint8_t)(cpu.a & 0xF0));
                WR8(ZP->temp00, cpu.a);
                random_a(0xAFC9);
                lda((uint8_t)(cpu.a & 0x0F));
                add_a(RD8(ZP->temp00), false);
                tay_();
                lda(rd8((uint16_t)(0xAFE6 + cpu.y)));
                tay_();
                    from_(COL(OBJ->state), slot, 0xAFDA);
                return;
            }
        }
    }
    state_(slot, 0x09);
    WR8(OBJ->substate[slot], 0);
}

void abi_PatrolThenNextState088A(void)
{
    PatrolThenNextState088A(cpu.x);
}

/*
 * @routine 088B:179 CircleOrChoose088B
 * @run 70:B179
 * @stop B203
 * WHAT IT DOES: Kept on screen; every 16 counts rises across when low, else a state routine by chance.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CircleOrChoose088B(uint8_t slot)
{
    {
        bool high;

        lda(RD8(OBJ->y_hi[slot]));
        high = cpu.a != 0;
        if (!high) {
            lda(RD8(OBJ->y_lo[slot]));
            cmp(cpu.a, 0x10);
            high = cpu.a < 0x10;
        }
        if (high) {
            WR8(OBJ->y_hi[slot], 0);
                put_(COL(OBJ->y_lo), slot, 0x10);
                put_(COL(OBJ->frame), slot, 0x20);
            return;
        }
    }
    lda(RD8(OBJ->x_hi[slot]));
    cmp(cpu.a, 0x01);
    if (cpu.a == 0x01) {
        goto right;
    }
    cmp(cpu.a, 0xFF);
    if (cpu.a == 0xFF) {
        goto left;
    }
    lda(RD8(OBJ->x_lo[slot]));
    cmp(cpu.a, 0x10);
    if (cpu.a < 0x10) {
        goto left;
    }
    cmp(cpu.a, 0xF0);
    if (cpu.a >= 0xF0) {
        goto right;
    }
    abi_nz(DEC8(OBJ->work_e[slot]));
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    put_(COL(OBJ->work_e), slot, 0x10);
    stop_here_(slot);
    WR8(OBJ->substate[slot], 0);
    lda(RD8(OBJ->y_lo[slot]));
    cmp(cpu.a, 0x88);
    if (cpu.a >= 0x88) {
        RiseAcross088B(slot);
        return;
    }
    random_a(0xB1EE);
    lda((uint8_t)(cpu.a & 0x0F));
    tay_();
    lda(rd8((uint16_t)(0xB20D + cpu.y)));
    run_by_a_(0xB203);
    return;
right:
    put_(COL(OBJ->frame), slot, 0x1F);
    WR8(OBJ->facing_left[slot], 0);
    WR8(OBJ->x_hi[slot], 0);
    put_(COL(OBJ->x_lo), slot, 0xEE);
    return;
left:
    put_(COL(OBJ->frame), slot, 0x1F);
    put_(COL(OBJ->facing_left), slot, 0x01);
    WR8(OBJ->x_hi[slot], 0);
    put_(COL(OBJ->x_lo), slot, 0x10);
}

void abi_CircleOrChoose088B(void)
{
    CircleOrChoose088B(cpu.x);
}

/*
 * @routine 088B:238 RiseAcross088B
 * @run 70:B238
 * @stop B240
 * WHAT IT DOES: Starts a rise, then SpeedBySideOfScreen.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RiseAcross088B(uint8_t slot)
{
    put_(COL(OBJ->vy_hi), slot, 0xF8);
    WR8(OBJ->vy_lo[slot], 0);
    abi_SpeedBySideOfScreen();
}

void abi_RiseAcross088B(void)
{
    RiseAcross088B(cpu.x);
}

/*
 * @routine 088B:2AF FallWithRow6_088B
 * @run 70:B2AF
 * @stop B2E1
 * WHAT IT DOES: Falls on list row 6; on the floor stops with its sounds, state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallWithRow6_088B(uint8_t slot)
{
    row_(0x06, 0xB2B4);
    move(slot, 0xB2B7);
    probe_(slot, 0x04, 0x09, 0xB2C0);
    lda((uint8_t)(cpu.a & 0x01));
    if (cpu.a == 0) {
        LeaveWhenOff088B(slot, cpu.y);
        return;
    }
    sound(0x54, 0xB2C9);
    abi_(abi_PlaySoundTwo, 0xB2CC);
    zero_speeds_(slot);
    state_(slot, 0x03);
}

void abi_FallWithRow6_088B(void)
{
    FallWithRow6_088B(cpu.x);
}

/*
 * @routine 088B:37A LeapThenLand088B
 * @run 70:B37A
 * @stop B396
 * WHAT IT DOES: Leaps with a speed from a random row; then LandWithRow4_088B's landing.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LeapThenLand088B(uint8_t slot)
{
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a != 0) {
        land_tail_(slot);
        return;
    }
    abi_(abi_SetTimersOf12To15, 0xB385);
    abi_(abi_SpeedFromRandomRow, 0xB388);
    put_(COL(OBJ->vy_hi), slot, 0xF6);
    put_(COL(OBJ->frame), slot, 0x08);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_LeapThenLand088B(void)
{
    LeapThenLand088B(cpu.x);
}

/*
 * @routine 088B:3F2 AimAtPlayerAcross088B
 * @run 70:B3F2
 * @stop B454
 * WHAT IT DOES: On list row 14's end aims above the player and takes off, then FlyRow16_088B.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AimAtPlayerAcross088B(uint8_t slot)
{
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a != 0) {
        FlyRow16_088B(slot);
        return;
    }
    row_(0x0E, 0xB3FF);
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    lda(RD8(OBJ->x_lo[0]));
    add_a((uint8_t)~RD8(OBJ->x_lo[slot]), true);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->x_hi[0]));
    add_a((uint8_t)~RD8(OBJ->x_hi[slot]), (cpu.p & P_C) != 0);
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->y_lo[0]));
    add_a((uint8_t)~RD8(OBJ->y_lo[slot]), true);
    WR8(ZP->temp02, cpu.a);
    lda(RD8(OBJ->y_hi[0]));
    add_a((uint8_t)~RD8(OBJ->y_hi[slot]), (cpu.p & P_C) != 0);
    WR8(ZP->temp03, cpu.a);
    lda(RD8(ZP->temp02));
    add_a((uint8_t)~0x24, true);
    WR8(ZP->temp02, cpu.a);
    lda(RD8(ZP->temp03));
    add_a((uint8_t)~0x00, (cpu.p & P_C) != 0);
    WR8(ZP->temp03, cpu.a);
    jsr_push(0xB433);
    angle_exit_shim(AngleFromDelta());
    jsr_pop();
    jsr_push(0xB436);
    clamp_angle_exit_shim(ClampAngle088B(cpu.a));
    jsr_pop();
    push8(cpu.a);
    lda(0x07);
    WR8(ZP->temp01, cpu.a);
    lda(0x00);
    WR8(ZP->temp00, cpu.a);
    cpu.a = pull8();
    abi_nz(cpu.a);
    velocity_from_a(slot, 0xB443);
    jsr_push(0xB446);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    lda((uint8_t)(cpu.a & 0x01));
    WR8(OBJ->facing_left[slot], cpu.a);
    sound(0x2D, 0xB450);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_AimAtPlayerAcross088B(void)
{
    AimAtPlayerAcross088B(cpu.x);
}

/*
 * @routine 088B:477 FlyRow16_088B
 * @run 70:B477
 * @stop B482
 * WHAT IT DOES: Flies on list row 16 until off the screen.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FlyRow16_088B(uint8_t slot)
{
    row_(0x10, 0xB47C);
    move(slot, 0xB47F);
    LeaveWhenOff088B(slot, cpu.y);
}

void abi_FlyRow16_088B(void)
{
    FlyRow16_088B(cpu.x);
}

/*
 * @routine 088B:50F LandWithBurst088B
 * @run 70:B50F
 * @stop B543
 * WHAT IT DOES: On landing bursts two rows with sound $30.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LandWithBurst088B(uint8_t slot)
{
    put_(COL(OBJ->frame), slot, 0x0A);
    put_(COL(OBJ->work_f), slot, 0x10);
    lda(0x04);
    jsr_push(0xB51E);
    mover_exit_shim(StopOnLanding(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0), 0x01);
    jsr_pop();
    if ((cpu.p & P_C) != 0) {
        cpu.x = slot;
        abi_(abi_StartRow088B_543, 0xB523);
        cpu.x = slot;
        abi_(abi_StartRow088B_55B, 0xB526);
        abi_(abi_ClearStageTimers, 0xB529);
        sound(0x30, 0xB52E);
        put_(COL(OBJ->work_f), slot, 0x28);
        put_(COL(OBJ->frame), slot, 0x0B);
        put_(COL(OBJ->work_b), slot, 0x12);
        abi_nz(INC8(OBJ->substate[slot]));
    }
    LeaveWhenOff088B(slot, cpu.y);
}

void abi_LandWithBurst088B(void)
{
    LandWithBurst088B(cpu.x);
}

/*
 * @routine 088B:584 HopAtPlayer088B
 * @run 70:B584
 * @stop B5B5
 * WHAT IT DOES: Hops toward the player, then LandWithRow4_088B's landing.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HopAtPlayer088B(uint8_t slot)
{
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a != 0) {
        land_tail_(slot);
        return;
    }
    sound(0x9B, 0xB591);
    jsr_push(0xB594);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    lda((uint8_t)(cpu.a & 0x01));
    asl_();
    tay_();
    from_(COL(OBJ->vx_hi), slot, 0xB5B6);
    from_(COL(OBJ->vx_lo), slot, 0xB5B5);
    put_(COL(OBJ->vy_hi), slot, 0xFE);
    WR8(OBJ->vy_lo[slot], 0);
    put_(COL(OBJ->frame), slot, 0x07);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_HopAtPlayer088B(void)
{
    HopAtPlayer088B(cpu.x);
}

/*
 * @routine 0B4C:4CC SoundAndArmourFrom5_0B4C
 * @run 70:BCCC
 * @stop BCDB
 * WHAT IT DOES: From a hit of 5: sound $11 and OBJ_INVULN_TIMER 6.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SoundAndArmourFrom5_0B4C(uint8_t slot)
{
    cmp(cpu.a, 0x05);
    if (cpu.a < 0x05) {
        return;
    }
    sound(0x11, 0xBCD5);
    put_(COL(OBJ->invuln_timer), slot, 0x06);
}

void abi_SoundAndArmourFrom5_0B4C(void)
{
    SoundAndArmourFrom5_0B4C(cpu.x);
}

/*
 * @routine 0B4C:4A2 ListThenState5_0B4C
 * @run 70:BCA2
 * @stop BCC3
 * WHAT IT DOES: Plays the list at $BCC3; at its end state 5.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenState5_0B4C(uint8_t slot)
{
    put_(COL(OBJ->work_a), slot, 0x04);
    sub_(SoundAndArmourFrom5_0B4C, slot, 0xBCAA);
    step_list(slot, 0xBCC3, false, 0xBCB5);
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    stop_here_(slot);
    state_(slot, 0x05);
}

void abi_ListThenState5_0B4C(void)
{
    ListThenState5_0B4C(cpu.x);
}

/*
 * @routine 0E0B:69B WaterLineAtFrame26_0E0B
 * @run 70:B69B
 * @stop B6BD
 * WHAT IT DOES: At frame $26 moves the water line by OBJ_WORK_F, else clears it.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WaterLineAtFrame26_0E0B(uint8_t slot)
{
    lda(RD8(OBJ->frame[slot]));
    cmp(cpu.a, 0x26);
    if (cpu.a == 0x26) {
        lda(RD8(OBJ->work_f[slot]));
        lda((uint8_t)(cpu.a & 0x07));
        asl_();
        tay_();
        lda(rd8((uint16_t)(0xB6BD + cpu.y)));
        wr8(RasterWaterWanted, cpu.a);
        lda(rd8((uint16_t)(0xB6BE + cpu.y)));
        wr8(LevelYHi, cpu.a);
        return;
    }
    wr8(LevelYHi, 0);
    wr8(RasterWaterWanted, 0);
}

void abi_WaterLineAtFrame26_0E0B(void)
{
    WaterLineAtFrame26_0E0B(cpu.x);
}

/*
 * @routine 0E0B:605 DripShootAndWater0E0B
 * @run 70:B605
 * @stop B640
 * WHAT IT DOES: Drips and moves the water while its list plays; at step 4 shoots a kind $25; at the end state 5.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DripShootAndWater0E0B(uint8_t slot)
{
    sub_(DripAtFrame26_0E0B, slot, 0xB608);
    sub_(WaterLineAtFrame26_0E0B, slot, 0xB60B);
    step_list(slot, 0xB640, true, 0xB616);
    if ((cpu.p & P_Z) != 0) {
        wr8(LevelYHi, 0);
        wr8(RasterWaterWanted, 0);
        state_(slot, 0x05);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    if ((cpu.p & P_C) == 0) {
        return;
    }
    lda(RD8(OBJ->anim_step[slot]));
    cmp(cpu.a, 0x04);
    if (cpu.a != 0x04) {
        return;
    }
    ldy(0x50);
    clear_slot_in_y(0xB626);
    start_at_place(0x25, 0xB62B);
    lda(0x01);
    WR8(OBJ->start_arg[cpu.y], cpu.a);
}

void abi_DripShootAndWater0E0B(void)
{
    DripShootAndWater0E0B(cpu.x);
}

/*
 * @routine 0E0B:7B4 CountThenRasterOff0E0B
 * @run 70:B7B4
 * @stop B7C6
 * WHAT IT DOES: After OBJ_WORK_D turns the raster effect off, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CountThenRasterOff0E0B(uint8_t slot)
{
    abi_nz(DEC8(OBJ->work_d[slot]));
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    WR8(ZP->raster_arg, 0);
    WR8(ZP->raster_effect, 0);
    put_(COL(OBJ->work_d), slot, 0xB0);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_CountThenRasterOff0E0B(void)
{
    CountThenRasterOff0E0B(cpu.x);
}
