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
#include "calls_b41.h"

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

static void near_x(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    abi_ended(ended_of_distance(DistanceXToPlayer(slot)));
    jsr_pop();
}
#include "ops6280.h"
#include "leaf_b.h"
#include "leaf_b3.h"
#include "calls_b4.h"
#include "calls_b5.h"
#include "calls_b14.h"
#include "calls_b37.h"
#include "calls_b38.h"
#include "calls_b39.h"
#include "common_objects.h"
#include "stage_enemies_l8.h"

/* FallToGroundAt98 on the registers. */
void abi_FallToGroundAt98(void);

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

static void turn_(uint16_t ret)
{
    TurnAngleResult turned;

    jsr_push(ret);
    turned = TurnAngleToward();
    turn_angle_exit_shim(turned);
    jsr_pop();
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

static void move_and_land_(uint8_t slot, uint16_t ret)
{
    lda(0x04);
    jsr_push(ret);
    mover_exit_shim(MoveAndLand(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0), 0x02);
    jsr_pop();
}

static void eor1_(uint16_t column, uint8_t slot)
{
    lda(RD8_IDX(column, slot));
    lda((uint8_t)(cpu.a ^ 0x01));
    WR8_IDX(column, slot, cpu.a);
}

/*
 * @routine 101F:7FF RearmInPlay101F
 * @run 71:D7FF
 * @stop D847
 * WHAT IT DOES: While not in sub-mode 3: moves with the scroll and, as its delay runs out, starts copies of its works.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RearmInPlay101F(uint8_t slot)
{
    lda(rd8(zGameSubMode));
    cmp(cpu.a, 0x03);
    if (cpu.a == 0x03) {
        return;
    }
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record(slot, 0xD80E);
        lda(RD8(OBJ->start_arg[slot]));
        lda((uint8_t)(cpu.a & 0xF0));
        WR8(OBJ->work_d[slot], cpu.a);
        lda(RD8(OBJ->start_arg[slot]));
        lda((uint8_t)(cpu.a & 0x0F));
        WR8(OBJ->work_e[slot], cpu.a);
        return;
    }
    sub_(MoveWithScrollY1020, slot, 0xD822);
    lda(RD8(OBJ->work_d[slot]));
    if (cpu.a == 0) {
        WR8(ZP->temp00, 0);
        sub_(StartCopyOfWorks1020_047, slot, 0xD82B);
        lda(RD8(ZP->temp00));
        if (cpu.a != 0) {
            random_a(0xD832);
            lda((uint8_t)(cpu.a & 0x0F));
            add_a(0x10, false);
            WR8(OBJ->work_d[slot], cpu.a);
            abi_nz(INC8(OBJ->work_f[slot]));
            return;
        }
    }
    lda(RD8(OBJ->work_d[slot]));
    if (cpu.a != 0) {
        abi_nz(DEC8(OBJ->work_d[slot]));
    }
}

void abi_RearmInPlay101F(void)
{
    RearmInPlay101F(cpu.x);
}

/*
 * @routine 0B4C:627 RideThrowing0B4C
 * @run 70:BE27
 * @stop BE76
 * WHAT IT DOES: Every fourth count: throws and scripts, hopping higher on landing; at the list's end becomes kind $30.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RideThrowing0B4C(uint8_t slot)
{
    lda(RD8(OBJ->work_h[slot]));
    lda((uint8_t)(cpu.a & 0x03));
    if (cpu.a != 0) {
        return;
    }
    step_list(slot, 0xBE76, false, 0xBE39);
    if ((cpu.p & P_Z) != 0) {
        WR8(OBJ->work_i[slot], 0);
        ldy(0x11);
        clear_slot_in_y(0xBE6D);
        put_(COL(OBJ->kind), slot, 0x30);
        WR8(OBJ->state[slot], 0);
        return;
    }
    abi_nz(DEC8(OBJ->work_d[slot]));
    jsr_push(0xBE41);
    throw_exit_shim(ThrowOnCounts0B4C(slot));
    jsr_pop();
    jsr_push(0xBE44);
    abi_flag(P_C, ScriptByFrame0B4C(slot));      /* its C goes into the fall's terrain probe */
    jsr_pop();
    jsr_push(0xBE47);
    abi_FallToGroundAt98();
    jsr_pop();
    if ((cpu.p & P_C) == 0) {
        return;
    }
    lda(RD8(OBJ->work_k[slot]));
    asl_();
    tay_();
    from_(COL(OBJ->vy_hi), slot, 0xBE84);
    from_(COL(OBJ->vy_lo), slot, 0xBE83);
    lda(RD8(OBJ->work_k[slot]));
    cmp(cpu.a, 0x02);
    if (cpu.a != 0x02) {
        abi_nz(INC8(OBJ->work_k[slot]));
    }
}

