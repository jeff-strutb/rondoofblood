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
#include "calls_lift_c.h"
#include "calls_b9.h"
#include "calls_b14.h"
#include "calls_b16.h"
#include "calls_b37.h"
#include "calls_b38.h"
#include "calls_b43.h"
#include "common_objects.h"

void abi_StageTileReadVector9991(void);                    /* object/enemies_l8_st25_more.c */

enum { SIDE_OFFSETS = 0xC357, SIDE_FEET = 0x16, ATTACK_DRAG = 0xC160 };

/* The tile read of ProbeTileSideBit1 (X the object, Y the offset index, A the row's high byte and the add's flags):
 * true at a tile with bit 1. *slot and *y: X and Y as the read leaves them. */
static bool side_read_shim(uint8_t *slot, uint8_t *y, Sum row)
{
    cpu.x = *slot;
    cpu.y = *y;
    cpu.a = row.value;
    abi_nz(row.value);
    abi_flag(P_C, row.carry);
    abi_flag(P_V, row.overflow);
    jsr_push(0xC34F);
    abi_StageTileReadVector9991();
    jsr_pop();
    *slot = cpu.x;
    *y = cpu.y;
    return (cpu.a & 0x02) != 0;
}

/* ProbeTileSideBit1 from $C32D: the point beside the object's feet by the offset pair at *y. */
static bool probe_side(uint8_t *slot, uint8_t *y)
{
    uint8_t value;
    Sum low, high;

    value = RD8(OBJ->x_lo[*slot]);
    low = add_bytes(value, table_byte(SIDE_OFFSETS, *y), false);
    WR8(ZP->temp00, low.value);
    value = RD8(OBJ->x_hi[*slot]);
    high = add_bytes(value, table_byte(SIDE_OFFSETS + 1, *y), low.carry);
    WR8(ZP->temp01, high.value);
    value = RD8(OBJ->y_lo[*slot]);
    low = add_bytes(value, SIDE_FEET, false);
    WR8(ZP->temp02, low.value);
    high = add_bytes(0, RD8(OBJ->y_hi[*slot]), low.carry);
    WR8(ZP->temp03, high.value);
    return side_read_shim(slot, y, high);
}

/* JSR FaceCallStateTwelve0F6C: the Y its list restart leaves. */
static uint8_t face_call_shim(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    FaceCallStateTwelve0F6C(slot);
    jsr_pop();
    return cpu.y;
}

static uint8_t number_list(uint8_t slot, FrameStep *step, uint16_t ret)
{
    L8NumberStep list;

    jsr_push(ret);
    list = StepListByNumberTableC585(slot, 0);          /* the entry Y is not read */
    jsr_pop();
    if (step != 0) {
        *step = list.step;
    }
    return list.y;
}

static void restart_number_list(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ClearAnimationThenStepListC585(slot, 0);
    jsr_pop();
}

/* The probe beside the feet, and at a wall the X speed stopped. */
static void stop_at_side(uint8_t *slot, uint8_t *y, uint16_t ret)
{
    bool wall;

    jsr_push(ret);
    wall = StepSideOffsetProbe0F6D(slot, y);
    jsr_pop();
    if (wall) {
        WR8(OBJ->vx_lo[*slot], 0);
        WR8(OBJ->vx_hi[*slot], 0);
    }
}

static bool fall_and_land(uint8_t slot, uint8_t y, uint16_t ret)
{
    bool landed;

    jsr_push(ret);
    landed = MoveFallLand0F6D(slot, y);
    jsr_pop();
    return landed;
}

/* The leap off to the left, or by the facing (StepListThenStartPieceAndWalk from +$14). */
static void walk_off(uint8_t slot)
{
    WR8(OBJ->state[slot], 0x03);
    WR8(OBJ->work_d[slot], 0x00);
    restart_number_list(slot, 0xBC91);
    WR8(OBJ->vx_lo[slot], 0x60);
    WR8(OBJ->vx_hi[slot], 0xFF);
    if (RD8(OBJ->facing_left[slot]) != 0) {
        (void)NegateVelocityX(slot);                    /* a tail jump */
    }
}

/* FaceHopStateTen0F6C from its Y speed on (+$0B). */
static void hop_state_ten(uint8_t slot)
{
    WR8(OBJ->vy_lo[slot], 0x80);
    WR8(OBJ->vy_hi[slot], 0xFD);
    jsr_push(0xBF88);
    SpeedByDistance0F6C(slot);
    jsr_pop();
    WR8(OBJ->work_d[slot], 0x0E);
    restart_number_list(slot, 0xBF90);
    WR8(OBJ->state[slot], 0x0A);
}

