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
#include "calls_b47.h"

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

/* LDA #kind and JSR StartObjectAtPlace: the object at X's place, in slot Y. */
static void start_at_place(uint8_t kind, uint16_t ret)
{
    lda(kind);
    jsr_push(ret);
    copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
    jsr_pop();
}

static void add_a(uint8_t value, bool carry_in)
{
    Sum sum = add_bytes(cpu.a, value, carry_in);

    lda(sum.value);
    abi_flag(P_C, sum.carry);
    abi_flag(P_V, sum.overflow);
}

static void ldy(uint8_t value)
{
    cpu.y = value;
    abi_nz(value);
}

static void near_x(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    abi_ended(ended_of_distance(DistanceXToPlayer(slot)));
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

static void asl_(void)
{
    abi_flag(P_C, (cpu.a & 0x80) != 0);
    lda((uint8_t)(cpu.a << 1));
}

static void tay_(void)
{
    cpu.y = cpu.a;
}

static void mirror_x_(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    negate_exit_shim(NegateVelocityX(slot));
    jsr_pop();
}

static void attack_from_sound0F6D_(uint8_t slot);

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

/* ProbeTileSideBit1 from C32D, the offset pair's index in Y: carry set at a tile with bit 1. */
static void probe_side_y_(uint8_t slot)
{
    lda(RD8(OBJ->x_lo[slot]));
    abi_flag(P_C, false);
    add_a(rd8((uint16_t)(0xC357 + cpu.y)), false);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->x_hi[slot]));
    add_a(rd8((uint16_t)(0xC358 + cpu.y)), (cpu.p & P_C) != 0);
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->y_lo[slot]));
    add_a(0x16, false);
    WR8(ZP->temp02, cpu.a);
    cpu.a = 0;
    add_a(RD8(OBJ->y_hi[slot]), (cpu.p & P_C) != 0);
    WR8(ZP->temp03, cpu.a);
    void_(abi_StageTileReadVector9991, 0xC34F);
    lda((uint8_t)(cpu.a & 0x02));
    abi_flag(P_C, cpu.a != 0);
}

/* The leap of StepListThenStartPieceAndWalk's end: state 3, list 0, walking left or by the facing. */
static void walk_off_(uint8_t slot)
{
    lda(0x03);
    WR8(OBJ->state[slot], cpu.a);
    lda(0x00);
    WR8(OBJ->work_d[slot], cpu.a);
    void_(abi_ClearAnimationThenStepListC585, 0xBC91);
    lda(0x60);
    WR8(OBJ->vx_lo[slot], cpu.a);
    lda(0xFF);
    WR8(OBJ->vx_hi[slot], cpu.a);
    lda(RD8(OBJ->facing_left[slot]));
    if (cpu.a != 0) {
        negate_exit_shim(NegateVelocityX(slot));
    }
}

/* FaceHopStateTen0F6C from its Y speed on. */
static void hop_state_ten_(uint8_t slot)
{
    lda(0x80);
    WR8(OBJ->vy_lo[slot], cpu.a);
    lda(0xFD);
    WR8(OBJ->vy_hi[slot], cpu.a);
    sub_(SpeedByDistance0F6C, slot, 0xBF88);
    lda(0x0E);
    WR8(OBJ->work_d[slot], cpu.a);
    void_(abi_ClearAnimationThenStepListC585, 0xBF90);
    lda(0x0A);
    WR8(OBJ->state[slot], cpu.a);
}

/* AttackRounds0F6D from C08F: sound $D4, a leap by the facing, list 2 and substate on. */
static void attack_from_sound0F6D_(uint8_t slot)
{
    sound(0xD4, 0xC094);
    lda(0xFC);
    WR8(OBJ->vy_hi[slot], cpu.a);
    jsr_push(0xC09C);
    axis_move_exit_shim(ApplyVelocityY(slot));
    jsr_pop();
    lda(0x40);
    WR8(OBJ->vx_lo[slot], cpu.a);
    lda(0xFD);
    WR8(OBJ->vx_hi[slot], cpu.a);
    lda(RD8(OBJ->facing_left[slot]));
    if (cpu.a != 0) {
        mirror_x_(slot, 0xC0AE);
    }
    lda(0x00);
    WR8(OBJ->vy_lo[slot], cpu.a);
    lda(0xFE);
    WR8(OBJ->vy_hi[slot], cpu.a);
    lda(0x02);
    WR8(OBJ->work_d[slot], cpu.a);
    void_(abi_ClearAnimationThenStepListC585, 0xC0C0);
    abi_nz(INC8(OBJ->substate[slot]));
}

