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
#include "calls_lift_c.h"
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

void ClearStageTimers(void);                               /* object/stage_triggers.c */

enum {
    ATTR_COUNTS = 0xB795, ATTRS = 0xB798, ATTR_CHOICES = 3,
    SCATTER_SPEEDS = 0xB950,
    DOT_COLUMNS_PAGE = 0xBD,
    PATROL_STATES = 0xAFDA, PATROL_TIMES = 0xAFE2, PATROL_CHOICES = 0xAFE6,
    CIRCLE_HANDLERS = 0xB203, CIRCLE_CHOICES = 0xB20D,
    HOP_SPEEDS = 0xB5B5,
    HAND_SLOT = 0x16, WATER_SLOT_PIECE = 0x50,
    ARMOUR_LIST = 0xBCC3, SHOOT_LIST = 0xB640, WATER_LINES = 0xB6BD
};

/* JMP (zTemp00) to a handler, with the registers the table lookup leaves: A its high byte, Y the word index, C the
 * bit the index's shift lost. */
static void by_choice_shim(uint8_t slot, uint8_t choice, uint8_t high, uint16_t target)
{
    cpu.x = slot;
    cpu.y = (uint8_t)(choice << 1);
    cpu.a = high;
    abi_nz(high);
    abi_flag(P_C, (choice & 0x80) != 0);
    run_routine(target);
}

/* An 8.8 add to the Y speed. */
static void add_to_vy(uint8_t slot, uint8_t add)
{
    uint8_t value;
    Sum low, high;

    value = RD8(OBJ->vy_lo[slot]);
    low = add_bytes(value, add, false);
    WR8(OBJ->vy_lo[slot], low.value);
    value = RD8(OBJ->vy_hi[slot]);
    high = add_bytes(value, 0x00, low.carry);
    WR8(OBJ->vy_hi[slot], high.value);
}

/* LandWithRow4_088B from its landing probe on (the JMP to LandWithRow4_088B+5). y: the probe's column. */
static void land(uint8_t slot, uint8_t y)
{
    Mover mover;

    jsr_push(0xB133);
    mover = StopOnLanding(0x04, slot, y, false);           /* the carry is not read */
    jsr_pop();
    y = mover.wall.column;
    if ((mover.hits & 0x01) == 0) {
        LeaveWhenOff088B(slot, y);
        return;
    }
    jsr_push(0xB138);
    ClearStageTimers();
    jsr_pop();
    WR8(OBJ->state[slot], 0x03);
    jsr_push(0xB140);
    (void)PlaySoundTwo(slot, y);
    jsr_pop();
}

static uint8_t row_step(uint8_t slot, uint8_t row, uint16_t ret, FrameStep *step)
{
    ObjArm stepped;

    jsr_push(ret);
    stepped = StepListByIndex088A(slot, row);
    jsr_pop();
    *step = stepped.step;
    return stepped.y;
}

/* The player's place less the object's, 16 bits, into two zero page bytes. */
#define DIFFERENCE(temp_low, temp_high, low_column, high_column, slot)         \
    do {                                                                        \
        uint8_t player_, mine_;                                                 \
        Sum low_, high_;                                                        \
        player_ = RD8(low_column[0]);                                           \
        mine_ = RD8(low_column[slot]);                                          \
        low_ = sub_bytes(player_, mine_, true);                                 \
        WR8(temp_low, low_.value);                                              \
        player_ = RD8(high_column[0]);                                          \
        mine_ = RD8(high_column[slot]);                                         \
        high_ = sub_bytes(player_, mine_, low_.carry);                          \
        WR8(temp_high, high_.value);                                            \
    } while (0)

/* Every other count a row of raised dots of the mask by OBJ_WORK_K, which counts up: true when it reaches end. */
static bool dots_until(uint8_t slot, uint8_t end, uint16_t ret)
{
    if ((RD8(OBJ->work_j[slot]) & 0x01) != 0) {
        return false;
    }
    jsr_push(ret);
    DotsRowByA088C(RD8(OBJ->work_k[slot]), slot);
    jsr_pop();
    INC8(OBJ->work_k[slot]);
    return RD8(OBJ->work_k[slot]) == end;
}

static void water_off(void)
{
    wr8(LevelYHi, 0);
    wr8(RasterWaterWanted, 0);
}

