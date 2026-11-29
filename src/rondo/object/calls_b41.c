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
#include "calls_lift_c.h"
#include "calls_b4.h"
#include "calls_b5.h"
#include "calls_b14.h"
#include "calls_b37.h"
#include "calls_b38.h"
#include "leaf_b.h"
#include "leaf_b3.h"
#include "common_objects.h"
#include "stage_enemies_l8.h"
#include "stage0a_objects_c.h"

enum {
    HOP_LIST = 0xBE76, HOPS = 0xBE83, HOP_LAST = 0x02, HOP_CLEARED = 0x11, HOP_DONE_KIND = 0x30,
    COLUMN_FIRST = 0xCDC5, COLUMN_ROWS = 0xCDC9, COLUMN_TILES = 0xCDD1,
    TRAIL_TURNS = 0xCAD5, TRAIL_OFFSETS = 0xCAD7, TRAIL_LIST = 0xCABC, TRAIL_BUFFER = 0xC7FC, TRAIL_SOUND = 0x1A,
    STEER_BUFFER = 0xBA41, STEER_SOUND = 0x1A,
    OWNER_SPREADS = 0xC3D0,
    CHARGE_NEAR = 0x40, CHOOSE_NEAR = 0x28, LAND_HEIGHT = 0x04,
    ORBIT_POINTS = 0xB523, ORBIT_RATES = 0xB52B, ORBIT_LIST = 0xB4A3, ORBIT_SOUND = 0x29,
    SIGNAL_POINTS = 0xC16F, SIGNAL_Y = 0x40
};

/* ListByRowThenBox101C leaves Y the hit box's row, which the landing test takes in. */
static uint8_t box_row_shim(void)
{
    return cpu.y;
}

static void restart_two_shim(uint8_t slot)
{
    cpu.x = slot;
    RestartIntoStateTwo101B(slot);                           /* a tail jump */
}

static Speed101B speed_by_side(uint8_t slot, uint16_t ret)
{
    Speed101B left;

    jsr_push(ret);
    left = SpeedByPlayerSide101B(slot);
    jsr_pop();
    return left;
}

static uint8_t move_and_land(uint8_t slot, uint8_t y, bool carry, uint16_t ret)
{
    Mover mover;

    jsr_push(ret);
    mover = MoveAndLand(LAND_HEIGHT, slot, y, carry);
    mover_exit_shim(mover, 0x02);
    jsr_pop();
    return mover.hits;
}

/* The pounce choice's low leap (PounceChoice101B's code at $B62A, jumped into). */
static void leap_low(uint8_t slot)
{
    WR8(OBJ->work_e[slot], 0x02);
    speed_by_side(slot, 0xB632);
    WR8(OBJ->state[slot], 0x06);
    WR8(OBJ->vy_hi[slot], 0xFA);
    WR8(OBJ->substate[slot], 0);
    restart_animation(slot);
}

void steer_exit_shim(SteerEnd end)
{
    cpu.y = end.y;
    abi_flag(P_C, end.carry);
}

/* AngleToPlayerOffset for the slot after this one, X pushed and pulled back around it. */
static AngleExit angle_for_next(uint8_t slot, uint16_t ret, uint8_t *pulled)
{
    AngleExit aim;

    jsr_push(ret);
    aim = AngleToPlayerOffset((uint8_t)(slot + 1));
    jsr_pop();
    *pulled = pull8();
    return aim;
}