/* AttackRounds0F6D from $C08F: sound $D4, a leap by the facing, list 2 and substate on. y reaches the sound. */
static void attack_from_sound(uint8_t slot, uint8_t y)
{
    sound(0xD4, slot, y, 0xC094);
    WR8(OBJ->vy_hi[slot], 0xFC);
    move_y(slot, 0xC09C);
    WR8(OBJ->vx_lo[slot], 0x40);
    WR8(OBJ->vx_hi[slot], 0xFD);
    if (RD8(OBJ->facing_left[slot]) != 0) {
        negate_x(slot, 0xC0AE);
    }
    WR8(OBJ->vy_lo[slot], 0x00);
    WR8(OBJ->vy_hi[slot], 0xFE);
    WR8(OBJ->work_d[slot], 0x02);
    restart_number_list(slot, 0xC0C0);
    INC8(OBJ->substate[slot]);
}

/* Hearts less a cost in BCD, as the decimal subtract with no borrow in gives it. */
static uint8_t bcd_less(uint8_t hearts, uint8_t cost)
{
    uint8_t low = (uint8_t)((hearts & 0x0F) - (cost & 0x0F));
    uint8_t high = (uint8_t)((hearts >> 4) - (cost >> 4) - ((low >> 4) & 1));
    uint8_t left = (uint8_t)((high << 4) | (low & 0x0F));

    if (low & 0x10) {
        left = (uint8_t)(left - 0x06);
    }
    if (high & 0x10) {
        left = (uint8_t)(left - 0x60);
    }
    return left;
}

/*
 * @routine 0F6D:316 StepSideOffsetProbe0F6D
 * @run 71:C316
 * @stop C324
 * WHAT IT DOES: The side probe of the second offset pairs, by the direction of the X speed.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: C at a wall; X and Y as the tile read leaves them.
 */
bool StepSideOffsetProbe0F6D(uint8_t *slot, uint8_t *y)
{
    uint8_t speed;

    speed = RD8(OBJ->vx_hi[*slot]);
    *y = (speed & 0x80) != 0 ? 0x06 : 0x04;             /* by the way the object moves */
    return probe_side(slot, y);                         /* into ProbeTileSideBit1+9 */
}

void abi_StepSideOffsetProbe0F6D(void)
{
    uint8_t slot = cpu.x, y;
    bool wall = StepSideOffsetProbe0F6D(&slot, &y);

    abi_flag(P_C, wall);
    cpu.x = slot;
    cpu.y = y;
}