/*
 * @routine 05CC:362 CarryIfOffSides05CC
 * @run 70:BB62
 * @stop BB76
 * WHAT IT DOES: Carry set when the object is off the first screen or within 16 dots of its sides.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: C set when off the sides.
 */
bool CarryIfOffSides05CC(uint8_t slot)
{
    uint8_t place;

    if (RD8(OBJ->x_hi[slot]) == 0) {
        place = RD8(OBJ->x_lo[slot]);
        if (place < 0xF0 && place >= 0x10) {
            return false;
        }
    }
    return true;
}

void abi_CarryIfOffSides05CC(void)
{
    abi_flag(P_C, CarryIfOffSides05CC(cpu.x));
}

/*
 * @routine 05CB:6D0 StopAndFlag05CB
 * @run 70:B6D0
 * @stop B6E5
 * WHAT IT DOES: Sets $3E0F, stops the fall and the animation, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void StopAndFlag05CB(uint8_t slot)
{
    wr8(ScrollXLo + 7, 0x01);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    restart_animation(slot);
    INC8(OBJ->substate[slot]);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void AttrByWork05CB(uint8_t slot)
{
    uint8_t count, value, i = 0;

    count = RD8(OBJ->work_e[slot]);
    while (count != table_byte(ATTR_COUNTS, i)) {
        i++;
        if (i >= ATTR_CHOICES) {
            return;
        }
    }
    value = table_byte(ATTRS, i);
    WR8(OBJ->sprite_attr[slot], value);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void SinkThrowThenFall05CB(uint8_t slot)
{
    jsr_push(0xB759);
    SinkToB8_05CB(slot);
    jsr_pop();
    jsr_push(0xB75C);
    AttrByWork05CB(slot);
    jsr_pop();
    jsr_push(0xB75F);
    (void)ThrowOnCounts05CB(slot);
    jsr_pop();
    if (RD8(OBJ->work_e[slot]) != 0) {
        DEC8(OBJ->work_e[slot]);
    }
    if (RD8(OBJ->y_lo[slot]) < 0xB8) {
        return;
    }
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0x40);
    WR8(OBJ->work_g[slot], 0x01);
    INC8(OBJ->substate[slot]);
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
 * Entry: X object. Exit: no caller reads a register after it.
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ScatterBySlot09EC(uint8_t slot)
{
    uint8_t index, value;

    if (RD8(OBJ->substate[slot]) != 0) {
        FallThenClear09EC_170(slot);
        return;
    }
    index = (uint8_t)((uint8_t)(slot - 0x12) << 2);
    value = table_byte(SCATTER_SPEEDS + 1, index);
    WR8(OBJ->vx_hi[slot], value);
    value = table_byte(SCATTER_SPEEDS, index);
    WR8(OBJ->vx_lo[slot], value);
    value = table_byte(SCATTER_SPEEDS + 3, index);
    WR8(OBJ->vy_hi[slot], value);
    value = table_byte(SCATTER_SPEEDS + 2, index);
    WR8(OBJ->vy_lo[slot], value);
    WR8(OBJ->hitbox_on[slot], 0);
    INC8(OBJ->substate[slot]);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FallThenClear09EC_170(uint8_t slot)
{
    add_to_vy(slot, 0x18);
    move(slot, 0xB984);
    if (RD8(OBJ->y_hi[slot]) != 0) {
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
 * Entry: X the mask index, Y the column. Exit: Y the column + 1.
 */
uint8_t FourMaskedRows088C(uint8_t mask_index, uint8_t column)
{
    uint8_t low, offset, high;
    Sum address;

    low = (uint8_t)(RD8(ZP->bios_d.lo) & 0x0F);
    offset = rd8((uint16_t)(RD16_LH2(ZP->bios_b.lo, ZP->bios_b.hi) + column));
    address = add_bytes(low, offset, false);
    WR8(ZP->bios_c.lo, address.value);
    column++;
    high = rd8((uint16_t)(RD16_LH2(ZP->bios_b.lo, ZP->bios_b.hi) + column));
    if (high == 0) {
        return column;                                  /* a branch to an RTS */
    }
    WR8(ZP->bios_c.hi, high);
    jsr_push(0xBCC2);
    AndVramWithMask088C(mask_index);
    jsr_pop();
    low = RD8(ZP->bios_c.lo);
    WR8(ZP->bios_c.lo, (uint8_t)(low + 0x10));
    jsr_push(0xBCCB);
    AndVramWithMask088C(mask_index);
    jsr_pop();
    low = RD8(ZP->bios_c.lo);
    WR8(ZP->bios_c.lo, (uint8_t)(low + 0x10));
    jsr_push(0xBCD4);
    AndVramWithMask088C(mask_index);
    jsr_pop();
    low = RD8(ZP->bios_c.lo);
    WR8(ZP->bios_c.lo, (uint8_t)(low + 0x10));
    AndVramWithMask088C(mask_index);                    /* it falls into it */
    return column;
}

