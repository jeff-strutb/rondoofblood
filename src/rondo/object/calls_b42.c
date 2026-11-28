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
#include "calls_b42.h"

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
#include "leaf_b3.h"
#include "calls_b.h"
#include "calls_b3.h"
#include "calls_b15.h"
#include "common_objects.h"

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

/* A 16-bit step of the word in the columns hi:lo, lo first. */
static void word16_(uint8_t slot, uint16_t lo_col, uint16_t hi_col, uint8_t lo, uint8_t hi, bool carry)
{
    lda(RD8_IDX(lo_col, slot));
    add_a(lo, carry);
    WR8_IDX(lo_col, slot, cpu.a);
    lda(RD8_IDX(hi_col, slot));
    add_a(hi, (cpu.p & P_C) != 0);
    WR8_IDX(hi_col, slot, cpu.a);
}

/* Slot 0 (the player) is moved once by the object's OBJ_WORK_O-P, X and Y swapped around the call. */
static void carry_player_(uint8_t slot, uint16_t ret_place, uint16_t ret_move)
{
    ldy(0x00);
    jsr_push(ret_place);
    copy_place_exit_shim(CopyObjectPlace(cpu.x, cpu.y));
    jsr_pop();
    lda(RD8(OBJ->work_o[slot]));
    WR8(OBJ->vx_hi[0], cpu.a);
    lda(RD8(OBJ->work_p[slot]));
    WR8(OBJ->vy_hi[0], cpu.a);
    sxy_();
    move(cpu.x, ret_move);
    sxy_();
}

/* The player's offset from the object kept in OBJ_WORK_O-P, and OBJ_WORK_N set. */
static void grab_offset_(uint8_t slot)
{
    lda(RD8(OBJ->x_lo[0]));
    add_a((uint8_t)~RD8(OBJ->x_lo[slot]), true);
    WR8(OBJ->work_o[slot], cpu.a);
    lda(RD8(OBJ->y_lo[0]));
    add_a((uint8_t)~RD8(OBJ->y_lo[slot]), true);
    WR8(OBJ->work_p[slot], cpu.a);
    lda(0x01);
    WR8(OBJ->work_n[slot], cpu.a);
}

/* The sign of A (non-zero) by ROL twice and AND 1, then the byte of `column` stepped by the table's entry for it. */
static void step_to_zero_(uint8_t slot, uint16_t column, uint16_t table)
{
    rol_a();
    rol_a();
    lda((uint8_t)(cpu.a & 0x01));
    cpu.y = cpu.a;
    lda(RD8_IDX(column, slot));
    add_a(rd8((uint16_t)(table + cpu.y)), false);
    WR8_IDX(column, slot, cpu.a);
}

/* The player is thrown off with the speed of the piece in slot $16 and up, and its state restarted. */
static void throw_player_(void)
{
    lda(RD8(OBJ->vx_hi[0x16]));
    WR8(OBJ->vx_hi[0], cpu.a);
    lda(RD8(OBJ->vx_lo[0x16]));
    WR8(OBJ->vx_lo[0], cpu.a);
    lda(0xFF);
    WR8(OBJ->vy_hi[0], cpu.a);
    WR8(OBJ->vy_lo[0], 0);
    lda(0x02);
    WR8(OBJ->work_e[0], cpu.a);
    WR8(OBJ->work_f[0], 0);
}

