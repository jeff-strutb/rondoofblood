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
#include "calls_lift_c.h"
#include "calls_b15.h"

enum {
    FOLLOW_OWNER = 0x16, FOLLOW_OWNER_KIND = 0x23, FOLLOW_SIDES = 0xBB69, FOLLOW_FIRST_SLOT = 0x17,
    HOLD_STEPS = 0xBB6B, HOLD_VX_OF = 0x16,
    POINT_LIST = 0xB530, POINTS = 0xB510,
    ABOVE_LIST = 0xB9FA,
    ABOVE_LISTS = 0xC4C5, ABOVE_OFFSETS = 0xC4D3, ABOVE_RATES = 0xC4E3,
    FLUTTER_FLOOR = 0x68,
    ORBIT_OFFSETS = 0xBBBB, PIECE = 0x10
};

/* The velocity of an angle at the speed whose bytes are given, and the move. */
static void fly(uint8_t slot, uint8_t angle_value, uint16_t ret_velocity, uint16_t ret_move)
{
    velocity_from(angle_value, slot, ret_velocity);
    move(slot, ret_move);
}

static uint8_t angle_to_point(uint8_t slot, uint16_t ret)
{
    AngleExit aim;

    jsr_push(ret);
    aim = AngleToPoint(slot);
    jsr_pop();
    return aim.a;
}

/* The heading turned by rate toward the point just aimed at (zTemp02). */
static uint8_t turn_by(uint8_t heading, uint8_t aim, uint8_t rate, uint16_t ret)
{
    WR8(ZP->temp02, aim);
    WR8(ZP->temp00, rate);
    WR8(ZP->temp01, heading);
    return turn_toward(ret);
}

/* A speed of two bytes up or down by $10. */
#define SPEED_STEP(low_column, high_column, op, carry_in)                    \
    do {                                                                     \
        Sum low_, high_;                                                     \
        low_ = op(RD8(low_column), 0x10, carry_in);                          \
        WR8(low_column, low_.value);                                         \
        high_ = op(RD8(high_column), 0x00, low_.carry);                      \
        WR8(high_column, high_.value);                                       \
    } while (0)

/* The player's offset from the object, which the object keeps while it holds them. */
static void keep_offset(uint8_t slot)
{
    uint8_t player, mine;

    player = RD8(OBJ->x_lo[0]);
    mine = RD8(OBJ->x_lo[slot]);
    WR8(OBJ->work_o[slot], (uint8_t)(player - mine));
    player = RD8(OBJ->y_lo[0]);
    mine = RD8(OBJ->y_lo[slot]);
    WR8(OBJ->work_p[slot], (uint8_t)(player - mine));
    WR8(OBJ->work_n[slot], 0x01);
}

/* The player placed at the object, then moved by the offset kept. */
static void carry_player(uint8_t slot)
{
    uint8_t value;

    jsr_push(0xBB0C);
    (void)CopyObjectPlace(slot, 0);
    jsr_pop();
    value = RD8(OBJ->work_o[slot]);
    WR8(OBJ->vx_hi[0], value);
    value = RD8(OBJ->work_p[slot]);
    WR8(OBJ->vy_hi[0], value);
    move(0, 0xBB1C);                                         /* X and Y swapped around it */
}