void abi_FourMaskedRows088C(void)
{
    cpu.y = FourMaskedRows088C(cpu.x, cpu.y);
}

/*
 * @routine 088C:472 DotsRowByA088C
 * @run 70:BC72
 * @stop BCB0
 * WHAT IT DOES: Masks eight rows of VRAM tiles below row A with a random mask.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: A the row, X (kept). Exit: X kept; no caller reads more.
 */
void DotsRowByA088C(uint8_t row, uint8_t x)
{
    uint8_t value, index, column;
    Sum base, sum;

    push8(x);                                           /* PHX ... PLX: X is the loops' counter */
    sum = add_bytes(row, 0x09, false);
    WR8(ZP->bios_a.lo, sum.value);
    base = add_bytes((uint8_t)((sum.value >> 3) & 0x10), 0x0B, false);
    WR8(ZP->bios_b.lo, base.value);
    WR8(ZP->bios_b.hi, (uint8_t)(DOT_COLUMNS_PAGE + (base.carry ? 1 : 0)));
    for (index = 7; index != 0; index--) {
        value = random_byte(0xBC8C);
        value |= rd8(zRandom2);
        wr8((uint16_t)(StageMaskBuffer + index), value);
    }
    wr8(StageMaskBuffer, 0);
    index = 7;
    do {
        value = (uint8_t)(index + RD8(ZP->bios_a.lo));
        WR8(ZP->bios_d.lo, value);
        column = (uint8_t)((value >> 2) & 0x1C);
        jsr_push(0xBCA7);
        column = FourMaskedRows088C(index, column);
        jsr_pop();
        column++;
        jsr_push(0xBCAB);
        (void)FourMaskedRows088C(index, column);
        jsr_pop();
        index--;
    } while ((index & 0x80) == 0);
    (void)pull8();
}

void abi_DotsRowByA088C(void)
{
    DotsRowByA088C(cpu.a, cpu.x);
}

