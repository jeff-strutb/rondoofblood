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
#include "calls_b48.h"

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

static void velocity_from_a(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    scale_exit_shim(SetVelocityFromAngle(cpu.a, slot));
    jsr_pop();
}

/* ROL of A through the carry. */
static void rol_a(void)
{
    bool out = (cpu.a & 0x80) != 0;

    lda((uint8_t)((cpu.a << 1) | ((cpu.p & P_C) != 0 ? 1 : 0)));
    abi_flag(P_C, out);
}

#include "ops6280.h"
#include "ops6280.h"
#include "calls_b9.h"
#include "calls_b14.h"
#include "calls_b16.h"
#include "calls_b37.h"
#include "calls_b38.h"
#include "calls_b43.h"
#include "calls_b47.h"
#include "calls_b43.h"

/* Resident routines of the boss overlay on the registers. */
void abi_StepListByNumberTableC585(void);
void abi_ClearAnimationThenStepListC585(void);
void abi_StepListByNumberTable(void);
void abi_ToggleFacing(void);
void abi_StageTileReadVector9991(void);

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

static void tay_(void)
{
    cpu.y = cpu.a;
}

static void state_(uint8_t slot, uint8_t state)
{
    put_(COL(OBJ->state), slot, state);
}

static void mirror_x_(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    negate_exit_shim(NegateVelocityX(slot));
    jsr_pop();
}

static void turn_(uint16_t ret)
{
    TurnAngleResult turned;

    jsr_push(ret);
    turned = TurnAngleToward();
    turn_angle_exit_shim(turned);
    jsr_pop();
}

static void sxy_(void)
{
    uint8_t t = cpu.x;

    cpu.x = cpu.y;
    cpu.y = t;
}

/* JSR to a vector for an angle: what it leaves on the registers. */
static void angle_(AngleExit (*to)(uint8_t), uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    angle_exit_shim(to(slot));
    jsr_pop();
}

static void stop_here_(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
}

static void leap_in0F6D_(uint8_t slot);
static void shade_up18DD_(uint8_t slot);
static void shade_amount18DD_(uint8_t slot, bool half);

static bool find_from20_(uint16_t ret)
{
    uint8_t found_a, to;
    bool found;

    jsr_push(ret);
    to = FindFreeSlotFrom20(&found_a, &found);
    find_slot_exit_shim(to, found_a, found);
    jsr_pop();
    return found;
}