/*
 * @routine 0F6B:64B RiseOrCircle0F6B
 * @run 70:B64B
 * @stop B698
 * WHAT IT DOES: Rises circling to Y $98 shedding pieces; then lists and substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void RiseOrCircle0F6B(uint8_t slot)
{
    uint8_t value;
    Sum low, high;

    if (RD8(OBJ->y_lo[slot]) >= 0x98) {
        WR8(OBJ->work_g[0x50], 0x01);
        WR8(OBJ->work_e[slot], 0);
        jsr_push(0xB65D);
        (void)StepListByNumberTable(slot, 0);           /* the entry Y is not read */
        jsr_pop();
        INC8(OBJ->substate[slot]);
        return;
    }
    WR8(ZP->temp00, 0x00);
    WR8(ZP->temp01, 0x01);
    scale_by(ScaleByCosine, RD8(OBJ->work_f[slot]), 0xB66F);
    value = rd8(zProduct2);
    WR8(OBJ->vx_hi[slot], value);
    value = rd8(zProduct1);
    WR8(OBJ->vx_lo[slot], value);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0x80);
    value = RD8(OBJ->work_g[slot]);
    low = add_bytes(value, 0x80, false);
    WR8(OBJ->work_g[slot], low.value);
    value = RD8(OBJ->work_f[slot]);
    high = add_bytes(value, 0x02, low.carry);
    WR8(OBJ->work_f[slot], high.value);
    move_x(slot, 0xB695);
    move_y(slot, 0xB698);
    (void)ListThenScatter0F6B(slot);                    /* it falls into it */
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void StandByFrame3_0F6C(uint8_t slot)
{
    WR8(OBJ->work_f[slot], 0x08);
    WR8(OBJ->state[slot], 0x06);
    WR8(OBJ->frame[slot], 0x03);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void BrakeOrThrow0F6C(uint8_t slot)
{
    uint8_t to, hearts;

    if ((rd8(BiosJoyTrigger) & 0xEF) != 0) {
        if (DEC8(OBJ->work_f[slot]) != 0) {
            return;
        }
        WR8(OBJ->work_e[0], 0x01);
        WR8(OBJ->work_d[0], 0x0D);
        restart_number_list(slot, 0xBDDF);
        WR8(OBJ->state[slot], 0x07);
        WR8(OBJ->vx_lo[slot], 0x80);
        WR8(OBJ->vx_hi[slot], 0x01);
        if (RD8(OBJ->facing_left[slot]) != 0) {
            (void)NegateVelocityX(slot);                /* a tail jump */
        }
        return;
    }
    WR8(OBJ->work_e[0], 0x40);
    WR8(OBJ->work_f[0], 0x10);
    if ((RD8(ZP->wave_counter) & 0x0F) != 0) {
        return;
    }
    if (rd8(zField94) == 0) {
        return;
    }
    if (!find_slot(FindFreeSlotFrom20, &to, 0xBE0C)) {
        return;
    }
    sound(0x0E, slot, to, 0xBE13);
    start_at_place(0xAF, slot, to, 0xBE18);
    hearts = rd8(zField94);
    wr8(zField94, bcd_less(hearts, 0x01));              /* SED, SEC, SBC, CLD */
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FollowPlayer0F6C(uint8_t slot)
{
    uint8_t y, place, mine;
    bool ahead, wall;

    if (rd8(zPlayerHealth) == 0 || (RD8(OBJ->y_lo[0]) == 0x9A && RD8(OBJ->state[0]) == 0)) {
        WR8(OBJ->work_e[0], 0x01);
        WR8(OBJ->hitbox_on[slot], 0x02);
        jsr_push(0xBE82);
        (void)ToggleFacing(slot);
        jsr_pop();
        walk_off(slot);
        return;
    }
    (void)number_list(slot, 0, 0xBE88);
    WR8(OBJ->work_e[0], 0x40);
    WR8(OBJ->work_f[0], 0x10);
    if (RD8(OBJ->facing_left[0]) == 0) {
        place = (uint8_t)(RD8(OBJ->x_lo[0]) + 0x08);
        mine = RD8(OBJ->x_lo[slot]);
        if (place == mine) {
            if (RD8(OBJ->state[0]) != 0) {
                return;
            }
            WR8(OBJ->facing_left[slot], 0);
            StandByFrame3_0F6C(slot);
            return;
        }
        ahead = place >= mine;
    } else {
        place = (uint8_t)(RD8(OBJ->x_lo[0]) + 0xF8);
        mine = RD8(OBJ->x_lo[slot]);
        if (place == mine) {
            if (RD8(OBJ->state[0]) != 0) {
                return;
            }
            WR8(OBJ->facing_left[slot], 0x01);
            StandByFrame3_0F6C(slot);
            return;
        }
        ahead = place >= mine;
    }
    if (ahead) {
        WR8(OBJ->facing_left[slot], 0x01);
        y = 0x00;
        jsr_push(0xBEAE);
        wall = probe_side(&slot, &y);
        jsr_pop();
        if (!wall) {
            INC8(OBJ->x_lo[slot]);
            return;
        }
    } else {
        WR8(OBJ->facing_left[slot], 0);
        y = 0x02;
        jsr_push(0xBEC9);
        wall = probe_side(&slot, &y);
        jsr_pop();
        if (!wall) {
            DEC8(OBJ->x_lo[slot]);
            return;
        }
    }
    if (RD8(OBJ->state[0]) == 0) {
        mine = RD8(OBJ->facing_left[0]);
        WR8(OBJ->facing_left[0], (uint8_t)((mine ^ 0x01) & 0x01));
    }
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FallThenHop0F6C(uint8_t slot)
{
    uint8_t y, health;

    y = number_list(slot, 0, 0xBF4B);
    stop_at_side(&slot, &y, 0xBF4E);
    if (!fall_and_land(slot, y, 0xBF59)) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0x32);
    WR8(OBJ->work_c[slot], 0x02);
    health = RD8(OBJ->health[0x10]);
    WR8(OBJ->health[slot], health);
    WR8(OBJ->work_b[slot], 0x0C);
    FaceHopStateTen0F6C(slot);                          /* it falls into it */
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LandThenChooseHop0F6C(uint8_t slot)
{
    uint8_t y, speed;

    y = number_list(slot, 0, 0xBFCD);
    stop_at_side(&slot, &y, 0xBFD0);
    if (!fall_and_land(slot, y, 0xBFDB)) {
        return;
    }
    if (distance_x(slot, 0xBFE0).distance >= 0x58) {
        speed = RD8(OBJ->vx_hi[slot]);
        speed |= RD8(OBJ->vx_hi[slot]);                 /* the high byte twice, as the code has it */
        if (speed == 0) {
            LeapBack0F6C(slot);
            return;
        }
        INC8(OBJ->substate[slot]);
        if (RD8(OBJ->substate[slot]) < 0x03) {
            hop_state_ten(slot);                        /* a branch into FaceHopStateTen0F6C */
            return;
        }
        if (distance_x(slot, 0xBFF9).distance >= 0x68) {
            LeapBack0F6C(slot);
            return;
        }
    }
    FaceCallStateTwelve0F6C(slot);                      /* it falls into it */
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LeapBack0F6C(uint8_t slot)
{
    uint8_t side;

    side = (uint8_t)(side_of_player(slot, 0xC019) & 0x01);
    WR8(OBJ->facing_left[slot], side);
    WR8(OBJ->vx_lo[slot], 0xD0);
    WR8(OBJ->vx_hi[slot], 0xFD);
    if (RD8(OBJ->facing_left[slot]) != 0) {
        negate_x(slot, 0xC030);
    }
    WR8(OBJ->vy_lo[slot], 0x80);
    WR8(OBJ->vy_hi[slot], 0xFA);
    WR8(OBJ->work_d[slot], 0x03);
    restart_number_list(slot, 0xC042);
    WR8(OBJ->state[slot], 0x0B);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void HopInTwo0F6D(uint8_t slot)
{
    FrameStep step;
    uint8_t y;

    if (RD8(OBJ->substate[slot]) == 0) {
        y = number_list(slot, 0, 0xC054);
        stop_at_side(&slot, &y, 0xC057);
        if (!fall_and_land(slot, y, 0xC062)) {
            return;
        }
        WR8(OBJ->work_d[slot], 0x0F);
        restart_number_list(slot, 0xC06C);
        INC8(OBJ->substate[slot]);
        return;
    }
    (void)number_list(slot, &step, 0xC073);
    if (step != FRAME_LIST_ENDED) {
        return;
    }
    if (distance_x(slot, 0xC078).distance >= 0x50) {
        FaceHopStateTen0F6C(slot);
        return;
    }
    y = face_call_shim(slot, 0xC082);
    attack_from_sound(slot, y);                         /* a branch into AttackRounds0F6D */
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
 * Entry: X object, Y (it reaches a sound). Exit: no caller reads a register after it.
 */
void AttackRounds0F6D(uint8_t slot, uint8_t y)
{
    FrameStep step;
    uint8_t substate, index, speed;
    Sum low, high;

    substate = RD8(OBJ->substate[slot]);
    if (substate == 0) {
        y = number_list(slot, &step, 0xC08D);
        if (step != FRAME_LIST_ENDED) {
            return;
        }
        attack_from_sound(slot, y);
        return;
    }
    if (substate == 1) {
        if (RD8(OBJ->anim_timer[slot]) == 0x01 && RD8(OBJ->anim_step[slot]) == 0x05) {
            sound(0x07, slot, y, 0xC0DA);
        }
        y = number_list(slot, 0, 0xC0DD);
        stop_at_side(&slot, &y, 0xC0E0);
        if (!fall_and_land(slot, y, 0xC0EB)) {
            return;
        }
        WR8(OBJ->work_d[slot], 0x08);
        restart_number_list(slot, 0xC0F5);
        WR8(OBJ->vx_lo[slot], 0x80);
        WR8(OBJ->vx_hi[slot], 0xFE);
        if (RD8(OBJ->facing_left[slot]) != 0) {
            negate_x(slot, 0xC107);
        }
        INC8(OBJ->substate[slot]);
        return;
    }
    y = number_list(slot, &step, 0xC10E);
    if (step != FRAME_LIST_ENDED) {
        move_x(slot, 0xC113);
        stop_at_side(&slot, &y, 0xC116);
        speed = RD8(OBJ->vx_lo[slot]);
        speed |= RD8(OBJ->vx_hi[slot]);
        if (speed == 0) {
            return;
        }
        speed = RD8(OBJ->vx_hi[slot]);
        WR8(ZP->temp00, speed);
        index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
        speed = table_byte(ATTACK_DRAG, index);
        low = add_bytes(speed, RD8(OBJ->vx_lo[slot]), false);
        WR8(OBJ->vx_lo[slot], low.value);
        speed = table_byte(ATTACK_DRAG + 1, index);
        high = add_bytes(speed, RD8(OBJ->vx_hi[slot]), low.carry);
        WR8(OBJ->vx_hi[slot], high.value);
        if (((high.value ^ RD8(ZP->temp00)) & 0x80) != 0) {
            WR8(OBJ->vx_hi[slot], 0);
            WR8(OBJ->vx_lo[slot], 0);
        }
        return;
    }
    if (distance_x(slot, 0xC153).distance >= 0x50) {
        FaceHopStateTen0F6C(slot);
        return;
    }
    y = face_call_shim(slot, 0xC15D);
    attack_from_sound(slot, y);
}

void abi_AttackRounds0F6D(void)
{
    AttackRounds0F6D(cpu.x, cpu.y);
}