/*
 * @routine 088B:60F DotsUntil37_088B
 * @run 70:B60F
 * @stop B630
 * WHAT IT DOES: Every other count raises dots to row $37, then substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void DotsUntil37_088B(uint8_t slot)
{
    if (!dots_until(slot, 0x37, 0xB61C)) {
        return;
    }
    restart_animation(slot);
    INC8(OBJ->substate[slot]);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void DotsUntilB7ThenHand088B(uint8_t slot)
{
    if (!dots_until(slot, 0xB7, 0xB64D)) {
        return;
    }
    clear_slot(HAND_SLOT, 0xB65C);
    start_at_place(0x2D, slot, HAND_SLOT, 0xB661);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void NearElsePatrol088A(uint8_t slot)
{
    uint8_t value;

    jsr_push(0xAF3A);
    PushByAnswer088A(slot);
    jsr_pop();
    value = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->work_h[slot], value);
    if (distance_x(slot, 0xAF43).distance >= 0x6C) {
        PatrolThenNextState088A(slot);
        return;
    }
    WR8(OBJ->state[slot], 0x05);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FarElsePatrol088B(uint8_t slot)
{
    uint8_t value;

    jsr_push(0xB019);
    PushByAnswer088A(slot);
    jsr_pop();
    value = (uint8_t)(RD8(OBJ->facing_left[slot]) ^ 0x01);
    WR8(OBJ->work_h[slot], value);
    if (distance_x(slot, 0xB024).distance < 0xB0) {
        PatrolThenNextState088A(slot);
        return;
    }
    WR8(OBJ->state[slot], 0x04);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void PatrolThenNextState088A(uint8_t slot)
{
    uint8_t place, index, value, choice;

    if (RD8(OBJ->x_hi[slot]) == 0) {
        place = RD8(OBJ->x_lo[slot]);
        if (place >= 0x0E && place < 0xF2) {
            if (DEC8(OBJ->work_d[slot]) != 0) {
                return;
            }
            restart_animation(slot);
            WR8(OBJ->substate[slot], 0);
            INC8(OBJ->work_i[slot]);
            index = (uint8_t)(RD8(OBJ->work_i[slot]) & 0x03);
            value = table_byte(PATROL_TIMES, index);
            WR8(OBJ->work_d[slot], value);
            value = (uint8_t)((RD8(OBJ->health[slot]) >> 1) & 0xF0);
            WR8(ZP->temp00, value);
            value = (uint8_t)(random_byte(0xAFC9) & 0x0F);
            index = (uint8_t)(value + RD8(ZP->temp00));
            choice = table_byte(PATROL_CHOICES, index);
            value = table_byte(PATROL_STATES, choice);
            WR8(OBJ->state[slot], value);
            return;
        }
    }
    WR8(OBJ->state[slot], 0x09);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void CircleOrChoose088B(uint8_t slot)
{
    uint8_t across, place, choice, index, low, high;
    bool right;

    if (RD8(OBJ->y_hi[slot]) != 0 || RD8(OBJ->y_lo[slot]) < 0x10) {
        WR8(OBJ->y_hi[slot], 0);
        WR8(OBJ->y_lo[slot], 0x10);
        WR8(OBJ->frame[slot], 0x20);
        return;
    }
    across = RD8(OBJ->x_hi[slot]);
    if (across == 0x01) {
        right = true;
    } else if (across == 0xFF) {
        right = false;
    } else {
        place = RD8(OBJ->x_lo[slot]);
        if (place < 0x10) {
            right = false;
        } else if (place >= 0xF0) {
            right = true;
        } else {
            if (DEC8(OBJ->work_e[slot]) != 0) {
                return;
            }
            WR8(OBJ->work_e[slot], 0x10);
            restart_animation(slot);
            WR8(OBJ->substate[slot], 0);
            if (RD8(OBJ->y_lo[slot]) >= 0x88) {
                RiseAcross088B(slot, true);             /* C from the compare */
                return;
            }
            choice = table_byte(CIRCLE_CHOICES, random_byte(0xB1EE) & 0x0F);
            index = (uint8_t)(choice << 1);
            low = table_byte(CIRCLE_HANDLERS, index);
            WR8(ZP->temp00, low);
            high = table_byte(CIRCLE_HANDLERS + 1, index);
            WR8(ZP->temp01, high);
            by_choice_shim(slot, choice, high, RD16_LH2(ZP->temp00, ZP->temp01));
            return;
        }
    }
    WR8(OBJ->frame[slot], 0x1F);
    if (right) {
        WR8(OBJ->facing_left[slot], 0);
        WR8(OBJ->x_hi[slot], 0);
        WR8(OBJ->x_lo[slot], 0xEE);
        return;
    }
    WR8(OBJ->facing_left[slot], 0x01);
    WR8(OBJ->x_hi[slot], 0);
    WR8(OBJ->x_lo[slot], 0x10);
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
 * Entry: X object, C (it reaches SpeedBySideOfScreen). Exit: no caller reads a register after it.
 */
void RiseAcross088B(uint8_t slot, bool carry)
{
    WR8(OBJ->vy_hi[slot], 0xF8);
    WR8(OBJ->vy_lo[slot], 0);
    (void)SpeedBySideOfScreen(slot, carry);             /* it falls into it */
}

void abi_RiseAcross088B(void)
{
    RiseAcross088B(cpu.x, (cpu.p & P_C) != 0);
}

/*
 * @routine 088B:2AF FallWithRow6_088B
 * @run 70:B2AF
 * @stop B2E1
 * WHAT IT DOES: Falls on list row 6; on the floor stops with its sounds, state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FallWithRow6_088B(uint8_t slot)
{
    FrameStep step;
    AxisMove moved;
    Probe probe;
    uint8_t y;

    y = row_step(slot, 0x06, 0xB2B4, &step);
    jsr_push(0xB2B7);
    moved = ApplyVelocity(slot);
    jsr_pop();
    WR8(ZP->product.mid, 0x04);
    jsr_push(0xB2C0);
    probe = ProbeTerrain(0x09, slot, y, move_carry_shim(moved));
    jsr_pop();
    y = probe.column;
    if ((probe.answer & 0x01) == 0) {
        LeaveWhenOff088B(slot, y);
        return;
    }
    sound(0x54, slot, y, 0xB2C9);
    jsr_push(0xB2CC);
    (void)PlaySoundTwo(slot, y);
    jsr_pop();
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->state[slot], 0x03);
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
 * Entry: X object, Y (the landing probe column). Exit: no caller reads a register after it.
 */