/*
 * @routine 0F6D:316 StepSideOffsetProbe0F6D
 * @run 71:C316
 * @stop C324
 * WHAT IT DOES: The side probe of the second offset pairs, by the direction of the X speed.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StepSideOffsetProbe0F6D(uint8_t slot)
{
    lda(RD8(OBJ->vx_hi[slot]));
    abi_flag(P_C, (cpu.a & 0x80) != 0);
    lda((uint8_t)(cpu.a << 1));
    rol_a();
    lda((uint8_t)(cpu.a & 0x01));
    asl_();
    abi_flag(P_C, false);
    add_a(0x04, false);
    tay_();
    probe_side_y_(slot);
}

void abi_StepSideOffsetProbe0F6D(void)
{
    StepSideOffsetProbe0F6D(cpu.x);
}

/*
 * @routine 0F6B:64B RiseOrCircle0F6B
 * @run 70:B64B
 * @stop B698
 * WHAT IT DOES: Rises circling to Y $98 shedding pieces; then lists and substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RiseOrCircle0F6B(uint8_t slot)
{
    lda(RD8(OBJ->y_lo[slot]));
    cmp(cpu.a, 0x98);
    if (cpu.a >= 0x98) {
        lda(0x01);
        WR8(OBJ->work_g[0x50], cpu.a);
        WR8(OBJ->work_e[slot], 0);
        void_(abi_StepListByNumberTable, 0xB65D);
        abi_nz(INC8(OBJ->substate[slot]));
        return;
    }
    lda(0x00);
    WR8(ZP->temp00, cpu.a);
    lda(0x01);
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_f[slot]));
    jsr_push(0xB66F);
    scale_exit_shim(ScaleByCosine(cpu.a));
    jsr_pop();
    lda(rd8(zProduct2));
    WR8(OBJ->vx_hi[slot], cpu.a);
    lda(rd8(zProduct1));
    WR8(OBJ->vx_lo[slot], cpu.a);
    WR8(OBJ->vy_hi[slot], 0);
    put_(COL(OBJ->vy_lo), slot, 0x80);
    lda(RD8(OBJ->work_g[slot]));
    add_a(0x80, false);
    WR8(OBJ->work_g[slot], cpu.a);
    lda(RD8(OBJ->work_f[slot]));
    add_a(0x02, (cpu.p & P_C) != 0);
    WR8(OBJ->work_f[slot], cpu.a);
    move_x_(slot, 0xB695);
    jsr_push(0xB698);
    axis_move_exit_shim(ApplyVelocityY(slot));
    jsr_pop();
    (void)ListThenScatter0F6B(slot);
}

void abi_RiseOrCircle0F6B(void)
{
    RiseOrCircle0F6B(cpu.x);
}

/*
 * @routine 0F6C:5B6 StandByFrame3_0F6C
 * @run 70:BDB6
 * @stop BDC6
 * WHAT IT DOES: State 6 with frame 3 and OBJ_WORK_F 8.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StandByFrame3_0F6C(uint8_t slot)
{
    put_(COL(OBJ->work_f), slot, 0x08);
    put_(COL(OBJ->state), slot, 0x06);
    put_(COL(OBJ->frame), slot, 0x03);
}

void abi_StandByFrame3_0F6C(void)
{
    StandByFrame3_0F6C(cpu.x);
}

/*
 * @routine 0F6C:5C6 BrakeOrThrow0F6C
 * @run 70:BDC6
 * @stop BE22
 * WHAT IT DOES: Pressed keys count OBJ_WORK_F down to a slide; else every 16th frame spends a heart on a kind $AF piece.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BrakeOrThrow0F6C(uint8_t slot)
{
    lda(rd8(BiosJoyTrigger));
    lda((uint8_t)(cpu.a & 0xEF));
    if (cpu.a != 0) {
        abi_nz(DEC8(OBJ->work_f[slot]));
        if ((cpu.p & P_Z) != 0) {
            lda(0x01);
            WR8(OBJ->work_e[0], cpu.a);
            lda(0x0D);
            WR8(OBJ->work_d[0], cpu.a);
            void_(abi_ClearAnimationThenStepListC585, 0xBDDF);
            put_(COL(OBJ->state), slot, 0x07);
            put_(COL(OBJ->vx_lo), slot, 0x80);
            put_(COL(OBJ->vx_hi), slot, 0x01);
            lda(RD8(OBJ->facing_left[slot]));
            if (cpu.a != 0) {
                negate_exit_shim(NegateVelocityX(slot));
            }
        }
        return;
    }
    lda(0x40);
    WR8(OBJ->work_e[0], cpu.a);
    lda(0x10);
    WR8(OBJ->work_f[0], cpu.a);
    op_tst(0x0F, RD8(ZP->wave_counter));
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    lda(rd8(zField94));
    if (cpu.a == 0) {
        return;
    }
    jsr_push(0xBE0C);
    {
        uint8_t found_a, to;
        bool found;

        to = FindFreeSlotFrom20(&found_a, &found);
        find_slot_exit_shim(to, found_a, found);
    }
    jsr_pop();
    if ((cpu.p & P_C) == 0) {
        return;
    }
    sound(0x0E, 0xBE13);
    start_at_place(0xAF, 0xBE18);
    lda(rd8(zField94));
    op_sed();
    abi_flag(P_C, true);
    op_sbc(0x01);
    op_cld();
    wr8(zField94, cpu.a);
}

void abi_BrakeOrThrow0F6C(void)
{
    BrakeOrThrow0F6C(cpu.x);
}

/*
 * @routine 0F6C:665 FollowPlayer0F6C
 * @run 70:BE65
 * @stop BEF7
 * WHAT IT DOES: Keeps 8 dots behind the player, turning at walls; stands with frame 3 once there, or walks off.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FollowPlayer0F6C(uint8_t slot)
{
    lda(rd8(zPlayerHealth));
    if (cpu.a != 0) {
        lda(RD8(OBJ->y_lo[0]));
        cmp(cpu.a, 0x9A);
        if (cpu.a != 0x9A) {
            goto follow;
        }
        lda(RD8(OBJ->state[0]));
        if (cpu.a != 0) {
            goto follow;
        }
    }
    lda(0x01);
    WR8(OBJ->work_e[0], cpu.a);
    put_(COL(OBJ->hitbox_on), slot, 0x02);
    void_(abi_ToggleFacing, 0xBE82);
    walk_off_(slot);
    return;
follow:
    void_(abi_StepListByNumberTableC585, 0xBE88);
    lda(0x40);
    WR8(OBJ->work_e[0], cpu.a);
    lda(0x10);
    WR8(OBJ->work_f[0], cpu.a);
    lda(RD8(OBJ->facing_left[0]));
    if (cpu.a != 0) {
        goto behind;
    }
    lda(RD8(OBJ->x_lo[0]));
    abi_flag(P_C, false);
    add_a(0x08, false);
    cmp(cpu.a, RD8(OBJ->x_lo[slot]));
    if ((cpu.p & P_Z) != 0) {
        goto at_left;
    }
    if ((cpu.p & P_C) == 0) {
        goto leftward;
    }
rightward:
    put_(COL(OBJ->facing_left), slot, 0x01);
    ldy(0x00);
    jsr_push(0xBEAE);
    probe_side_y_(slot);
    jsr_pop();
    if ((cpu.p & P_C) != 0) {
        goto turn;
    }
    abi_nz(INC8(OBJ->x_lo[slot]));
    return;
behind:
    lda(RD8(OBJ->x_lo[0]));
    abi_flag(P_C, false);
    add_a(0xF8, false);
    cmp(cpu.a, RD8(OBJ->x_lo[slot]));
    if ((cpu.p & P_Z) != 0) {
        goto at_right;
    }
    if ((cpu.p & P_C) != 0) {
        goto rightward;
    }
leftward:
    WR8(OBJ->facing_left[slot], 0);
    ldy(0x02);
    jsr_push(0xBEC9);
    probe_side_y_(slot);
    jsr_pop();
    if ((cpu.p & P_C) != 0) {
        goto turn;
    }
    abi_nz(DEC8(OBJ->x_lo[slot]));
    return;
turn:
    lda(RD8(OBJ->state[0]));
    if (cpu.a == 0) {
        lda(RD8(OBJ->facing_left[0]));
        lda((uint8_t)(cpu.a ^ 0x01));
        lda((uint8_t)(cpu.a & 0x01));
        WR8(OBJ->facing_left[0], cpu.a);
    }
    return;
at_left:
    lda(RD8(OBJ->state[0]));
    if (cpu.a != 0) {
        return;
    }
    WR8(OBJ->facing_left[slot], 0);
    StandByFrame3_0F6C(slot);
    return;
at_right:
    lda(RD8(OBJ->state[0]));
    if (cpu.a != 0) {
        return;
    }
    put_(COL(OBJ->facing_left), slot, 0x01);
    StandByFrame3_0F6C(slot);
}

void abi_FollowPlayer0F6C(void)
{
    FollowPlayer0F6C(cpu.x);
}

/*
 * @routine 0F6C:748 FallThenHop0F6C
 * @run 70:BF48
 * @stop BF70
 * WHAT IT DOES: Falls; on landing takes the boss's values and goes on into FaceHopStateTen0F6C.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallThenHop0F6C(uint8_t slot)
{
    void_(abi_StepListByNumberTableC585, 0xBF4B);
    sub_(StepSideOffsetProbe0F6D, slot, 0xBF4E);
    if ((cpu.p & P_C) != 0) {
        WR8(OBJ->vx_lo[slot], 0);
        WR8(OBJ->vx_hi[slot], 0);
    }
    jsr_push(0xBF59);
    (void)MoveFallLand0F6D(slot, cpu.y);
    jsr_pop();
    if ((cpu.p & P_C) == 0) {
        return;
    }
    put_(COL(OBJ->hitbox_on), slot, 0x32);
    put_(COL(OBJ->work_c), slot, 0x02);
    lda(RD8(OBJ->health[0x10]));
    WR8(OBJ->health[slot], cpu.a);
    put_(COL(OBJ->work_b), slot, 0x0C);
    FaceHopStateTen0F6C(slot);
}

void abi_FallThenHop0F6C(void)
{
    FallThenHop0F6C(cpu.x);
}

/*
 * @routine 0F6C:7CA LandThenChooseHop0F6C
 * @run 70:BFCA
 * @stop BFFD
 * WHAT IT DOES: On landing, hops again, leaps away, or goes to state 12 by the distance and the count.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LandThenChooseHop0F6C(uint8_t slot)
{
    void_(abi_StepListByNumberTableC585, 0xBFCD);
    sub_(StepSideOffsetProbe0F6D, slot, 0xBFD0);
    if ((cpu.p & P_C) != 0) {
        WR8(OBJ->vx_lo[slot], 0);
        WR8(OBJ->vx_hi[slot], 0);
    }
    jsr_push(0xBFDB);
    (void)MoveFallLand0F6D(slot, cpu.y);
    jsr_pop();
    if ((cpu.p & P_C) == 0) {
        return;
    }
    near_x(slot, 0xBFE0);
    cmp(cpu.a, 0x58);
    if (cpu.a >= 0x58) {
        lda(RD8(OBJ->vx_hi[slot]));
        lda((uint8_t)(cpu.a | RD8(OBJ->vx_hi[slot])));
        if (cpu.a == 0) {
            LeapBack0F6C(slot);
            return;
        }
        abi_nz(INC8(OBJ->substate[slot]));
        lda(RD8(OBJ->substate[slot]));
        cmp(cpu.a, 0x03);
        if (cpu.a < 0x03) {
            hop_state_ten_(slot);
            return;
        }
        near_x(slot, 0xBFF9);
        cmp(cpu.a, 0x68);
        if (cpu.a >= 0x68) {
            LeapBack0F6C(slot);
            return;
        }
    }
    FaceCallStateTwelve0F6C(slot);
}

void abi_LandThenChooseHop0F6C(void)
{
    LandThenChooseHop0F6C(cpu.x);
}

/*
 * @routine 0F6C:816 LeapBack0F6C
 * @run 71:C016
 * @stop C04C
 * WHAT IT DOES: Leaps from the player in state 11.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LeapBack0F6C(uint8_t slot)
{
    jsr_push(0xC019);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    lda((uint8_t)(cpu.a & 0x01));
    WR8(OBJ->facing_left[slot], cpu.a);
    put_(COL(OBJ->vx_lo), slot, 0xD0);
    put_(COL(OBJ->vx_hi), slot, 0xFD);
    lda(RD8(OBJ->facing_left[slot]));
    if (cpu.a != 0) {
        mirror_x_(slot, 0xC030);
    }
    put_(COL(OBJ->vy_lo), slot, 0x80);
    put_(COL(OBJ->vy_hi), slot, 0xFA);
    put_(COL(OBJ->work_d), slot, 0x03);
    void_(abi_ClearAnimationThenStepListC585, 0xC042);
    put_(COL(OBJ->state), slot, 0x0B);
    WR8(OBJ->substate[slot], 0);
}

void abi_LeapBack0F6C(void)
{
    LeapBack0F6C(cpu.x);
}

/*
 * @routine 0F6D:04C HopInTwo0F6D
 * @run 71:C04C
 * @stop C085
 * WHAT IT DOES: Lands, plays list 15, then hops again or attacks by the distance.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HopInTwo0F6D(uint8_t slot)
{
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a == 0) {
        void_(abi_StepListByNumberTableC585, 0xC054);
        sub_(StepSideOffsetProbe0F6D, slot, 0xC057);
        if ((cpu.p & P_C) != 0) {
            WR8(OBJ->vx_lo[slot], 0);
            WR8(OBJ->vx_hi[slot], 0);
        }
        jsr_push(0xC062);
        (void)MoveFallLand0F6D(slot, cpu.y);
        jsr_pop();
        if ((cpu.p & P_C) == 0) {
            return;
        }
        put_(COL(OBJ->work_d), slot, 0x0F);
        void_(abi_ClearAnimationThenStepListC585, 0xC06C);
        abi_nz(INC8(OBJ->substate[slot]));
        return;
    }
    void_(abi_StepListByNumberTableC585, 0xC073);
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    near_x(slot, 0xC078);
    cmp(cpu.a, 0x50);
    if (cpu.a >= 0x50) {
        FaceHopStateTen0F6C(slot);
        return;
    }
    sub_(FaceCallStateTwelve0F6C, slot, 0xC082);
    attack_from_sound0F6D_(slot);
}

void abi_HopInTwo0F6D(void)
{
    HopInTwo0F6D(cpu.x);
}

/*
 * @routine 0F6D:085 AttackRounds0F6D
 * @run 71:C085
 * @stop C160
 * WHAT IT DOES: A leaping attack: leap, land with a sound, slide to a stop, then hop or attack again.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AttackRounds0F6D(uint8_t slot)
{
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a == 0) {
        void_(abi_StepListByNumberTableC585, 0xC08D);
        if ((cpu.p & P_Z) == 0) {
            return;
        }
        attack_from_sound0F6D_(slot);
        return;
    }
    lda((uint8_t)(cpu.a - 1));
    if (cpu.a == 0) {
        lda(RD8(OBJ->anim_timer[slot]));
        cmp(cpu.a, 0x01);
        if (cpu.a == 0x01) {
            lda(RD8(OBJ->anim_step[slot]));
            cmp(cpu.a, 0x05);
            if (cpu.a == 0x05) {
                sound(0x07, 0xC0DA);
            }
        }
        void_(abi_StepListByNumberTableC585, 0xC0DD);
        sub_(StepSideOffsetProbe0F6D, slot, 0xC0E0);
        if ((cpu.p & P_C) != 0) {
            WR8(OBJ->vx_lo[slot], 0);
            WR8(OBJ->vx_hi[slot], 0);
        }
        jsr_push(0xC0EB);
        (void)MoveFallLand0F6D(slot, cpu.y);
        jsr_pop();
        if ((cpu.p & P_C) == 0) {
            return;
        }
        put_(COL(OBJ->work_d), slot, 0x08);
        void_(abi_ClearAnimationThenStepListC585, 0xC0F5);
        put_(COL(OBJ->vx_lo), slot, 0x80);
        put_(COL(OBJ->vx_hi), slot, 0xFE);
        lda(RD8(OBJ->facing_left[slot]));
        if (cpu.a != 0) {
            mirror_x_(slot, 0xC107);
        }
        abi_nz(INC8(OBJ->substate[slot]));
        return;
    }
    void_(abi_StepListByNumberTableC585, 0xC10E);
    if ((cpu.p & P_Z) == 0) {
        move_x_(slot, 0xC113);
        sub_(StepSideOffsetProbe0F6D, slot, 0xC116);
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
        lda(rd8((uint16_t)(0xC160 + cpu.y)));
        abi_flag(P_C, false);
        add_a(RD8(OBJ->vx_lo[slot]), (cpu.p & P_C) != 0);
        WR8(OBJ->vx_lo[slot], cpu.a);
        lda(rd8((uint16_t)(0xC161 + cpu.y)));
        add_a(RD8(OBJ->vx_hi[slot]), (cpu.p & P_C) != 0);
        WR8(OBJ->vx_hi[slot], cpu.a);
        lda((uint8_t)(cpu.a ^ RD8(ZP->temp00)));
        lda((uint8_t)(cpu.a & 0x80));
        if (cpu.a != 0) {
            WR8(OBJ->vx_hi[slot], 0);
            WR8(OBJ->vx_lo[slot], 0);
        }
        return;
    }
    near_x(slot, 0xC153);
    cmp(cpu.a, 0x50);
    if (cpu.a >= 0x50) {
        FaceHopStateTen0F6C(slot);
        return;
    }
    sub_(FaceCallStateTwelve0F6C, slot, 0xC15D);
    attack_from_sound0F6D_(slot);
}

void abi_AttackRounds0F6D(void)
{
    AttackRounds0F6D(cpu.x);
}