/*
 * @routine 16CC:297 FollowSlot16ThenHold16CC
 * @run 70:BA97
 * @stop BAC2
 * WHAT IT DOES: Cleared without slot $16's kind $23; else placed beside it, then HoldPlayer16CC.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FollowSlot16ThenHold16CC(uint8_t slot)
{
    lda(RD8(OBJ->kind[0x16]));
    cmp(cpu.a, 0x23);
    if (cpu.a != 0x23) {
        ClearObject(slot);
        return;
    }
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record(slot, 0xBAA9);
        lda(0x23);
        WR8(OBJ->vy_hi[slot], cpu.a);
        return;
    }
    ldy(0x16);
    jsr_push(0xBAB4);
    copy_place_exit_shim(CopyObjectPlaceBack(cpu.y, slot));
    jsr_pop();
    cpu.a = cpu.x;
    add_a((uint8_t)~0x17, true);
    cpu.y = cpu.a;
    lda(rd8((uint16_t)(0xBB69 + cpu.y)));
    WR8(OBJ->vx_hi[slot], cpu.a);
    move(slot, 0xBAC2);
    HoldPlayer16CC(slot);
}

void abi_FollowSlot16ThenHold16CC(void)
{
    FollowSlot16ThenHold16CC(cpu.x);
}

/*
 * @routine 16CC:2C2 HoldPlayer16CC
 * @run 70:BAC2
 * @stop BB69
 * WHAT IT DOES: A weak hit takes hold of the player; held on screen it draws him to itself and moves him with its speed.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HoldPlayer16CC(uint8_t slot)
{
    lda(rd8(zGameSubMode));
    cmp(cpu.a, 0x04);
    if (cpu.a == 0x04) {
        return;
    }
    lda(RD8(OBJ->work_n[slot]));
    if (cpu.a == 0) {
        lda(0x02);
        WR8(OBJ->hitbox_on[slot], cpu.a);
        lda(RD8(OBJ->hit_taken[slot]));
        if (cpu.a == 0) {
            return;
        }
        cmp(cpu.a, 0x05);
        if (cpu.a >= 0x05) {
            return;
        }
        grab_offset_(slot);
        return;
    }
    lda(RD8(OBJ->y_lo[slot]));
    cmp(cpu.a, 0x20);
    if (cpu.a >= 0x20) {
        lda(RD8(OBJ->x_lo[slot]));
        cmp(cpu.a, 0x30);
        if (cpu.a >= 0x30) {
            cmp(cpu.a, 0xD0);
            if (cpu.a < 0xD0) {
                carry_player_(slot, 0xBB0C, 0xBB1C);
                lda(RD8(OBJ->work_o[slot]));
                if (cpu.a != 0) {
                    step_to_zero_(slot, COL(OBJ->work_o), 0xBB6B);
                }
                lda(RD8(OBJ->work_p[slot]));
                if (cpu.a != 0) {
                    step_to_zero_(slot, COL(OBJ->work_p), 0xBB6B);
                }
                throw_player_();
                return;
            }
        }
    }
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->work_n[slot], 0);
}

void abi_HoldPlayer16CC(void)
{
    HoldPlayer16CC(cpu.x);
}

/*
 * @routine 16CB:453 TimeThenHome16CB
 * @run 70:B453
 * @stop B46F
 * WHAT IT DOES: Faces the player; counts OBJ_WORK_K down into HomeOnPoint16CB, and at 0 reloads it and steps the state.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void TimeThenHome16CB(uint8_t slot)
{
    jsr_push(0xB456);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    lda((uint8_t)(cpu.a & 0x01));
    WR8(OBJ->facing_left[slot], cpu.a);
    lda(RD8(OBJ->work_k[slot]));
    if (cpu.a == 0) {
        lda(0xE0);
        WR8(OBJ->work_k[slot], cpu.a);
        abi_nz(INC8(OBJ->state[slot]));
        WR8(OBJ->substate[slot], 0);
        return;
    }
    abi_nz(DEC8(OBJ->work_k[slot]));
    HomeOnPoint16CB(slot);
}

void abi_TimeThenHome16CB(void)
{
    TimeThenHome16CB(cpu.x);
}

/*
 * @routine 16CB:46F HomeOnPoint16CB
 * @run 70:B46F
 * @stop B510
 * WHAT IT DOES: Flies on its heading turning to one of the points, speeding up on target and slowing off it.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HomeOnPoint16CB(uint8_t slot)
{
    step_list(slot, 0xB530, true, 0xB47A);
    lda(RD8(OBJ->work_g[slot]));
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_f[slot]));
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    velocity_from_a(slot, 0xB48A);
    move(slot, 0xB48D);
    lda(RD8(OBJ->work_h[slot]));
    asl_();
    asl_();
    tay_();
    lda(rd8((uint16_t)(0xB510 + cpu.y)));
    WR8(ZP->temp08, cpu.a);
    lda(rd8((uint16_t)(0xB511 + cpu.y)));
    WR8(ZP->temp09, cpu.a);
    lda(rd8((uint16_t)(0xB512 + cpu.y)));
    WR8(ZP->temp0a, cpu.a);
    lda(rd8((uint16_t)(0xB513 + cpu.y)));
    WR8(ZP->temp0b, cpu.a);
    angle_(AngleToPoint, slot, 0xB4AA);
    WR8(ZP->temp02, cpu.a);
    lda(0x02);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    WR8(ZP->temp01, cpu.a);
    turn_(0xB4B8);
    lda((uint8_t)(cpu.a & 0xFE));
    WR8(OBJ->work_e[slot], cpu.a);
    add_a((uint8_t)~RD8(ZP->temp02), true);
    add_a(0x04, false);
    cmp(cpu.a, 0x08);
    if (cpu.a < 0x08) {
        lda(RD8(OBJ->work_f[slot]));
        cmp(cpu.a, 0x01);
        if (cpu.a >= 0x01) {
            lda(RD8(OBJ->work_g[slot]));
            cmp(cpu.a, 0xC0);
            if (cpu.a >= 0xC0) {
                put_(COL(OBJ->work_f), slot, 0x01);
                put_(COL(OBJ->work_g), slot, 0xC0);
                return;
            }
        }
        word16_(slot, COL(OBJ->work_g), COL(OBJ->work_f), 0x10, 0x00, false);
        return;
    }
    lda(RD8(OBJ->work_f[slot]));
    if (cpu.a == 0) {
        lda(RD8(OBJ->work_g[slot]));
        cmp(cpu.a, 0x80);
        if (cpu.a < 0x80) {
            return;
        }
    }
    word16_(slot, COL(OBJ->work_g), COL(OBJ->work_f), (uint8_t)~0x10, (uint8_t)~0x00, true);
}

void abi_HomeOnPoint16CB(void)
{
    HomeOnPoint16CB(cpu.x);
}

/*
 * @routine 0E0C:235 HomeAboveSlot16_0E0C
 * @run 70:BA35
 * @stop BAE0
 * WHAT IT DOES: Homes on the point 24 above slot $10; cleared on reaching it or after OBJ_WORK_E frames.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HomeAboveSlot16_0E0C(uint8_t slot)
{
    step_list(slot, 0xB9FA, true, 0xBA40);
    lda(RD8(OBJ->vx_hi[slot]));
    rol_a();
    rol_a();
    lda((uint8_t)(cpu.a & 0x01));
    lda((uint8_t)(cpu.a ^ 0x01));
    WR8(OBJ->facing_left[slot], cpu.a);
    lda(0xC0);
    WR8(ZP->temp00, cpu.a);
    lda(0x01);
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    velocity_from_a(slot, 0xBA5A);
    move(slot, 0xBA5D);
    lda(RD8(OBJ->x_lo[0x10]));
    WR8(ZP->temp08, cpu.a);
    lda(RD8(OBJ->x_hi[0x10]));
    WR8(ZP->temp09, cpu.a);
    lda(RD8(OBJ->y_lo[0x10]));
    add_a((uint8_t)~0x18, true);
    WR8(ZP->temp0a, cpu.a);
    lda(RD8(OBJ->y_hi[0x10]));
    add_a((uint8_t)~0x00, (cpu.p & P_C) != 0);
    WR8(ZP->temp0b, cpu.a);
    angle_(AngleToPoint, slot, 0xBA79);
    WR8(ZP->temp02, cpu.a);
    lda(0x04);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    WR8(ZP->temp01, cpu.a);
    turn_(0xBA87);
    lda((uint8_t)(cpu.a & 0xFC));
    WR8(OBJ->work_d[slot], cpu.a);
    abi_nz(DEC8(OBJ->work_e[slot]));
    if ((cpu.p & P_Z) != 0) {
        ClearObject(slot);
        return;
    }
    lda(RD8(OBJ->x_lo[slot]));
    add_a((uint8_t)~RD8(OBJ->x_lo[0x10]), true);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->x_hi[slot]));
    add_a((uint8_t)~RD8(OBJ->x_hi[0x10]), (cpu.p & P_C) != 0);
    WR8(ZP->temp01, cpu.a);
    lda(RD8(ZP->temp00));
    add_a(0x04, false);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(ZP->temp01));
    add_a(0x00, (cpu.p & P_C) != 0);
    if (cpu.a != 0) {
        return;
    }
    lda(RD8(ZP->temp00));
    cmp(cpu.a, 0x08);
    if (cpu.a >= 0x08) {
        return;
    }
    lda(RD8(OBJ->y_lo[slot]));
    add_a((uint8_t)~RD8(OBJ->y_lo[0x10]), true);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->y_hi[slot]));
    add_a((uint8_t)~RD8(OBJ->y_hi[0x10]), (cpu.p & P_C) != 0);
    WR8(ZP->temp01, cpu.a);
    lda(RD8(ZP->temp00));
    add_a(0x1C, false);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(ZP->temp01));
    add_a(0x00, (cpu.p & P_C) != 0);
    if (cpu.a != 0) {
        return;
    }
    lda(RD8(ZP->temp00));
    cmp(cpu.a, 0x08);
    if (cpu.a >= 0x08) {
        return;
    }
    jsr_push(0xBADF);
    ClearObject(slot);
    jsr_pop();
}

void abi_HomeAboveSlot16_0E0C(void)
{
    HomeAboveSlot16_0E0C(cpu.x);
}

/*
 * @routine 10CD:3F5 LoadAboveByWork10CD
 * @run 71:C3F5
 * @stop C439
 * WHAT IT DOES: Loads above the player's place offset by OBJ_WORK_G, with its list and turning rate, then AnimateByWorkF10CD.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadAboveByWork10CD(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        FlutterUpUntilOff10CD(slot);
        return;
    }
    load_record(slot, 0xC3FD);
    lda(RD8(OBJ->work_g[slot]));
    lda((uint8_t)(cpu.a & 0x07));
    tay_();
    from_(COL(OBJ->work_f), slot, 0xC4C5);
    put_(COL(OBJ->y_lo), slot, 0xDC);
    WR8(OBJ->y_hi[slot], 0);
    lda(RD8(OBJ->x_lo[0]));
    WR8(OBJ->x_lo[slot], cpu.a);
    lda(cpu.y);
    asl_();
    tay_();
    lda(rd8((uint16_t)(0xC4D3 + cpu.y)));
    add_a(RD8(OBJ->x_lo[slot]), false);
    WR8(OBJ->x_lo[slot], cpu.a);
    lda(rd8((uint16_t)(0xC4D4 + cpu.y)));
    add_a(RD8(OBJ->x_hi[slot]), (cpu.p & P_C) != 0);
    WR8(OBJ->x_hi[slot], cpu.a);
    from_(COL(OBJ->work_i), slot, 0xC4E3);
    from_(COL(OBJ->work_j), slot, 0xC4E4);
    AnimateByWorkF10CD(slot);
}

void abi_LoadAboveByWork10CD(void)
{
    LoadAboveByWork10CD(cpu.x);
}

/*
 * @routine 10CD:451 FlutterUpUntilOff10CD
 * @run 71:C451
 * @stop C4C1
 * WHAT IT DOES: Rises with a sideways sway; cleared above the band, off its sides or above the screen.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FlutterUpUntilOff10CD(uint8_t slot)
{
    lda(RD8(OBJ->y_hi[slot]));
    if ((cpu.p & P_N) != 0) {
        ClearObject(slot);
        return;
    }
    lda(RD8(OBJ->y_lo[slot]));
    cmp(cpu.a, 0x68);
    if (cpu.a < 0x68) {
        ClearObject(slot);
        return;
    }
    lda(RD8(OBJ->x_hi[slot]));
    if (cpu.a != 0) {
        lda(RD8(OBJ->x_lo[slot]));
        cmp(cpu.a, 0xD0);
        if (cpu.a < 0xD0) {
            cmp(cpu.a, 0x30);
            if (cpu.a >= 0x30) {
                ClearObject(slot);
                return;
            }
        }
    }
    sub_(AnimateByWorkF10CD, slot, 0xC473);
    put_(COL(OBJ->vx_lo), slot, 0xC0);
    put_(COL(OBJ->vx_hi), slot, 0xFE);
    lda(RD8(OBJ->facing_left[slot]));
    if (cpu.a != 0) {
        mirror_x_(slot, 0xC485);
    }
    jsr_push(0xC488);
    axis_move_exit_shim(ApplyVelocityX(slot));
    jsr_pop();
    lda(0x20);
    WR8(ZP->temp00, cpu.a);
    lda(0x00);
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    jsr_push(0xC496);
    scale_exit_shim(ScaleBySine(cpu.a));
    jsr_pop();
    lda(rd8(zProduct2));
    WR8(OBJ->vx_hi[slot], cpu.a);
    lda(rd8(zProduct1));
    WR8(OBJ->vx_lo[slot], cpu.a);
    put_(COL(OBJ->vy_hi), slot, 0xFE);
    put_(COL(OBJ->vy_lo), slot, 0x40);
    move(slot, 0xC4AD);
    lda(RD8(OBJ->work_e[slot]));
    add_a(RD8(OBJ->work_i[slot]), false);
    WR8(OBJ->work_e[slot], cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    add_a(RD8(OBJ->work_j[slot]), (cpu.p & P_C) != 0);
    WR8(OBJ->work_d[slot], cpu.a);
}

void abi_FlutterUpUntilOff10CD(void)
{
    FlutterUpUntilOff10CD(cpu.x);
}

/*
 * @routine 13FC:308 TimeThenOrbit13FC
 * @run 70:BB08
 * @stop BB23
 * WHAT IT DOES: Picks a new point at random as its time runs out, then HomeAroundSlot16_13FC.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void TimeThenOrbit13FC(uint8_t slot)
{
    lda(RD8(OBJ->work_j[slot]));
    if (cpu.a == 0) {
        random_a(0xBB10);
        lda((uint8_t)(cpu.a & 0x3F));
        add_a(0x50, false);
        WR8(OBJ->work_j[slot], cpu.a);
        random_a(0xBB1B);
        lda((uint8_t)(cpu.a & 0x07));
        WR8(OBJ->work_g[slot], cpu.a);
    }
    abi_nz(DEC8(OBJ->work_j[slot]));
    HomeAroundSlot16_13FC(slot);
}

void abi_TimeThenOrbit13FC(void)
{
    TimeThenOrbit13FC(cpu.x);
}

/*
 * @routine 13FC:323 HomeAroundSlot16_13FC
 * @run 70:BB23
 * @stop BBBB
 * WHAT IT DOES: Flies turning toward a point about slot $10, speeding up to the shared limit on target.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HomeAroundSlot16_13FC(uint8_t slot)
{
    lda(RD8(OBJ->work_f[slot]));
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    velocity_from_a(slot, 0xBB33);
    move(slot, 0xBB36);
    lda(RD8(OBJ->work_g[slot]));
    asl_();
    asl_();
    tay_();
    lda(RD8(OBJ->x_lo[0x10]));
    add_a(rd8((uint16_t)(0xBBBB + cpu.y)), false);
    WR8(ZP->temp08, cpu.a);
    lda(RD8(OBJ->x_hi[0x10]));
    add_a(rd8((uint16_t)(0xBBBC + cpu.y)), (cpu.p & P_C) != 0);
    WR8(ZP->temp09, cpu.a);
    lda(RD8(OBJ->y_lo[0x10]));
    add_a(rd8((uint16_t)(0xBBBD + cpu.y)), false);
    WR8(ZP->temp0a, cpu.a);
    lda(RD8(OBJ->y_hi[0x10]));
    add_a(rd8((uint16_t)(0xBBBE + cpu.y)), (cpu.p & P_C) != 0);
    WR8(ZP->temp0b, cpu.a);
    angle_(AngleToPoint, slot, 0xBB61);
    WR8(ZP->temp02, cpu.a);
    lda(0x04);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    WR8(ZP->temp01, cpu.a);
    turn_(0xBB6F);
    lda((uint8_t)(cpu.a & 0xFC));
    WR8(OBJ->work_d[slot], cpu.a);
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

void abi_HomeAroundSlot16_13FC(void)
{
    HomeAroundSlot16_13FC(cpu.x);
}