void LeapThenLand088B(uint8_t slot, uint8_t y)
{
    if (RD8(OBJ->substate[slot]) != 0) {
        land(slot, y);
        return;
    }
    jsr_push(0xB385);
    (void)SetTimersOf12To15();
    jsr_pop();
    jsr_push(0xB388);
    (void)SpeedFromRandomRow(slot);
    jsr_pop();
    WR8(OBJ->vy_hi[slot], 0xF6);
    WR8(OBJ->frame[slot], 0x08);
    INC8(OBJ->substate[slot]);
}

void abi_LeapThenLand088B(void)
{
    LeapThenLand088B(cpu.x, cpu.y);
}

/*
 * @routine 088B:3F2 AimAtPlayerAcross088B
 * @run 70:B3F2
 * @stop B454
 * WHAT IT DOES: On list row 14's end aims above the player and takes off, then FlyRow16_088B.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void AimAtPlayerAcross088B(uint8_t slot)
{
    FrameStep step;
    AngleExit aim;
    uint8_t value, angle;
    Sum low, high;

    if (RD8(OBJ->substate[slot]) != 0) {
        FlyRow16_088B(slot);
        return;
    }
    (void)row_step(slot, 0x0E, 0xB3FF, &step);
    if (step != FRAME_LIST_ENDED) {
        return;
    }
    DIFFERENCE(ZP->temp00, ZP->temp01, OBJ->x_lo, OBJ->x_hi, slot);
    DIFFERENCE(ZP->temp02, ZP->temp03, OBJ->y_lo, OBJ->y_hi, slot);
    value = RD8(ZP->temp02);
    low = sub_bytes(value, 0x24, true);
    WR8(ZP->temp02, low.value);
    value = RD8(ZP->temp03);
    high = sub_bytes(value, 0x00, low.carry);
    WR8(ZP->temp03, high.value);
    jsr_push(0xB433);
    aim = AngleFromDelta();
    jsr_pop();
    jsr_push(0xB436);
    angle = ClampAngle088B(aim.a);
    jsr_pop();
    push8(angle);                                       /* PHA around the speed's bytes */
    WR8(ZP->temp01, 0x07);
    WR8(ZP->temp00, 0x00);
    angle = pull8();
    velocity_from(angle, slot, 0xB443);
    value = (uint8_t)(side_of_player(slot, 0xB446) & 0x01);
    WR8(OBJ->facing_left[slot], value);
    sound(0x2D, slot, 0, 0xB450);                       /* the velocity left Y 0 */
    INC8(OBJ->substate[slot]);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FlyRow16_088B(uint8_t slot)
{
    FrameStep step;
    uint8_t y;

    y = row_step(slot, 0x10, 0xB47C, &step);
    move(slot, 0xB47F);
    LeaveWhenOff088B(slot, y);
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
 * Entry: X object, Y (the landing probe column). Exit: no caller reads a register after it.
 */
void LandWithBurst088B(uint8_t slot, uint8_t y)
{
    Mover mover;

    WR8(OBJ->frame[slot], 0x0A);
    WR8(OBJ->work_f[slot], 0x10);
    jsr_push(0xB51E);
    mover = StopOnLanding(0x04, slot, y, false);           /* the carry is not read */
    jsr_pop();
    y = mover.wall.column;
    if ((mover.hits & 0x01) != 0) {
        jsr_push(0xB523);
        (void)StartRow088B_543(slot);
        jsr_pop();
        jsr_push(0xB526);
        y = StartRow088B_55B(slot);
        jsr_pop();
        jsr_push(0xB529);
        ClearStageTimers();
        jsr_pop();
        sound(0x30, slot, y, 0xB52E);
        WR8(OBJ->work_f[slot], 0x28);
        WR8(OBJ->frame[slot], 0x0B);
        WR8(OBJ->work_b[slot], 0x12);
        INC8(OBJ->substate[slot]);
    }
    LeaveWhenOff088B(slot, y);
}

void abi_LandWithBurst088B(void)
{
    LandWithBurst088B(cpu.x, cpu.y);
}

/*
 * @routine 088B:584 HopAtPlayer088B
 * @run 70:B584
 * @stop B5B5
 * WHAT IT DOES: Hops toward the player, then LandWithRow4_088B's landing.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y (it reaches the sound and the landing probe). Exit: no caller reads a register after it.
 */
void HopAtPlayer088B(uint8_t slot, uint8_t y)
{
    uint8_t index, value;

    if (RD8(OBJ->substate[slot]) != 0) {
        land(slot, y);
        return;
    }
    sound(0x9B, slot, y, 0xB591);
    index = (uint8_t)((side_of_player(slot, 0xB594) & 0x01) << 1);
    value = table_byte(HOP_SPEEDS + 1, index);
    WR8(OBJ->vx_hi[slot], value);
    value = table_byte(HOP_SPEEDS, index);
    WR8(OBJ->vx_lo[slot], value);
    WR8(OBJ->vy_hi[slot], 0xFE);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->frame[slot], 0x07);
    INC8(OBJ->substate[slot]);
}