/* The tail of HomeAroundSlot16_13FC (its code from the compare of the angles on, A the new angle). */
static void home_tail_(uint8_t slot)
{
    add_a((uint8_t)~RD8(ZP->temp02), true);
    add_a(0x04, false);
    cmp(cpu.a, 0x08);
    if (cpu.a < 0x08) {
        lda(RD8(OBJ->work_e[slot]));
        cmp(cpu.a, rd8(WorkByteA));
        if ((cpu.p & P_C) != 0) {
            lda(rd8(WorkByteA));
            WR8(OBJ->work_e[slot], cpu.a);
            WR8(OBJ->work_f[slot], 0);
            return;
        }
        lda(RD8(OBJ->work_f[slot]));
        add_a(rd8(WorkByteB), false);
        WR8(OBJ->work_f[slot], cpu.a);
        lda(RD8(OBJ->work_e[slot]));
        add_a(0x00, (cpu.p & P_C) != 0);
        WR8(OBJ->work_e[slot], cpu.a);
        return;
    }
    lda(RD8(OBJ->work_e[slot]));
    if (cpu.a == 0) {
        return;
    }
    lda(RD8(OBJ->work_f[slot]));
    add_a((uint8_t)~rd8(StreamStepLo), true);
    WR8(OBJ->work_f[slot], cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    add_a((uint8_t)~0x00, (cpu.p & P_C) != 0);
    WR8(OBJ->work_e[slot], cpu.a);
}

static void shared3_(uint8_t a, uint8_t b, uint8_t c)
{
    lda(a);
    wr8(WorkByteA, cpu.a);
    lda(b);
    wr8(WorkByteB, cpu.a);
    lda(c);
    wr8(StreamStepLo, cpu.a);
}


void abi_StreamScrollStep(void);
void abi_StreamFullWalk(void);
void abi_ClearEnemySlots(void);

static void void_(void (*to)(void), uint16_t ret)
{
    jsr_push(ret);
    to();
    jsr_pop();
}

static void move_x_(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    axis_move_exit_shim(ApplyVelocityX(slot));
    jsr_pop();
}

/* LeapFromPlayer0F6D's start (also ShedAndBurst0F6D's): faces the player, list 5, a leap by the facing. */
static void leap_in0F6D_(uint8_t slot)
{
    lda(0x10);
    WR8(OBJ->sprite_attr[slot], cpu.a);
    jsr_push(0xC171);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    lda((uint8_t)(cpu.a & 0x01));
    WR8(OBJ->facing_left[slot], cpu.a);
    lda(0x05);
    WR8(OBJ->work_d[slot], cpu.a);
    void_(abi_ClearAnimationThenStepListC585, 0xC17E);
    lda(0xC0);
    WR8(OBJ->vy_lo[slot], cpu.a);
    lda(0xFD);
    WR8(OBJ->vy_hi[slot], cpu.a);
    lda(0x40);
    WR8(OBJ->vx_lo[slot], cpu.a);
    lda(0x01);
    WR8(OBJ->vx_hi[slot], cpu.a);
    lda(RD8(OBJ->facing_left[slot]));
    if (cpu.a != 0) {
        mirror_x_(slot, 0xC19A);
    }
    abi_nz(INC8(OBJ->substate[slot]));
}

/* The step of byte Y: its distance from the nearer end (halved when `half`) plus 1, plus the frame's bit on carry. */
static void shade_amount18DD_(uint8_t slot, bool half)
{
    lda(cpu.y);
    cmp(cpu.a, 0x0E);
    if (cpu.a >= 0x0E) {
        WR8(ZP->temp00, cpu.a);
        lda(0x1B);
        add_a((uint8_t)~RD8(ZP->temp00), true);
    }
    if (half) {
        abi_flag(P_C, (cpu.a & 0x01) != 0);
        lda((uint8_t)(cpu.a >> 1));
    }
    lda((uint8_t)(cpu.a + 1));
    WR8(ZP->temp00, cpu.a);
    if ((cpu.p & P_C) != 0) {
        lda(RD8(OBJ->work_d[slot]));
        abi_flag(P_C, false);
        add_a(RD8(ZP->temp00), (cpu.p & P_C) != 0);
        WR8(ZP->temp00, cpu.a);
    }
}

static void shade_up18DD_(uint8_t slot)
{
    ldy(0x1B);
    do {
        lda(rd8((uint16_t)(0x3F90 + cpu.y)));
        if ((cpu.p & P_N) != 0) {
            shade_amount18DD_(slot, false);
            lda(rd8((uint16_t)(0x3F90 + cpu.y)));
            abi_flag(P_C, false);
            add_a(RD8(ZP->temp00), (cpu.p & P_C) != 0);
            lda((uint8_t)(cpu.a & 0x7F));
            lda((uint8_t)(cpu.a | 0x80));
            wr8((uint16_t)(0x3F90 + cpu.y), cpu.a);
        }
        cpu.y = (uint8_t)(cpu.y - 1);
        abi_nz(cpu.y);
    } while ((cpu.p & P_N) == 0);
}

/* A tail JMP to LoadObjectRecord's vector. */
static void load_record_tail_(uint8_t slot)
{
    uint8_t nz, last;
    bool carry;

    last = LoadObjectRecord(slot, &nz, &carry);
    load_record_exit_shim(last, nz, carry);
}

/*
 * @routine 0F6D:164 LeapFromPlayer0F6D
 * @run 71:C164
 * @stop C222
 * WHAT IT DOES: Leaps from the player, lands, then slides to a stop and hops.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LeapFromPlayer0F6D(uint8_t slot)
{
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a == 0) {
        leap_in0F6D_(slot);
        return;
    }
    lda((uint8_t)(cpu.a - 1));
    if (cpu.a == 0) {
        void_(abi_StepListByNumberTableC585, 0xC1A4);
        cpu.x = slot;
        jsr_push(0xC1A7);
        abi_StepSideOffsetProbe0F6D();
        jsr_pop();
        if ((cpu.p & P_C) != 0) {
            WR8(OBJ->vx_lo[slot], 0);
            WR8(OBJ->vx_hi[slot], 0);
        }
        jsr_push(0xC1B2);
        (void)MoveFallLand0F6D(slot, cpu.y);
        jsr_pop();
        if ((cpu.p & P_C) == 0) {
            return;
        }
        put_(COL(OBJ->work_d), slot, 0x06);
        void_(abi_ClearAnimationThenStepListC585, 0xC1BC);
        put_(COL(OBJ->vx_lo), slot, 0x40);
        put_(COL(OBJ->vx_hi), slot, 0x01);
        lda(RD8(OBJ->facing_left[slot]));
        if (cpu.a != 0) {
            mirror_x_(slot, 0xC1CE);
        }
        abi_nz(INC8(OBJ->substate[slot]));
        return;
    }
    void_(abi_StepListByNumberTableC585, 0xC1D5);
    if ((cpu.p & P_Z) != 0) {
        WR8(OBJ->sprite_attr[slot], 0);
        put_(COL(OBJ->invuln_timer), slot, 0x60);
        FaceHopStateTen0F6C(slot);
        return;
    }
    move_x_(slot, 0xC1DA);
    cpu.x = slot;
    jsr_push(0xC1DD);
    abi_StepSideOffsetProbe0F6D();
    jsr_pop();
    if ((cpu.p & P_C) != 0) {
        WR8(OBJ->vx_lo[slot], 0);
        WR8(OBJ->vx_hi[slot], 0);
    }
    lda(RD8(OBJ->vx_lo[slot]));
    lda((uint8_t)(cpu.a | RD8(OBJ->vx_hi[slot])));
    if (cpu.a == 0) {
        return;
    }
    lda(RD8(OBJ->vx_hi[slot]));
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->facing_left[slot]));
    asl_();
    tay_();
    lda(rd8((uint16_t)(0xC222 + cpu.y)));
    abi_flag(P_C, false);
    add_a(RD8(OBJ->vx_lo[slot]), (cpu.p & P_C) != 0);
    WR8(OBJ->vx_lo[slot], cpu.a);
    lda(rd8((uint16_t)(0xC223 + cpu.y)));
    add_a(RD8(OBJ->vx_hi[slot]), (cpu.p & P_C) != 0);
    WR8(OBJ->vx_hi[slot], cpu.a);
    lda((uint8_t)(cpu.a ^ RD8(ZP->temp00)));
    lda((uint8_t)(cpu.a & 0x80));
    if (cpu.a != 0) {
        WR8(OBJ->vx_hi[slot], 0);
        WR8(OBJ->vx_lo[slot], 0);
    }
}

void abi_LeapFromPlayer0F6D(void)
{
    LeapFromPlayer0F6D(cpu.x);
}

/*
 * @routine 0F6D:226 ShedAndBurst0F6D
 * @run 71:C226
 * @stop C2E4
 * WHAT IT DOES: Leaps, sheds pieces while its list plays, then dissolves into a kind $22 in slot $16.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ShedAndBurst0F6D(uint8_t slot)
{
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a == 0) {
        leap_in0F6D_(slot);
        return;
    }
    lda((uint8_t)(cpu.a - 1));
    if (cpu.a == 0) {
        void_(abi_StepListByNumberTableC585, 0xC234);
        cpu.x = slot;
        jsr_push(0xC237);
        abi_StepSideOffsetProbe0F6D();
        jsr_pop();
        if ((cpu.p & P_C) != 0) {
            WR8(OBJ->vx_lo[slot], 0);
            WR8(OBJ->vx_hi[slot], 0);
        }
        jsr_push(0xC242);
        (void)MoveFallLand0F6D(slot, cpu.y);
        jsr_pop();
        if ((cpu.p & P_C) == 0) {
            return;
        }
        put_(COL(OBJ->work_d), slot, 0x07);
        void_(abi_ClearAnimationThenStepListC585, 0xC24C);
        abi_nz(INC8(OBJ->substate[slot]));
        sound(0xD5, 0xC254);
        return;
    }
    lda((uint8_t)(cpu.a - 1));
    if (cpu.a == 0) {
        void_(abi_StepListByNumberTableC585, 0xC25B);
        if ((cpu.p & P_Z) == 0) {
            op_tst(0x03, RD8(ZP->wave_counter));
            if ((cpu.p & P_Z) == 0) {
                return;
            }
            if (!find_from20_(0xC265)) {
                return;
            }
            start_at_place(0x9B, 0xC26C);
            sxy_();
            random_a(0xC270);
            lda((uint8_t)(cpu.a & 0x0F));
            add_a((uint8_t)~0x07, true);
            WR8(OBJ->vx_hi[cpu.x], cpu.a);
            jsr_push(0xC27B);
            axis_move_exit_shim(ApplyVelocityX(cpu.x));
            jsr_pop();
            random_a(0xC27E);
            lda((uint8_t)(cpu.a & 0x0F));
            WR8(OBJ->vy_hi[cpu.x], cpu.a);
            jsr_push(0xC286);
            axis_move_exit_shim(ApplyVelocityY(cpu.x));
            jsr_pop();
            sxy_();
            if (!find_from30(0xC28A)) {
                return;
            }
            start_at_place(0xAF, 0xC291);
            return;
        }
        cpu.a = 0;
        WR8(OBJ->work_p[0x50], cpu.a);
        lda(0x40);
        WR8(OBJ->work_o[0x50], cpu.a);
        abi_nz(INC8(OBJ->substate[slot]));
        return;
    }
    lda(RD8(OBJ->work_o[0x50]));
    cmp(cpu.a, 0x10);
    if (cpu.a >= 0x10) {
        op_tst(0x0F, RD8(ZP->wave_counter));
        if ((cpu.p & P_Z) != 0) {
            if (find_from20_(0xC2AE)) {
                start_at_place(0xAF, 0xC2B5);
            }
        }
    }
    push8(cpu.x);
    lda(0x3C);
    WR8(ZP->temp09, cpu.a);
    lda(0x00);
    WR8(ZP->temp08, cpu.a);
    cpu.x = 0x03;
    abi_nz(cpu.x);
    do {
        lda(RD8(OBJ->work_p[0x50]));
        WR8(ZP->temp0f, cpu.a);
        call_routine(0xC2C8, 0xC2E4);
    } while ((cpu.p & P_Z) == 0);
    lda(RD8(ZP->temp0f));
    WR8(OBJ->work_p[0x50], cpu.a);
    abi_nz(DEC8(OBJ->work_o[0x50]));
    if ((cpu.p & P_Z) != 0) {
        pull_x();
        ldy(0x16);
        clear_slot_in_y(0xC2DA);
        start_at_place(0x22, 0xC2DF);
        ClearObject(slot);
        return;
    }
    pull_x();
}

void abi_ShedAndBurst0F6D(void)
{
    ShedAndBurst0F6D(cpu.x);
}

/*
 * @routine 10BD:0BF MapThenFadeB10BD
 * @run 6B:80BF
 * @stop 80C5
 * WHAT IT DOES: The routine at $80B7, then on into the effect fade at $A41D.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void MapThenFadeB10BD(void)
{
    call_routine(0x80C2, 0x80B7);
    run_routine(0xA41D);
}

void abi_MapThenFadeB10BD(void)
{
    MapThenFadeB10BD();
}

/*
 * @routine 10BD:0C5 MapThenFade10BD
 * @run 6B:80C5
 * @stop 80CB
 * WHAT IT DOES: The routine at $80B7, then on into the effect fade at $A3F7.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void MapThenFade10BD(void)
{
    call_routine(0x80C8, 0x80B7);
    run_routine(0xA3F7);
}

void abi_MapThenFade10BD(void)
{
    MapThenFade10BD();
}

/*
 * @routine 13EE:236 ScrollStepInBanks13EE
 * @run 6B:8A36
 * @stop 8A4F
 * WHAT IT DOES: Maps bank 8's pair then the stage's own and steps the object stream.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void ScrollStepInBanks13EE(void)
{
    lda(0x08);
    abi_flag(P_C, false);
    add_a(RD8(ZP->ram_base_bank), (cpu.p & P_C) != 0);
    tam(0x20, cpu.a);
    lda((uint8_t)(cpu.a + 1));
    tam(0x40, cpu.a);
    lda(rd8(0xAD57));
    abi_flag(P_C, false);
    add_a(RD8(ZP->ram_base_bank), (cpu.p & P_C) != 0);
    tam(0x20, cpu.a);
    lda((uint8_t)(cpu.a + 1));
    tam(0x40, cpu.a);
    jsr_push(0x8A4E);
    abi_StreamScrollStep();
    jsr_pop();
}

void abi_ScrollStepInBanks13EE(void)
{
    ScrollStepInBanks13EE();
}

/*
 * @routine 13EE:24F StepThenBank8_13EE
 * @run 6B:8A4F
 * @stop 8A5F
 * WHAT IT DOES: Steps the stream, maps bank 8's pair and goes to $A000.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void StepThenBank8_13EE(void)
{
    jsr_push(0x8A52);
    ScrollStepInBanks13EE();
    jsr_pop();
    lda(0x08);
    abi_flag(P_C, false);
    add_a(RD8(ZP->ram_base_bank), (cpu.p & P_C) != 0);
    tam(0x20, cpu.a);
    lda((uint8_t)(cpu.a + 1));
    tam(0x40, cpu.a);
    run_routine(0xA000);
}

void abi_StepThenBank8_13EE(void)
{
    StepThenBank8_13EE();
}

/*
 * @routine 13EE:25F LoadLevelStream13EE
 * @run 6B:8A5F
 * @stop 8AA4
 * WHAT IT DOES: Clears the enemies, takes the level's stream by zField83 (clearing the events if asked), walks it and steps.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void LoadLevelStream13EE(void)
{
    jsr_push(0x8A62);
    abi_ClearEnemySlots();
    jsr_pop();
    call_routine(0x8A65, 0x80B7);
    lda(RD8(ZP->field83));
    asl_();
    asl_();
    tay_();
    lda(rd8((uint16_t)(0x9F7E + cpu.y)));
    wr8(LevelStreamLo, cpu.a);
    lda(rd8((uint16_t)(0x9F7F + cpu.y)));
    wr8(LevelStreamHi, cpu.a);
    lda(rd8((uint16_t)(0x9F80 + cpu.y)));
    wr8(LevelAxis, cpu.a);
    lda(rd8((uint16_t)(0x9F81 + cpu.y)));
    if (cpu.a != 0) {
        cpu.x = 0x1F;
        abi_nz(cpu.x);
        do {
            wr8((uint16_t)(EventFlags + cpu.x), 0);
            cpu.x = (uint8_t)(cpu.x - 1);
            abi_nz(cpu.x);
        } while ((cpu.p & P_N) == 0);
    }
    lda(0x08);
    abi_flag(P_C, false);
    add_a(RD8(ZP->ram_base_bank), (cpu.p & P_C) != 0);
    tam(0x20, cpu.a);
    lda((uint8_t)(cpu.a + 1));
    tam(0x40, cpu.a);
    lda(rd8(0xAD57));
    abi_flag(P_C, false);
    add_a(RD8(ZP->ram_base_bank), (cpu.p & P_C) != 0);
    tam(0x20, cpu.a);
    lda((uint8_t)(cpu.a + 1));
    tam(0x40, cpu.a);
    jsr_push(0x8AA1);
    abi_StreamFullWalk();
    jsr_pop();
    StepThenBank8_13EE();
}

void abi_LoadLevelStream13EE(void)
{
    LoadLevelStream13EE();
}

/*
 * @routine 13FC:586 HomeBesidePlayer13FC
 * @run 70:BD86
 * @stop BE18
 * WHAT IT DOES: Flies toward a point beside the player as its list plays; after OBJ_WORK_I rounds goes to state 2.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HomeBesidePlayer13FC(uint8_t slot)
{
    step_list(slot, 0xBE1C, true, 0xBD91);
    if ((cpu.p & P_Z) != 0) {
        abi_nz(DEC8(OBJ->work_i[slot]));
        if ((cpu.p & P_Z) != 0) {
            WR8(ZP->raster_effect, 0);
            WR8(ZP->raster_arg, 0);
            WR8(OBJ->hitbox_on[slot], 0);
            stop_here_(slot);
            state_(slot, 0x02);
            WR8(OBJ->substate[slot], 0);
            return;
        }
    }
    lda(RD8(OBJ->frame[slot]));
    cmp(cpu.a, 0x43);
    if (cpu.a == 0x43) {
        sound(0x49, 0xBDBA);
    }
    lda(RD8(OBJ->work_f[slot]));
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    velocity_from_a(slot, 0xBDCA);
    move(slot, 0xBDCD);
    shared3_(0x03, 0x0C, 0x0E);
    lda(RD8(OBJ->work_k[slot]));
    rol_a();
    rol_a();
    lda((uint8_t)(cpu.a & 0x01));
    asl_();
    tay_();
    lda(RD8(OBJ->x_lo[0]));
    abi_flag(P_C, false);
    add_a(rd8((uint16_t)(0xBE18 + cpu.y)), (cpu.p & P_C) != 0);
    WR8(ZP->temp08, cpu.a);
    lda(RD8(OBJ->x_hi[0]));
    add_a(rd8((uint16_t)(0xBE19 + cpu.y)), (cpu.p & P_C) != 0);
    WR8(ZP->temp09, cpu.a);
    lda(0x48);
    WR8(ZP->temp0a, cpu.a);
    lda(0x00);
    WR8(ZP->temp0b, cpu.a);
    angle_(AngleToPoint, slot, 0xBE01);
    WR8(ZP->temp02, cpu.a);
    lda(0x08);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    WR8(ZP->temp01, cpu.a);
    turn_(0xBE0F);
    lda((uint8_t)(cpu.a & 0xF8));
    WR8(OBJ->work_d[slot], cpu.a);
    jsr_push(0xBE17);
    home_tail_(slot);
    jsr_pop();
}

void abi_HomeBesidePlayer13FC(void)
{
    HomeBesidePlayer13FC(cpu.x);
}

/*
 * @routine 18DC:3C2 LoadScatterByArg18DC
 * @run 70:BBC2
 * @stop BC05
 * WHAT IT DOES: Loads, steps by facing, then moves once at random, more for a non-zero argument.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadScatterByArg18DC(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        run_routine(0xBC07);
        return;
    }
    load_record(slot, 0xBBCA);
    ldy(RD8(OBJ->facing_left[slot]));
    from_(COL(OBJ->vx_hi), slot, 0xBC05);
    move_x_(slot, 0xBBD6);
    random_a(0xBBD9);
    lda((uint8_t)(cpu.a & 0x0F));
    add_a((uint8_t)~0x08, true);
    WR8(OBJ->vx_hi[slot], cpu.a);
    lda(RD8(OBJ->start_arg[slot]));
    if (cpu.a != 0) {
        random_a(0xBBE9);
        lda((uint8_t)(cpu.a & 0x3F));
        add_a((uint8_t)~0x20, true);
        WR8(OBJ->vy_hi[slot], cpu.a);
    } else {
        random_a(0xBBF6);
        lda((uint8_t)(cpu.a & 0x1F));
        add_a((uint8_t)~0x10, true);
        WR8(OBJ->vy_hi[slot], cpu.a);
    }
    move(slot, 0xBC01);
    WR8(OBJ->vx_hi[slot], 0);
}

void abi_LoadScatterByArg18DC(void)
{
    LoadScatterByArg18DC(cpu.x);
}

/*
 * @routine 18DC:54D LoadThenList18DC_54D
 * @run 70:BD4D
 * @stop BD6B
 * WHAT IT DOES: Once loaded with argument 0 plays the list at $BD6B and is cleared; else on to $BD76.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadThenList18DC_54D(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record_tail_(slot);
        return;
    }
    lda(RD8(OBJ->start_arg[slot]));
    if (cpu.a != 0) {
        run_routine(0xBD76);
        return;
    }
    step_list(slot, 0xBD6B, true, 0xBD65);
    if ((cpu.p & P_Z) != 0) {
        ClearObject(slot);
    }
}

void abi_LoadThenList18DC_54D(void)
{
    LoadThenList18DC_54D(cpu.x);
}

/*
 * @routine 18DD:1EA ShadeToGauge18DD
 * @run 71:C1EA
 * @stop C260
 * WHAT IT DOES: Moves the 28 marked bytes at $3F90 down, or up while the boss's health is under the gauge, more toward the middle.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ShadeToGauge18DD(uint8_t slot)
{
    lda(RD8(ZP->wave_counter));
    lda((uint8_t)(cpu.a & 0x01));
    WR8(OBJ->work_d[slot], cpu.a);
    lda(RD8(OBJ->health[0x10]));
    if ((cpu.p & P_N) == 0) {
        cmp(cpu.a, rd8(BossGaugeShown));
        if ((cpu.p & P_Z) == 0 && (cpu.p & P_C) == 0) {
            shade_up18DD_(slot);
            return;
        }
    }
    ldy(0x1B);
    do {
        lda(rd8((uint16_t)(0x3F90 + cpu.y)));
        if ((cpu.p & P_N) != 0) {
            shade_amount18DD_(slot, true);
            lda(rd8((uint16_t)(0x3F90 + cpu.y)));
            add_a((uint8_t)~RD8(ZP->temp00), true);
            lda((uint8_t)(cpu.a & 0x7F));
            lda((uint8_t)(cpu.a | 0x80));
            wr8((uint16_t)(0x3F90 + cpu.y), cpu.a);
        }
        cpu.y = (uint8_t)(cpu.y - 1);
        abi_nz(cpu.y);
    } while ((cpu.p & P_N) == 0);
}

void abi_ShadeToGauge18DD(void)
{
    ShadeToGauge18DD(cpu.x);
}