void abi_RideThrowing0B4C(void)
{
    RideThrowing0B4C(cpu.x);
}

/*
 * @routine 161E:55A DrawColumnWhenReady161E
 * @run 71:CD5A
 * @stop CDA9
 * WHAT IT DOES: Once off the left edge and not yet drawn: draws four rows of four cells from the argument's tile list.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DrawColumnWhenReady161E(uint8_t slot)
{
    WR8(ZP->temp08, 0);
    sub_(VramReadByArg161E, slot, 0xCD5F);
    lda(rd8(VDC_DATA_LO));
    ldy(rd8(VDC_DATA_HI));
    cmp(cpu.a, 0x13);
    if (cpu.a == 0x13) {
        return;
    }
    lda(RD8(OBJ->x_hi[slot]));
    cmp(cpu.a, 0xFF);
    if (cpu.a != 0xFF) {
        return;
    }
    lda(RD8(OBJ->x_lo[slot]));
    if ((cpu.p & P_N) == 0) {
        return;
    }
    lda(0x04);
    WR8(ZP->temp00, cpu.a);
    WR8(ZP->temp08, 0);
    ldy(RD8(OBJ->work_d[slot]));
    lda(rd8((uint16_t)(0xCDC5 + cpu.y)));
    tay_();
    abi_nz(cpu.y);
    do {
        sub_(VramWriteByArg161E, slot, 0xCD85);
        lda(rd8((uint16_t)(0xCDC9 + cpu.y)));
        push8(cpu.x);
        cpu.x = cpu.a;
        lda(0x04);
        WR8(ZP->temp01, cpu.a);
        do {
            lda(rd8((uint16_t)(0xCDD1 + cpu.x)));
            wr8(VDC_DATA_LO, cpu.a);
            st2(0xB1);
            cpu.x = (uint8_t)(cpu.x + 1);
            abi_nz(DEC8(ZP->temp01));
        } while ((cpu.p & P_Z) == 0);
        pull_x();
        cpu.y = (uint8_t)(cpu.y + 1);
        lda(RD8(ZP->temp08));
        add_a(0x40, false);
        WR8(ZP->temp08, cpu.a);
        abi_nz(DEC8(ZP->temp00));
    } while ((cpu.p & P_Z) == 0);
}

void abi_DrawColumnWhenReady161E(void)
{
    DrawColumnWhenReady161E(cpu.x);
}

/*
 * @routine 101E:26B TurnThenTrail101E
 * @run 71:CA6B
 * @stop CABC
 * WHAT IT DOES: Turns while the list plays; then aims from the next slot beside the player and fills the trail with that angle.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void TurnThenTrail101E(uint8_t slot)
{
    ldy(RD8(OBJ->facing_left[slot]));
    lda(RD8(OBJ->work_d[slot]));
    add_a(rd8((uint16_t)(0xCAD5 + cpu.y)), false);
    WR8(OBJ->work_d[slot], cpu.a);
    step_list(slot, 0xCABC, true, 0xCA83);
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    sound(0x1A, 0xCA8A);
    WR8(ZP->temp08, 0);
    WR8(ZP->temp09, 0);
    lda(RD8(OBJ->work_n[slot]));
    lda((uint8_t)(cpu.a & 0x01));
    asl_();
    tay_();
    lda(rd8((uint16_t)(0xCAD7 + cpu.y)));
    WR8(ZP->temp0a, cpu.a);
    lda(rd8((uint16_t)(0xCAD8 + cpu.y)));
    WR8(ZP->temp0b, cpu.a);
    push8(cpu.x);
    cpu.x = (uint8_t)(cpu.x + 1);
    abi_nz(cpu.x);
    angle_(AngleToPlayerOffset, cpu.x, 0xCAA4);
    pull_x();
    lda((uint8_t)(cpu.a & 0xF8));
    WR8(OBJ->work_d[slot], cpu.a);
    cpu.y = 0;
    do {
        wr8((uint16_t)(0xC7FC + cpu.y), cpu.a);
        cpu.y = (uint8_t)(cpu.y + 1);
        cmp(cpu.y, 0x80);
    } while (cpu.y < 0x80);
    put_(COL(OBJ->work_m), slot, 0x02);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_TurnThenTrail101E(void)
{
    TurnThenTrail101E(cpu.x);
}

/*
 * @routine 12DC:670 AimTrailThenSteer12DC
 * @run 70:BE70
 * @stop BEC2
 * WHAT IT DOES: Counts OBJ_WORK_L: turning down while it runs, aiming at the player on its last step, else filling the trail.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AimTrailThenSteer12DC(uint8_t slot)
{
    lda(RD8(OBJ->work_l[slot]));
    if (cpu.a == 0) {
        WR8(OBJ->work_m[slot], 0);
        lda(RD8(OBJ->work_d[slot]));
        cpu.y = 0;
        do {
            wr8((uint16_t)(0xBA41 + cpu.y), cpu.a);
            cpu.y = (uint8_t)(cpu.y + 1);
            cmp(cpu.y, 0xF0);
        } while (cpu.y < 0xF0);
        return;
    }
    abi_nz(DEC8(OBJ->work_l[slot]));
    if ((cpu.p & P_Z) != 0) {
        sound(0x1A, 0xBE7F);
        push8(cpu.x);
        cpu.x = (uint8_t)(cpu.x + 1);
        abi_nz(cpu.x);
        WR8(ZP->temp08, 0);
        WR8(ZP->temp09, 0);
        lda(0xF0);
        WR8(ZP->temp0a, cpu.a);
        lda(0xFF);
        WR8(ZP->temp0b, cpu.a);
        angle_(AngleToPlayerOffset, cpu.x, 0xBE90);
        pull_x();
        lda((uint8_t)(cpu.a & 0xF8));
        WR8(OBJ->work_d[slot], cpu.a);
        put_(COL(OBJ->work_m), slot, 0x01);
        return;
    }
    lda(0x40);
    WR8(ZP->temp02, cpu.a);
    lda(0x08);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    WR8(ZP->temp01, cpu.a);
    turn_(0xBEBC);
    lda((uint8_t)(cpu.a & 0xF8));
    WR8(OBJ->work_d[slot], cpu.a);
}

void abi_AimTrailThenSteer12DC(void)
{
    AimTrailThenSteer12DC(cpu.x);
}

/*
 * @routine 161D:37E AimAheadOfOwner161D
 * @run 71:C37E
 * @stop C3D0
 * WHAT IT DOES: Aims at the hit box point of the object in OBJ_WORK_L, off by a random side, and substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AimAheadOfOwner161D(uint8_t slot)
{
    ldy(RD8(OBJ->work_l[slot]));
    lda(RD8(OBJ->hitbox_dx[cpu.y]));
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->facing_left[cpu.y]));
    if (cpu.a != 0) {
        lda(RD8(ZP->temp00));
        lda((uint8_t)(cpu.a ^ 0xFF));
        lda((uint8_t)(cpu.a + 1));
        WR8(ZP->temp00, cpu.a);
    }
    lda(RD8(OBJ->x_lo[cpu.y]));
    add_a(RD8(ZP->temp00), false);
    WR8(ZP->temp08, cpu.a);
    lda(RD8(OBJ->x_hi[cpu.y]));
    add_a(0x00, (cpu.p & P_C) != 0);
    WR8(ZP->temp09, cpu.a);
    lda(RD8(OBJ->y_hi[cpu.y]));
    WR8(ZP->temp0b, cpu.a);
    lda(RD8(OBJ->y_lo[cpu.y]));
    WR8(ZP->temp0a, cpu.a);
    angle_(AngleToPoint, slot, 0xC3AE);
    WR8(ZP->temp02, cpu.a);
    lda(0x00);
    WR8(ZP->temp00, cpu.a);
    lda(0x06);
    WR8(ZP->temp01, cpu.a);
    random_a(0xC3BB);
    lda((uint8_t)(cpu.a & 0x01));
    tay_();
    lda(RD8(ZP->temp02));
    add_a(rd8((uint16_t)(0xC3D0 + cpu.y)), false);
    velocity_from_a(slot, 0xC3C7);
    lda(0x0A);
    WR8(OBJ->work_d[slot], cpu.a);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_AimAheadOfOwner161D(void)
{
    AimAheadOfOwner161D(cpu.x);
}

/*
 * @routine 101B:503 FaceOrCharge101B
 * @run 70:B503
 * @stop B56D
 * WHAT IT DOES: Facing as the player does it goes into PounceChoice101B's leap; else walks in, slows, and may turn back into state 10.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FaceOrCharge101B(uint8_t slot)
{
    lda(RD8(OBJ->facing_left[0]));
    lda((uint8_t)(cpu.a ^ RD8(OBJ->facing_left[slot])));
    if (cpu.a == 0) {
        goto charge_low;
    }
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a == 0) {
        ldy(0x12);
        jsr_push(0xB518);
        (void)ListByRowThenBox101C(slot, cpu.y);
        jsr_pop();
        near_x(slot, 0xB51B);
        cmp(cpu.a, 0x40);
        if (cpu.a < 0x40) {
            stop_here_(slot);
            abi_nz(INC8(OBJ->substate[slot]));
        }
        goto land;
    }
    sub_(SlowByFacing101B, slot, 0xB52D);
    jsr_push(0xB530);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    lda((uint8_t)(cpu.a & 0x01));
    cmp(cpu.a, RD8(OBJ->facing_left[slot]));
    if ((cpu.p & P_Z) == 0) {
        lda(RD8(OBJ->state[0]));
        cmp(cpu.a, 0x03);
        if (cpu.a == 0x03) {
            goto turn_back;
        }
    }
    ldy(0x04);
    jsr_push(0xB543);
    (void)ListByRowThenBox101C(slot, cpu.y);
    jsr_pop();
    if ((cpu.p & P_Z) != 0) {
        RestartIntoStateTwo101B(slot);
        return;
    }
land:
    move_and_land_(slot, 0xB54D);
    return;
turn_back:
    put_(COL(OBJ->work_e), slot, 0x0B);
    sub_(SpeedByPlayerSide101B, slot, 0xB556);
    state_(slot, 0x0A);
    eor1_(COL(OBJ->facing_left), slot);
    WR8(OBJ->substate[slot], 0);
    stop_here_(slot);
    return;
charge_low:
    lda(0x02);
    WR8(OBJ->work_e[slot], cpu.a);
    sub_(SpeedByPlayerSide101B, slot, 0xB632);
    state_(slot, 0x06);
    put_(COL(OBJ->vy_hi), slot, 0xFA);
    WR8(OBJ->substate[slot], 0);
    stop_here_(slot);
}

void abi_FaceOrCharge101B(void)
{
    FaceOrCharge101B(cpu.x);
}

/*
 * @routine 101B:6B6 ChooseByPlayer101B
 * @run 70:B6B6
 * @stop B725
 * WHAT IT DOES: By the distance and the player's state: waits, walks, turns or attacks.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChooseByPlayer101B(uint8_t slot)
{
    near_x(slot, 0xB6B9);
    cmp(cpu.a, 0x28);
    if (cpu.a < 0x28) {
        WR8(OBJ->work_e[slot], 0);
        WR8(OBJ->vx_hi[slot], 0);
        WR8(OBJ->vx_lo[slot], 0);
        state_(slot, 0x03);
        WR8(OBJ->substate[slot], 0);
        stop_here_(slot);
        return;
    }
    lda(RD8(OBJ->state[0]));
    cmp(cpu.a, 0x03);
    if (cpu.a < 0x03) {
        lda(RD8(OBJ->facing_left[slot]));
        lda((uint8_t)(cpu.a ^ RD8(OBJ->facing_left[0])));
        if (cpu.a != 0) {
                put_(COL(OBJ->work_e), slot, 0x08);
            sub_(SpeedByPlayerSide101B, slot, 0xB716);
            state_(slot, 0x09);
            stop_here_(slot);
            WR8(OBJ->substate[slot], 0);
            return;
        }
    }
    call_routine(0xB6CF, 0xB725);
    if ((cpu.p & P_C) == 0 || (cpu.p & P_Z) == 0) {
        return;
    }
    WR8(OBJ->work_e[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    put_(COL(OBJ->work_f), slot, 0x40);
    put_(COL(OBJ->frame), slot, 0x2E);
    jsr_push(0xB702);
    hit_box_row_exit_shim(HitBoxByFrameRow101B(slot));
    jsr_pop();
    state_(slot, 0x05);
    stop_here_(slot);
}

void abi_ChooseByPlayer101B(void)
{
    ChooseByPlayer101B(cpu.x);
}

/*
 * @routine 101B:6AA MoveThenPounceOrChoose101B
 * @run 70:B6AA
 * WHAT IT DOES: Moves and lands; then by a random bit leaps as PounceChoice101B does, or chooses (ChooseByPlayer101B).
 * HOW: The calls in turn; the leap is the code at $B5FD, written out here.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void MoveThenPounceOrChoose101B(uint8_t slot)
{
    move_and_land_(slot, 0xB6AF);
    lda((uint8_t)(cpu.a & 0x01));
    if (cpu.a == 0) {
        lda(0x04);
        WR8(OBJ->work_e[slot], cpu.a);
        sub_(SpeedByPlayerSide101B, slot, 0xB605);
        state_(slot, 0x07);
        put_(COL(OBJ->vy_hi), slot, 0xFC);
        WR8(OBJ->substate[slot], 0);
        stop_here_(slot);
        return;
    }
    ChooseByPlayer101B(slot);
}

void abi_MoveThenPounceOrChoose101B(void)
{
    MoveThenPounceOrChoose101B(cpu.x);
}

/*
 * @routine 101B:696 LandThenChoose101B
 * @run 70:B696
 * WHAT IT DOES: Plays row 2 to a landing, then by the distance and the player's state: wait, walk, turn or attack.
 * HOW: The calls in turn; runs into MoveThenPounceOrChoose101B.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LandThenChoose101B(uint8_t slot)
{
    ldy(0x02);
    jsr_push(0xB69B);
    (void)ListByRowThenBox101C(slot, cpu.y);
    jsr_pop();
    if ((cpu.p & P_Z) != 0) {
        WR8(OBJ->substate[slot], 0);
        WR8(OBJ->work_e[slot], 0);
        sub_(SpeedByPlayerSide101B, slot, 0xB6AA);
    } else if ((cpu.p & P_C) == 0) {
        ChooseByPlayer101B(slot);
        return;
    }
    MoveThenPounceOrChoose101B(slot);
}

void abi_LandThenChoose101B(void)
{
    LandThenChoose101B(cpu.x);
}

/*
 * @routine 12DB:4B2 OrbitTowardPoint12DB
 * @run 70:B4B2
 * @stop B523
 * WHAT IT DOES: Flies turning toward one of four points at random rates; after OBJ_WORK_H frames goes to state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void OrbitTowardPoint12DB(uint8_t slot)
{
    step_list(slot, 0xB4A3, true, 0xB4BD);
    lda(RD8(OBJ->work_f[slot]));
    lda((uint8_t)(cpu.a & 0x1F));
    if (cpu.a == 0) {
        sound(0x29, 0xB4C9);
    }
    lda(0xC0);
    WR8(ZP->temp00, cpu.a);
    lda(0x00);
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    velocity_from_a(slot, 0xB4D7);
    move(slot, 0xB4DA);
    random_a(0xB4DD);
    lda((uint8_t)(cpu.a & 0x03));
    asl_();
    tay_();
    lda(0x00);
    WR8(ZP->temp09, cpu.a);
    lda(rd8((uint16_t)(0xB523 + cpu.y)));
    WR8(ZP->temp08, cpu.a);
    lda(0x00);
    WR8(ZP->temp0b, cpu.a);
    lda(rd8((uint16_t)(0xB524 + cpu.y)));
    WR8(ZP->temp0a, cpu.a);
    angle_(AngleToPoint, slot, 0xB4F6);
    push8(cpu.a);
    random_a(0xB4FA);
    lda((uint8_t)(cpu.a & 0x07));
    tay_();
    lda(rd8((uint16_t)(0xB52B + cpu.y)));
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    WR8(ZP->temp01, cpu.a);
    cpu.a = pull8();
    abi_nz(cpu.a);
    WR8(ZP->temp02, cpu.a);
    turn_(0xB50D);
    WR8(OBJ->work_d[slot], cpu.a);
    abi_nz(DEC8(OBJ->work_h[slot]));
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    put_(COL(OBJ->work_h), slot, 0x80);
    state_(slot, 0x03);
    WR8(OBJ->substate[slot], 0);
}

void abi_OrbitTowardPoint12DB(void)
{
    OrbitTowardPoint12DB(cpu.x);
}

/*
 * @routine 101D:0E1 CircleUntilSignal101D
 * @run 71:C0E1
 * @stop C16F
 * WHAT IT DOES: Circles toward one of eight points with a swelling speed; when slot $11 names it near the top, state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CircleUntilSignal101D(uint8_t slot)
{
    lda(RD8(OBJ->work_m[0x11]));
    if ((cpu.p & P_N) == 0) {
        cmp(cpu.a, RD8(OBJ->start_arg[slot]));
        if ((cpu.p & P_Z) != 0) {
            bool high;

            lda(RD8(OBJ->y_hi[slot]));
            high = (cpu.p & P_N) != 0;
            if (!high) {
                lda(RD8(OBJ->y_lo[slot]));
                cmp(cpu.a, 0x40);
                high = cpu.a < 0x40;
            }
            if (high) {
                abi_nz(INC8(OBJ->state[slot]));
                WR8(OBJ->substate[slot], 0);
                return;
            }
        }
    }
    lda(RD8(OBJ->work_h[slot]));
    if (cpu.a == 0) {
        random_a(0xC106);
        lda((uint8_t)(cpu.a & 0x3F));
        add_a(0x40, false);
        WR8(OBJ->work_h[slot], cpu.a);
        random_a(0xC111);
        lda((uint8_t)(cpu.a & 0x07));
        WR8(OBJ->work_g[slot], cpu.a);
    }
    abi_nz(DEC8(OBJ->work_h[slot]));
    lda(0xC0);
    WR8(ZP->temp00, cpu.a);
    WR8(ZP->temp01, 0);
    lda(RD8(OBJ->work_k[slot]));
    jsr_push(0xC125);
    scale_exit_shim(ScaleByCosine(cpu.a));
    jsr_pop();
    lda(rd8(zProduct1));
    add_a(0x20, false);
    WR8(ZP->temp00, cpu.a);
    lda(rd8(zProduct2));
    add_a(0x01, (cpu.p & P_C) != 0);
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    velocity_from_a(slot, 0xC138);
    move(slot, 0xC13B);
    abi_nz(INC8(OBJ->work_k[slot]));
    lda(RD8(OBJ->work_g[slot]));
    asl_();
    asl_();
    tay_();
    lda(rd8((uint16_t)(0xC16F + cpu.y)));
    WR8(ZP->temp08, cpu.a);
    lda(rd8((uint16_t)(0xC170 + cpu.y)));
    WR8(ZP->temp09, cpu.a);
    lda(rd8((uint16_t)(0xC171 + cpu.y)));
    WR8(ZP->temp0a, cpu.a);
    lda(rd8((uint16_t)(0xC172 + cpu.y)));
    WR8(ZP->temp0b, cpu.a);
    angle_(AngleToPoint, slot, 0xC15B);
    WR8(ZP->temp02, cpu.a);
    lda(0x02);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    WR8(ZP->temp01, cpu.a);
    turn_(0xC169);
    lda((uint8_t)(cpu.a & 0xFE));
    WR8(OBJ->work_d[slot], cpu.a);
}

void abi_CircleUntilSignal101D(void)
{
    CircleUntilSignal101D(cpu.x);
}