void abi_HopAtPlayer088B(void)
{
    HopAtPlayer088B(cpu.x, cpu.y);
}

/*
 * @routine 0B4C:4CC SoundAndArmourFrom5_0B4C
 * @run 70:BCCC
 * @stop BCDB
 * WHAT IT DOES: From a hit of 5: sound $11 and OBJ_INVULN_TIMER 6.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, A a count, Y (it reaches the sound). Exit: no caller reads a register after it.
 */
void SoundAndArmourFrom5_0B4C(uint8_t slot, uint8_t count, uint8_t y)
{
    if (count < 0x05) {
        return;
    }
    sound(0x11, slot, y, 0xBCD5);
    WR8(OBJ->invuln_timer[slot], 0x06);
}

void abi_SoundAndArmourFrom5_0B4C(void)
{
    SoundAndArmourFrom5_0B4C(cpu.x, cpu.a, cpu.y);
}

/*
 * @routine 0B4C:4A2 ListThenState5_0B4C
 * @run 70:BCA2
 * @stop BCC3
 * WHAT IT DOES: Plays the list at $BCC3; at its end state 5.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ListThenState5_0B4C(uint8_t slot)
{
    uint8_t y = 0;

    WR8(OBJ->work_a[slot], 0x04);
    jsr_push(0xBCAA);
    SoundAndArmourFrom5_0B4C(slot, 0x04, 0);            /* A is the 4 just stored: under 5, so no sound and no Y */
    jsr_pop();
    if (step_list_high_first(slot, ARMOUR_LIST, &y, 0xBCB5) != FRAME_LIST_ENDED) {
        return;
    }
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x05);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void WaterLineAtFrame26_0E0B(uint8_t slot)
{
    uint8_t index, value;

    if (RD8(OBJ->frame[slot]) != 0x26) {
        water_off();
        return;
    }
    index = (uint8_t)((RD8(OBJ->work_f[slot]) & 0x07) << 1);
    value = table_byte(WATER_LINES, index);
    wr8(RasterWaterWanted, value);
    value = table_byte(WATER_LINES + 1, index);
    wr8(LevelYHi, value);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void DripShootAndWater0E0B(uint8_t slot)
{
    FrameStep step;
    uint8_t y = 0;

    jsr_push(0xB608);
    DripAtFrame26_0E0B(slot);
    jsr_pop();
    jsr_push(0xB60B);
    WaterLineAtFrame26_0E0B(slot);
    jsr_pop();
    step = step_list(slot, SHOOT_LIST, &y, 0xB616);
    if (step == FRAME_LIST_ENDED) {
        water_off();
        WR8(OBJ->state[slot], 0x05);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->anim_step[slot]) != 0x04) {
        return;                                         /* a branch to an RTS of ListShootAtFrame3B_0E0B */
    }
    clear_slot(WATER_SLOT_PIECE, 0xB626);
    start_at_place(0x25, slot, WATER_SLOT_PIECE, 0xB62B);
    WR8(OBJ->start_arg[WATER_SLOT_PIECE], 0x01);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void CountThenRasterOff0E0B(uint8_t slot)
{
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    WR8(ZP->raster_arg, 0);
    WR8(ZP->raster_effect, 0);
    WR8(OBJ->work_d[slot], 0xB0);
    INC8(OBJ->substate[slot]);
}

void abi_CountThenRasterOff0E0B(void)
{
    CountThenRasterOff0E0B(cpu.x);
}