/*
 * @routine 16CC:297 FollowSlot16ThenHold16CC
 * @run 70:BA97
 * @stop BAC2
 * WHAT IT DOES: Cleared without slot $16's kind $23; else placed beside it, then HoldPlayer16CC.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FollowSlot16ThenHold16CC(uint8_t slot)
{
    uint8_t value;

    if (RD8(OBJ->kind[FOLLOW_OWNER]) != FOLLOW_OWNER_KIND) {
        ClearObject(slot);
        return;
    }
    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xBAA9);
        WR8(OBJ->vy_hi[slot], 0x23);
        return;
    }
    jsr_push(0xBAB4);
    (void)CopyObjectPlaceBack(FOLLOW_OWNER, slot);
    jsr_pop();
    value = table_byte(FOLLOW_SIDES, (uint8_t)(slot - FOLLOW_FIRST_SLOT));
    WR8(OBJ->vx_hi[slot], value);
    move(slot, 0xBAC2);
    HoldPlayer16CC(slot);                                    /* falls into it */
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void HoldPlayer16CC(uint8_t slot)
{
    uint8_t hit, place, value, step;

    if (rd8(zGameSubMode) == 0x04) {
        return;
    }
    if (RD8(OBJ->work_n[slot]) == 0) {
        WR8(OBJ->hitbox_on[slot], 0x02);
        hit = RD8(OBJ->hit_taken[slot]);
        if (hit != 0 && hit < 0x05) {
            keep_offset(slot);
        }
        return;
    }
    if (RD8(OBJ->y_lo[slot]) >= 0x20) {
        place = RD8(OBJ->x_lo[slot]);
        if (place >= 0x30 && place < 0xD0) {
            carry_player(slot);
            if (RD8(OBJ->work_o[slot]) != 0) {
                step = (uint8_t)(RD8(OBJ->work_o[slot]) >> 7);     /* two ROLs bring bit 7 down */
                value = RD8(OBJ->work_o[slot]);
                WR8(OBJ->work_o[slot], (uint8_t)(value + table_byte(HOLD_STEPS, step)));
            }
            if (RD8(OBJ->work_p[slot]) != 0) {
                step = (uint8_t)(RD8(OBJ->work_p[slot]) >> 7);
                value = RD8(OBJ->work_p[slot]);
                WR8(OBJ->work_p[slot], (uint8_t)(value + table_byte(HOLD_STEPS, step)));
            }
            value = RD8(OBJ->vx_hi[HOLD_VX_OF]);
            WR8(OBJ->vx_hi[0], value);
            value = RD8(OBJ->vx_lo[HOLD_VX_OF]);
            WR8(OBJ->vx_lo[0], value);
            WR8(OBJ->vy_hi[0], 0xFF);
            WR8(OBJ->vy_lo[0], 0);
            WR8(OBJ->work_e[0], 0x02);
            WR8(OBJ->work_f[0], 0);
            return;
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void TimeThenHome16CB(uint8_t slot)
{
    uint8_t facing = (uint8_t)(side_of_player(slot, 0xB456) & 0x01);

    WR8(OBJ->facing_left[slot], facing);
    if (RD8(OBJ->work_k[slot]) == 0) {
        WR8(OBJ->work_k[slot], 0xE0);
        INC8(OBJ->state[slot]);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    DEC8(OBJ->work_k[slot]);
    HomeOnPoint16CB(slot);                                   /* falls into it */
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
 * Entry: X object. Exit: Y as the angle to the point leaves it (a caller keeps it across a CD play).
 */
uint8_t HomeOnPoint16CB(uint8_t slot)
{
    uint8_t y = 0, value, index, aim, heading, last_y;
    AngleExit point;

    (void)step_list(slot, POINT_LIST, &y, 0xB47A);
    value = RD8(OBJ->work_g[slot]);
    WR8(ZP->temp00, value);
    value = RD8(OBJ->work_f[slot]);
    WR8(ZP->temp01, value);
    fly(slot, RD8(OBJ->work_e[slot]), 0xB48A, 0xB48D);
    index = (uint8_t)(RD8(OBJ->work_h[slot]) << 2);
    value = table_byte(POINTS, index);
    WR8(ZP->temp08, value);
    value = table_byte(POINTS + 1, index);
    WR8(ZP->temp09, value);
    value = table_byte(POINTS + 2, index);
    WR8(ZP->temp0a, value);
    value = table_byte(POINTS + 3, index);
    WR8(ZP->temp0b, value);
    jsr_push(0xB4AA);
    point = AngleToPoint(slot);
    jsr_pop();
    aim = point.a;
    last_y = point.y;                                     /* the turn keeps it */
    heading = (uint8_t)(turn_by(RD8(OBJ->work_e[slot]), aim, 0x02, 0xB4B8) & 0xFE);
    WR8(OBJ->work_e[slot], heading);
    aim = RD8(ZP->temp02);
    if ((uint8_t)(heading - aim + 0x04) < 0x08) {
        if (RD8(OBJ->work_f[slot]) >= 0x01 && RD8(OBJ->work_g[slot]) >= 0xC0) {
            WR8(OBJ->work_f[slot], 0x01);
            WR8(OBJ->work_g[slot], 0xC0);
            return last_y;
        }
        SPEED_STEP(OBJ->work_g[slot], OBJ->work_f[slot], add_bytes, false);
        return last_y;
    }
    if (RD8(OBJ->work_f[slot]) == 0 && RD8(OBJ->work_g[slot]) < 0x80) {
        return last_y;
    }
    SPEED_STEP(OBJ->work_g[slot], OBJ->work_f[slot], sub_bytes, true);
    return last_y;
}

void abi_HomeOnPoint16CB(void)
{
    cpu.y = HomeOnPoint16CB(cpu.x);
}

/*
 * @routine 0E0C:235 HomeAboveSlot16_0E0C
 * @run 70:BA35
 * @stop BAE0
 * WHAT IT DOES: Homes on the point 24 above slot $10; cleared on reaching it or after OBJ_WORK_E frames.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void HomeAboveSlot16_0E0C(uint8_t slot)
{
    uint8_t y = 0, value, aim, heading, other;
    Sum low, high, sum;

    (void)step_list(slot, ABOVE_LIST, &y, 0xBA40);
    value = RD8(OBJ->vx_hi[slot]);
    WR8(OBJ->facing_left[slot], (uint8_t)((value >> 7) ^ 0x01));   /* two ROLs bring bit 7 down */
    WR8(ZP->temp00, 0xC0);
    WR8(ZP->temp01, 0x01);
    fly(slot, RD8(OBJ->work_d[slot]), 0xBA5A, 0xBA5D);
    value = RD8(OBJ->x_lo[PIECE]);
    WR8(ZP->temp08, value);
    value = RD8(OBJ->x_hi[PIECE]);
    WR8(ZP->temp09, value);
    low = sub_bytes(RD8(OBJ->y_lo[PIECE]), 0x18, true);
    WR8(ZP->temp0a, low.value);
    high = sub_bytes(RD8(OBJ->y_hi[PIECE]), 0x00, low.carry);
    WR8(ZP->temp0b, high.value);
    aim = angle_to_point(slot, 0xBA79);
    heading = (uint8_t)(turn_by(RD8(OBJ->work_d[slot]), aim, 0x04, 0xBA87) & 0xFC);
    WR8(OBJ->work_d[slot], heading);
    if (DEC8(OBJ->work_e[slot]) == 0) {
        ClearObject(slot);
        return;
    }
    value = RD8(OBJ->x_lo[slot]);
    other = RD8(OBJ->x_lo[PIECE]);
    low = sub_bytes(value, other, true);
    WR8(ZP->temp00, low.value);
    value = RD8(OBJ->x_hi[slot]);
    other = RD8(OBJ->x_hi[PIECE]);
    high = sub_bytes(value, other, low.carry);
    WR8(ZP->temp01, high.value);
    sum = add_bytes(RD8(ZP->temp00), 0x04, false);
    WR8(ZP->temp00, sum.value);
    sum = add_bytes(RD8(ZP->temp01), 0x00, sum.carry);
    if (sum.value != 0) {
        return;
    }
    if (RD8(ZP->temp00) >= 0x08) {
        return;
    }
    value = RD8(OBJ->y_lo[slot]);
    other = RD8(OBJ->y_lo[PIECE]);
    low = sub_bytes(value, other, true);
    WR8(ZP->temp00, low.value);
    value = RD8(OBJ->y_hi[slot]);
    other = RD8(OBJ->y_hi[PIECE]);
    high = sub_bytes(value, other, low.carry);
    WR8(ZP->temp01, high.value);
    sum = add_bytes(RD8(ZP->temp00), 0x1C, false);
    WR8(ZP->temp00, sum.value);
    sum = add_bytes(RD8(ZP->temp01), 0x00, sum.carry);
    if (sum.value != 0) {
        return;
    }
    if (RD8(ZP->temp00) >= 0x08) {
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadAboveByWork10CD(uint8_t slot)
{
    uint8_t choice, index, value;
    Sum low, high;

    if (RD8(OBJ->state[slot]) != 0) {
        FlutterUpUntilOff10CD(slot);
        return;
    }
    load_record(slot, 0xC3FD);
    choice = (uint8_t)(RD8(OBJ->work_g[slot]) & 0x07);
    value = table_byte(ABOVE_LISTS, choice);
    WR8(OBJ->work_f[slot], value);
    WR8(OBJ->y_lo[slot], 0xDC);
    WR8(OBJ->y_hi[slot], 0);
    value = RD8(OBJ->x_lo[0]);
    WR8(OBJ->x_lo[slot], value);
    index = (uint8_t)(choice << 1);
    value = table_byte(ABOVE_OFFSETS, index);
    low = add_bytes(value, RD8(OBJ->x_lo[slot]), false);
    WR8(OBJ->x_lo[slot], low.value);
    value = table_byte(ABOVE_OFFSETS + 1, index);
    high = add_bytes(value, RD8(OBJ->x_hi[slot]), low.carry);
    WR8(OBJ->x_hi[slot], high.value);
    value = table_byte(ABOVE_RATES, index);
    WR8(OBJ->work_i[slot], value);
    value = table_byte(ABOVE_RATES + 1, index);
    WR8(OBJ->work_j[slot], value);
    AnimateByWorkF10CD(slot);                                /* falls into it */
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FlutterUpUntilOff10CD(uint8_t slot)
{
    uint8_t place, value, other;
    Sum low, high;

    if ((RD8(OBJ->y_hi[slot]) & 0x80) != 0) {
        ClearObject(slot);
        return;
    }
    if (RD8(OBJ->y_lo[slot]) < FLUTTER_FLOOR) {
        ClearObject(slot);
        return;
    }
    if (RD8(OBJ->x_hi[slot]) != 0) {
        place = RD8(OBJ->x_lo[slot]);
        if (place < 0xD0 && place >= 0x30) {
            ClearObject(slot);
            return;
        }
    }
    jsr_push(0xC473);
    AnimateByWorkF10CD(slot);
    jsr_pop();
    WR8(OBJ->vx_lo[slot], 0xC0);
    WR8(OBJ->vx_hi[slot], 0xFE);
    if (RD8(OBJ->facing_left[slot]) != 0) {
        negate_x(slot, 0xC485);
    }
    move_x(slot, 0xC488);
    WR8(ZP->temp00, 0x20);
    WR8(ZP->temp01, 0x00);
    scale_by(ScaleBySine, RD8(OBJ->work_d[slot]), 0xC496);
    value = rd8(zProduct2);
    WR8(OBJ->vx_hi[slot], value);
    value = rd8(zProduct1);
    WR8(OBJ->vx_lo[slot], value);
    WR8(OBJ->vy_hi[slot], 0xFE);
    WR8(OBJ->vy_lo[slot], 0x40);
    move(slot, 0xC4AD);
    value = RD8(OBJ->work_e[slot]);
    other = RD8(OBJ->work_i[slot]);
    low = add_bytes(value, other, false);
    WR8(OBJ->work_e[slot], low.value);
    value = RD8(OBJ->work_d[slot]);
    other = RD8(OBJ->work_j[slot]);
    high = add_bytes(value, other, low.carry);
    WR8(OBJ->work_d[slot], high.value);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void TimeThenOrbit13FC(uint8_t slot)
{
    uint8_t value;

    if (RD8(OBJ->work_j[slot]) == 0) {
        value = (uint8_t)((random_byte(0xBB10) & 0x3F) + 0x50);
        WR8(OBJ->work_j[slot], value);
        value = (uint8_t)(random_byte(0xBB1B) & 0x07);
        WR8(OBJ->work_g[slot], value);
    }
    DEC8(OBJ->work_j[slot]);
    HomeAroundSlot16_13FC(slot);                             /* falls into it */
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void HomeAroundSlot16_13FC(uint8_t slot)
{
    uint8_t value, index, aim, heading, speed, most;
    Sum low, high;

    value = RD8(OBJ->work_f[slot]);
    WR8(ZP->temp00, value);
    value = RD8(OBJ->work_e[slot]);
    WR8(ZP->temp01, value);
    fly(slot, RD8(OBJ->work_d[slot]), 0xBB33, 0xBB36);
    index = (uint8_t)(RD8(OBJ->work_g[slot]) << 2);
    value = RD8(OBJ->x_lo[PIECE]);
    low = add_bytes(value, table_byte(ORBIT_OFFSETS, index), false);
    WR8(ZP->temp08, low.value);
    value = RD8(OBJ->x_hi[PIECE]);
    high = add_bytes(value, table_byte(ORBIT_OFFSETS + 1, index), low.carry);
    WR8(ZP->temp09, high.value);
    value = RD8(OBJ->y_lo[PIECE]);
    low = add_bytes(value, table_byte(ORBIT_OFFSETS + 2, index), false);
    WR8(ZP->temp0a, low.value);
    value = RD8(OBJ->y_hi[PIECE]);
    high = add_bytes(value, table_byte(ORBIT_OFFSETS + 3, index), low.carry);
    WR8(ZP->temp0b, high.value);
    aim = angle_to_point(slot, 0xBB61);
    heading = (uint8_t)(turn_by(RD8(OBJ->work_d[slot]), aim, 0x04, 0xBB6F) & 0xFC);
    WR8(OBJ->work_d[slot], heading);
    aim = RD8(ZP->temp02);
    if ((uint8_t)(heading - aim + 0x04) < 0x08) {
        speed = RD8(OBJ->work_e[slot]);
        most = rd8(WorkByteA);
        if (speed >= most) {
            value = rd8(WorkByteA);
            WR8(OBJ->work_e[slot], value);
            WR8(OBJ->work_f[slot], 0);
            return;
        }
        value = RD8(OBJ->work_f[slot]);
        low = add_bytes(value, rd8(WorkByteB), false);
        WR8(OBJ->work_f[slot], low.value);
        high = add_bytes(RD8(OBJ->work_e[slot]), 0x00, low.carry);
        WR8(OBJ->work_e[slot], high.value);
        return;
    }
    if (RD8(OBJ->work_e[slot]) == 0) {
        return;
    }
    value = RD8(OBJ->work_f[slot]);
    low = sub_bytes(value, rd8(StreamStepLo), true);
    WR8(OBJ->work_f[slot], low.value);
    high = sub_bytes(RD8(OBJ->work_e[slot]), 0x00, low.carry);
    WR8(OBJ->work_e[slot], high.value);
}

void abi_HomeAroundSlot16_13FC(void)
{
    HomeAroundSlot16_13FC(cpu.x);
}