/*
 * @routine 101F:7FF RearmInPlay101F
 * @run 71:D7FF
 * @stop D847
 * WHAT IT DOES: While not in sub-mode 3: moves with the scroll and, as its delay runs out, starts copies of its works.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void RearmInPlay101F(uint8_t slot)
{
    uint8_t value;

    if (rd8(zGameSubMode) == 0x03) {
        return;
    }
    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xD80E);
        value = (uint8_t)(RD8(OBJ->start_arg[slot]) & 0xF0);
        WR8(OBJ->work_d[slot], value);
        value = (uint8_t)(RD8(OBJ->start_arg[slot]) & 0x0F);
        WR8(OBJ->work_e[slot], value);
        return;
    }
    jsr_push(0xD822);
    MoveWithScrollY1020(slot);
    jsr_pop();
    if (RD8(OBJ->work_d[slot]) == 0) {
        WR8(ZP->temp00, 0);
        jsr_push(0xD82B);
        StartCopyOfWorks1020_047(slot);
        jsr_pop();
        if (RD8(ZP->temp00) != 0) {
            value = (uint8_t)((random_byte(0xD832) & 0x0F) + 0x10);
            WR8(OBJ->work_d[slot], value);
            INC8(OBJ->work_f[slot]);
            return;
        }
    }
    if (RD8(OBJ->work_d[slot]) != 0) {
        DEC8(OBJ->work_d[slot]);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void RideThrowing0B4C(uint8_t slot)
{
    uint8_t y = 0, index, value;
    ThrowEnd thrown;
    L8St19FallArm fall;
    bool scripted;

    if ((RD8(OBJ->work_h[slot]) & 0x03) != 0) {
        return;
    }
    if (step_list_high_first(slot, HOP_LIST, &y, 0xBE39) == FRAME_LIST_ENDED) {
        WR8(OBJ->work_i[slot], 0);
        clear_slot(HOP_CLEARED, 0xBE6D);
        WR8(OBJ->kind[slot], HOP_DONE_KIND);
        WR8(OBJ->state[slot], 0);
        return;
    }
    DEC8(OBJ->work_d[slot]);
    jsr_push(0xBE41);
    thrown = ThrowOnCounts0B4C(slot);
    jsr_pop();
    slot = thrown.slot;
    jsr_push(0xBE44);
    scripted = ScriptByFrame0B4C(slot);                      /* its C goes into the fall's terrain probe */
    jsr_pop();
    jsr_push(0xBE47);
    fall = FallToGroundAt98(slot, thrown.y, scripted);
    jsr_pop();
    if (!fall.yes) {
        return;
    }
    index = (uint8_t)(RD8(OBJ->work_k[slot]) << 1);
    value = table_byte(HOPS + 1, index);
    WR8(OBJ->vy_hi[slot], value);
    value = table_byte(HOPS, index);
    WR8(OBJ->vy_lo[slot], value);
    if (RD8(OBJ->work_k[slot]) != HOP_LAST) {
        INC8(OBJ->work_k[slot]);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void DrawColumnWhenReady161E(uint8_t slot)
{
    uint8_t low, high, row, tile, value;

    WR8(ZP->temp08, 0);
    jsr_push(0xCD5F);
    VramReadByArg161E(slot);
    jsr_pop();
    low = rd8(VDC_DATA_LO);
    high = rd8(VDC_DATA_HI);                                 /* read into Y, not used */
    (void)high;
    if (low == 0x13) {
        return;
    }
    if (RD8(OBJ->x_hi[slot]) != 0xFF) {
        return;
    }
    if ((RD8(OBJ->x_lo[slot]) & 0x80) == 0) {
        return;
    }
    WR8(ZP->temp00, 0x04);
    WR8(ZP->temp08, 0);
    row = table_byte(COLUMN_FIRST, RD8(OBJ->work_d[slot]));
    do {
        jsr_push(0xCD85);
        VramWriteByArg161E(slot);
        jsr_pop();
        tile = table_byte(COLUMN_ROWS, row);
        push8(slot);
        WR8(ZP->temp01, 0x04);
        do {
            value = table_byte(COLUMN_TILES, tile);
            wr8(VDC_DATA_LO, value);
            st2(0xB1);
            tile++;
        } while (DEC8(ZP->temp01) != 0);
        slot = pull8();
        row++;
        value = RD8(ZP->temp08);
        WR8(ZP->temp08, (uint8_t)(value + 0x40));
    } while (DEC8(ZP->temp00) != 0);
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
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void TurnThenTrail101E(uint8_t slot, uint8_t y)
{
    uint8_t facing, value, index, i;

    facing = RD8(OBJ->facing_left[slot]);
    value = RD8(OBJ->work_d[slot]);
    WR8(OBJ->work_d[slot], (uint8_t)(value + table_byte(TRAIL_TURNS, facing)));
    if (step_list(slot, TRAIL_LIST, &y, 0xCA83) != FRAME_LIST_ENDED) {
        return;
    }
    sound(TRAIL_SOUND, slot, y, 0xCA8A);
    WR8(ZP->temp08, 0);
    WR8(ZP->temp09, 0);
    index = (uint8_t)((RD8(OBJ->work_n[slot]) & 0x01) << 1);
    value = table_byte(TRAIL_OFFSETS, index);
    WR8(ZP->temp0a, value);
    value = table_byte(TRAIL_OFFSETS + 1, index);
    WR8(ZP->temp0b, value);
    push8(slot);
    value = (uint8_t)(angle_for_next(slot, 0xCAA4, &slot).a & 0xF8);
    WR8(OBJ->work_d[slot], value);
    for (i = 0; i < 0x80; i++) {
        wr8((uint16_t)(TRAIL_BUFFER + i), value);
    }
    WR8(OBJ->work_m[slot], 0x02);
    INC8(OBJ->substate[slot]);
}

void abi_TurnThenTrail101E(void)
{
    TurnThenTrail101E(cpu.x, cpu.y);
}

/*
 * @routine 12DC:670 AimTrailThenSteer12DC
 * @run 70:BE70
 * @stop BEC2
 * WHAT IT DOES: Counts OBJ_WORK_L: turning down while it runs, aiming at the player on its last step, else filling the trail.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the caller holds it. Exit: Y and C, which the caller's fall takes.
 */
SteerEnd AimTrailThenSteer12DC(uint8_t slot, uint8_t y)
{
    uint8_t value, i, heading;
    AngleExit aim;
    TurnAngleResult turned;
    SteerEnd end;

    if (RD8(OBJ->work_l[slot]) == 0) {
        WR8(OBJ->work_m[slot], 0);
        value = RD8(OBJ->work_d[slot]);
        for (i = 0; i < 0xF0; i++) {
            wr8((uint16_t)(STEER_BUFFER + i), value);
        }
        end.y = 0xF0;
        end.carry = true;
        return end;
    }
    if (DEC8(OBJ->work_l[slot]) == 0) {
        sound(STEER_SOUND, slot, y, 0xBE7F);
        push8(slot);
        WR8(ZP->temp08, 0);
        WR8(ZP->temp09, 0);
        WR8(ZP->temp0a, 0xF0);
        WR8(ZP->temp0b, 0xFF);
        aim = angle_for_next(slot, 0xBE90, &slot);
        WR8(OBJ->work_d[slot], (uint8_t)(aim.a & 0xF8));
        WR8(OBJ->work_m[slot], 0x01);
        end.y = aim.y;
        end.carry = aim.c;
        return end;
    }
    WR8(ZP->temp02, 0x40);
    WR8(ZP->temp00, 0x08);
    value = RD8(OBJ->work_d[slot]);
    WR8(ZP->temp01, value);
    jsr_push(0xBEBC);
    turned = TurnAngleToward();
    jsr_pop();
    heading = turned.equal ? turned.angle : turned.last.value;
    WR8(OBJ->work_d[slot], (uint8_t)(heading & 0xF8));
    end.y = y;
    end.carry = turned.equal ? true : turned.last.carry;
    return end;
}

void abi_AimTrailThenSteer12DC(void)
{
    steer_exit_shim(AimTrailThenSteer12DC(cpu.x, cpu.y));
}

/*
 * @routine 161D:37E AimAheadOfOwner161D
 * @run 71:C37E
 * @stop C3D0
 * WHAT IT DOES: Aims at the hit box point of the object in OBJ_WORK_L, off by a random side, and substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void AimAheadOfOwner161D(uint8_t slot)
{
    uint8_t other, value, offset, pick;
    AngleExit aim;
    Sum sum;

    other = RD8(OBJ->work_l[slot]);
    value = RD8(OBJ->hitbox_dx[other]);
    WR8(ZP->temp00, value);
    if (RD8(OBJ->facing_left[other]) != 0) {
        value = RD8(ZP->temp00);
        WR8(ZP->temp00, (uint8_t)((value ^ 0xFF) + 1));
    }
    value = RD8(OBJ->x_lo[other]);
    sum = add_bytes(value, RD8(ZP->temp00), false);
    WR8(ZP->temp08, sum.value);
    sum = add_bytes(RD8(OBJ->x_hi[other]), 0x00, sum.carry);
    WR8(ZP->temp09, sum.value);
    value = RD8(OBJ->y_hi[other]);
    WR8(ZP->temp0b, value);
    value = RD8(OBJ->y_lo[other]);
    WR8(ZP->temp0a, value);
    jsr_push(0xC3AE);
    aim = AngleToPoint(slot);
    jsr_pop();
    WR8(ZP->temp02, aim.a);
    WR8(ZP->temp00, 0x00);
    WR8(ZP->temp01, 0x06);
    pick = (uint8_t)(random_byte(0xC3BB) & 0x01);
    offset = RD8(ZP->temp02);
    velocity_from((uint8_t)(offset + table_byte(OWNER_SPREADS, pick)), slot, 0xC3C7);
    WR8(OBJ->work_d[slot], 0x0A);
    INC8(OBJ->substate[slot]);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FaceOrCharge101B(uint8_t slot)
{
    uint8_t value, side;
    FrameStep step;
    bool carry;
    uint8_t distance;

    value = RD8(OBJ->facing_left[0]);
    if ((uint8_t)(value ^ RD8(OBJ->facing_left[slot])) == 0) {
        leap_low(slot);
        return;
    }
    if (RD8(OBJ->substate[slot]) == 0) {
        jsr_push(0xB518);
        (void)ListByRowThenBox101C(slot, 0x12);
        jsr_pop();
        value = box_row_shim();
        distance = distance_x(slot, 0xB51B).distance;
        carry = distance >= CHARGE_NEAR;
        if (distance < CHARGE_NEAR) {
            restart_animation(slot);
            INC8(OBJ->substate[slot]);
        }
        (void)move_and_land(slot, value, carry, 0xB54D);
        return;
    }
    jsr_push(0xB52D);
    SlowByFacing101B(slot);
    jsr_pop();
    side = (uint8_t)(side_of_player(slot, 0xB530) & 0x01);
    if (side != RD8(OBJ->facing_left[slot])) {
        if (RD8(OBJ->state[0]) == 0x03) {
            WR8(OBJ->work_e[slot], 0x0B);
            speed_by_side(slot, 0xB556);
            WR8(OBJ->state[slot], 0x0A);
            value = RD8(OBJ->facing_left[slot]);
            WR8(OBJ->facing_left[slot], (uint8_t)(value ^ 0x01));
            WR8(OBJ->substate[slot], 0);
            restart_animation(slot);
            return;
        }
    }
    jsr_push(0xB543);
    step = ListByRowThenBox101C(slot, 0x04);
    jsr_pop();
    if (step == FRAME_LIST_ENDED) {
        restart_two_shim(slot);
        return;
    }
    (void)move_and_land(slot, box_row_shim(), step == FRAME_CHANGED, 0xB54D);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ChooseByPlayer101B(uint8_t slot)
{
    uint8_t facing, differs;
    bool moves;

    if (distance_x(slot, 0xB6B9).distance < CHOOSE_NEAR) {
        WR8(OBJ->work_e[slot], 0);
        WR8(OBJ->vx_hi[slot], 0);
        WR8(OBJ->vx_lo[slot], 0);
        WR8(OBJ->state[slot], 0x03);
        WR8(OBJ->substate[slot], 0);
        restart_animation(slot);
        return;
    }
    if (RD8(OBJ->state[slot]) < 0x03) {
        facing = RD8(OBJ->facing_left[0]);
        if ((uint8_t)(facing ^ RD8(OBJ->facing_left[slot])) != 0) {
            WR8(OBJ->work_e[slot], 0x08);
            speed_by_side(slot, 0xB716);
            WR8(OBJ->state[slot], 0x09);
            restart_animation(slot);
            WR8(OBJ->substate[slot], 0);
            return;
        }
    }
    jsr_push(0xB6CF);
    moves = PlayerMovesAsFacing101B(slot, &differs);
    jsr_pop();
    if (!moves || differs != 0) {
        return;
    }
    WR8(OBJ->work_e[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->work_f[slot], 0x40);
    WR8(OBJ->frame[slot], 0x2E);
    jsr_push(0xB702);
    hit_box_row_exit_shim(HitBoxByFrameRow101B(slot));
    jsr_pop();
    WR8(OBJ->state[slot], 0x05);
    restart_animation(slot);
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
 * Entry: X object; Y and C as the caller left them (the landing test takes them). Exit: no caller reads a register after it.
 */
void MoveThenPounceOrChoose101B(uint8_t slot, uint8_t y, bool carry)
{
    if ((move_and_land(slot, y, carry, 0xB6AF) & 0x01) != 0) {
        ChooseByPlayer101B(slot);
        return;
    }
    /* jumps into PounceChoice101B's leap */
    WR8(OBJ->work_e[slot], 0x04);
    speed_by_side(slot, 0xB605);
    WR8(OBJ->state[slot], 0x07);
    WR8(OBJ->vy_hi[slot], 0xFC);
    WR8(OBJ->substate[slot], 0);
    restart_animation(slot);
}

void abi_MoveThenPounceOrChoose101B(void)
{
    MoveThenPounceOrChoose101B(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 101B:696 LandThenChoose101B
 * @run 70:B696
 * WHAT IT DOES: Plays row 2 to a landing, then by the distance and the player's state: wait, walk, turn or attack.
 * HOW: The calls in turn; runs into MoveThenPounceOrChoose101B.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LandThenChoose101B(uint8_t slot)
{
    FrameStep step;
    uint8_t row;

    jsr_push(0xB69B);
    step = ListByRowThenBox101C(slot, 0x02);
    jsr_pop();
    row = box_row_shim();
    if (step == FRAME_LIST_ENDED) {
        Speed101B left;

        WR8(OBJ->substate[slot], 0);
        WR8(OBJ->work_e[slot], 0);
        left = speed_by_side(slot, 0xB6AA);
        MoveThenPounceOrChoose101B(slot, left.y, left.carry);   /* runs on with the call's Y and C */
        return;
    } else if (step != FRAME_CHANGED) {
        ChooseByPlayer101B(slot);
        return;
    }
    MoveThenPounceOrChoose101B(slot, row, true);             /* the list changed frame */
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
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void OrbitTowardPoint12DB(uint8_t slot, uint8_t y)
{
    uint8_t value, index, angle, rate;
    AngleExit aim;

    (void)step_list(slot, ORBIT_LIST, &y, 0xB4BD);
    if ((RD8(OBJ->work_f[slot]) & 0x1F) == 0) {
        sound(ORBIT_SOUND, slot, y, 0xB4C9);
    }
    WR8(ZP->temp00, 0xC0);
    WR8(ZP->temp01, 0x00);
    velocity_from(RD8(OBJ->work_d[slot]), slot, 0xB4D7);
    move(slot, 0xB4DA);
    index = (uint8_t)((random_byte(0xB4DD) & 0x03) << 1);
    WR8(ZP->temp09, 0x00);
    value = table_byte(ORBIT_POINTS, index);
    WR8(ZP->temp08, value);
    WR8(ZP->temp0b, 0x00);
    value = table_byte(ORBIT_POINTS + 1, index);
    WR8(ZP->temp0a, value);
    jsr_push(0xB4F6);
    aim = AngleToPoint(slot);
    jsr_pop();
    push8(aim.a);
    index = (uint8_t)(random_byte(0xB4FA) & 0x07);
    rate = table_byte(ORBIT_RATES, index);
    WR8(ZP->temp00, rate);
    value = RD8(OBJ->work_d[slot]);
    WR8(ZP->temp01, value);
    angle = pull8();
    WR8(ZP->temp02, angle);
    angle = turn_toward(0xB50D);
    WR8(OBJ->work_d[slot], angle);
    if (DEC8(OBJ->work_h[slot]) != 0) {
        return;
    }
    WR8(OBJ->work_h[slot], 0x80);
    WR8(OBJ->state[slot], 0x03);
    WR8(OBJ->substate[slot], 0);
}

void abi_OrbitTowardPoint12DB(void)
{
    OrbitTowardPoint12DB(cpu.x, cpu.y);
}

/*
 * @routine 101D:0E1 CircleUntilSignal101D
 * @run 71:C0E1
 * @stop C16F
 * WHAT IT DOES: Circles toward one of eight points with a swelling speed; when slot $11 names it near the top, state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void CircleUntilSignal101D(uint8_t slot)
{
    uint8_t signal, wanted, value, index, aim;
    AngleExit point;
    Sum low, high;

    signal = RD8(OBJ->work_m[0x11]);
    if ((signal & 0x80) == 0) {
        wanted = RD8(OBJ->start_arg[slot]);
        if (signal == wanted) {
            if ((RD8(OBJ->y_hi[slot]) & 0x80) != 0 || RD8(OBJ->y_lo[slot]) < SIGNAL_Y) {
                INC8(OBJ->state[slot]);
                WR8(OBJ->substate[slot], 0);
                return;
            }
        }
    }
    if (RD8(OBJ->work_h[slot]) == 0) {
        value = (uint8_t)((random_byte(0xC106) & 0x3F) + 0x40);
        WR8(OBJ->work_h[slot], value);
        value = (uint8_t)(random_byte(0xC111) & 0x07);
        WR8(OBJ->work_g[slot], value);
    }
    DEC8(OBJ->work_h[slot]);
    WR8(ZP->temp00, 0xC0);
    WR8(ZP->temp01, 0);
    scale_by(ScaleByCosine, RD8(OBJ->work_k[slot]), 0xC125);
    value = rd8(zProduct1);
    low = add_bytes(value, 0x20, false);
    WR8(ZP->temp00, low.value);
    value = rd8(zProduct2);
    high = add_bytes(value, 0x01, low.carry);
    WR8(ZP->temp01, high.value);
    velocity_from(RD8(OBJ->work_d[slot]), slot, 0xC138);
    move(slot, 0xC13B);
    INC8(OBJ->work_k[slot]);
    index = (uint8_t)(RD8(OBJ->work_g[slot]) << 2);
    value = table_byte(SIGNAL_POINTS, index);
    WR8(ZP->temp08, value);
    value = table_byte(SIGNAL_POINTS + 1, index);
    WR8(ZP->temp09, value);
    value = table_byte(SIGNAL_POINTS + 2, index);
    WR8(ZP->temp0a, value);
    value = table_byte(SIGNAL_POINTS + 3, index);
    WR8(ZP->temp0b, value);
    jsr_push(0xC15B);
    point = AngleToPoint(slot);
    jsr_pop();
    WR8(ZP->temp02, point.a);
    WR8(ZP->temp00, 0x02);
    value = RD8(OBJ->work_d[slot]);
    WR8(ZP->temp01, value);
    aim = (uint8_t)(turn_toward(0xC169) & 0xFE);
    WR8(OBJ->work_d[slot], aim);
}

void abi_CircleUntilSignal101D(void)
{
    CircleUntilSignal101D(cpu.x);
}
