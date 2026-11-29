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
#include "calls_b45.h"
#include "calls_lift_c.h"
#include "leaf_b2.h"
#include "stage_loose_s_c.h"
#include "calls_b37.h"
#include "calls_b43.h"
#include "common_objects.h"

enum {
    RIPPLE_COLUMNS = 0x17, RIPPLE_HALF = 0x58, RIPPLE_WIDTH = 0xB8,
    BUMPS = 0xD8F7, RAISED = 0xD90F, TIMERS = 0xD927,
    CELLS_UP = 0xD5F6, CELLS_DOWN = 0xD5C8,
    POINT_X_LO = 0xD4FC, POINT_X_HI = 0xD513, POINT_Y_LO = 0xD52A, POINT_Y_HI = 0xD541,
    RIPPLE_COLUMNS_B = 0x14, RIPPLE_HALF_B = 0x4C, RIPPLE_WIDTH_B = 0x98,
    BUMPS_B = 0xD93F, RAISED_B = 0xD957, TIMERS_B = 0xD96F,
    CELLS_UP_B = 0xD825, CELLS_DOWN_B = 0xD7FD,
    POINT_X_LO_B = 0xD7AD, POINT_X_HI_B = 0xD7C1, POINT_Y_LO_B = 0xD7D5, POINT_Y_HI_B = 0xD7E9,
    RISE_COUNT = 0x08,
    WALK_LIST = 0xD81A, WALK_SPEEDS = 0xD869, WALK_CHOICES = 0xD8D2, FACING_SPEEDS = 0xD8E2,
    SPAWN_LIST = 0xD90E, BOUNCE_SPEEDS = 0xD94A, DRAG_STEPS = 0xD9B0,
    HOP_VX = 0xBB87, PAST_LIST = 0xBBBD,
    SUBSTATE_HANDLERS = 0xB592
};

/* INC and DEC of a byte of the overlay. */
static void bump(uint16_t at)
{
    wr8(at, (uint8_t)(rd8(at) + 1));
}

/* When the player stands on the columns (RichterColumnHit), the three to five columns under them are bumped and the
 * player goes two dots down. */
static void ripple(uint8_t slot, uint16_t bumps, uint8_t half, uint8_t width, uint8_t columns)
{
    uint8_t hit, high, column, player, mine;

    hit = rd8(RichterColumnHit);
    hit |= rd8(RichterColumnHit + 1);
    hit |= rd8(RichterColumnHit + 2);
    if (hit == 0) {
        return;
    }
    if ((RD8(OBJ->y_lo[0]) & 0x80) != 0) {
        return;
    }
    high = RD8(OBJ->y_hi[0]);
    high |= RD8(OBJ->y_hi[slot]);
    high |= RD8(OBJ->x_hi[slot]);
    if (high != 0) {
        return;
    }
    player = RD8(OBJ->x_lo[0]);
    mine = RD8(OBJ->x_lo[slot]);
    column = (uint8_t)(player - mine + half);
    if (column >= width) {
        return;
    }
    column >>= 3;
    bump((uint16_t)(bumps + column));
    INC8(OBJ->y_lo[0]);
    INC8(OBJ->y_lo[0]);
    column--;
    if ((column & 0x80) == 0) {
        bump((uint16_t)(bumps + column));
    }
    column = (uint8_t)(column + 2);
    if (column >= columns) {
        return;
    }
    bump((uint16_t)(bumps + column));
    column++;
    if (column >= columns) {
        return;
    }
    bump((uint16_t)(bumps + column));
}

/* A column's point from the object in zRichterObject by four byte tables, into zTemp00-03. */
static void column_point(uint8_t column, uint16_t x_lo, uint16_t x_hi, uint16_t y_lo, uint16_t y_hi)
{
    uint8_t object, place;
    Sum low, high;

    object = rd8(zRichterObject);
    place = RD8(OBJ->x_lo[object]);
    low = add_bytes(place, table_byte(x_lo, column), false);
    WR8(ZP->temp00, low.value);
    place = RD8(OBJ->x_hi[object]);
    high = add_bytes(place, table_byte(x_hi, column), low.carry);
    WR8(ZP->temp01, high.value);
    place = RD8(OBJ->y_lo[object]);
    low = add_bytes(place, table_byte(y_lo, column), false);
    WR8(ZP->temp02, low.value);
    place = RD8(OBJ->y_hi[object]);
    high = add_bytes(place, table_byte(y_hi, column), low.carry);
    WR8(ZP->temp03, high.value);
}

/* The tile address of the point just taken and the column's cell word drawn there (a tail jump). */
static void draw_column(uint8_t column, uint16_t words, uint16_t ret_address)
{
    uint8_t index, value;

    jsr_push(ret_address);
    ScreenTileAddress0ECB();
    jsr_pop();
    index = (uint8_t)(column << 1);
    value = table_byte(words, index);
    WR8(ZP->temp00, value);
    value = table_byte((uint16_t)(words + 1), index);
    WR8(ZP->temp01, value);
    DrawColumnCell0ECB(column);
}

/* A column's counters: raised at its first bump, lowered after 8 counts without one. */
static void column_step(uint8_t column, uint16_t bumps, uint16_t raised, uint16_t timers,
                        void (*up)(uint8_t), uint16_t ret_up, void (*down)(uint8_t), uint16_t ret_down)
{
    uint8_t count;

    if (rd8((uint16_t)(raised + column)) == 0) {
        if (rd8((uint16_t)(bumps + column)) == 0) {
            return;
        }
        jsr_push(ret_up);
        up(column);
        jsr_pop();
        wr8((uint16_t)(timers + column), RISE_COUNT);
        bump((uint16_t)(raised + column));
        return;
    }
    if (rd8((uint16_t)(bumps + column)) != 0) {
        return;
    }
    count = (uint8_t)(rd8((uint16_t)(timers + column)) - 1);
    wr8((uint16_t)(timers + column), count);
    if (count != 0) {
        return;
    }
    jsr_push(ret_down);
    down(column);
    jsr_pop();
    wr8((uint16_t)(raised + column), 0);
}

static void step_columns(void (*step)(uint8_t), uint16_t ret, uint16_t bumps, uint8_t columns)
{
    uint8_t column = 0;

    do {
        jsr_push(ret);
        step(column);
        jsr_pop();
        wr8((uint16_t)(bumps + column), 0);
        column++;
    } while (column != columns);
}

static void zero_speeds(uint8_t slot)
{
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
}

/* JMP (zTemp00) to a handler, with the registers the table lookup leaves: A its high byte, Y the word index, C the
 * bit the index's shift lost. */
static void by_substate_shim(uint8_t slot, uint8_t substate, uint8_t high, uint16_t target)
{
    cpu.x = slot;
    cpu.y = (uint8_t)(substate << 1);
    cpu.a = high;
    abi_nz(high);
    abi_flag(P_C, (substate & 0x80) != 0);
    run_routine(target);
}

/* A random delay of at least 192 counts (or exactly that, for value 0). */
static void set_delay(uint8_t slot, uint8_t value)
{
    WR8(OBJ->work_d[slot], (uint8_t)(value | 0xC0));
}

/*
 * @routine 0ECB:400 OnToD409_0ECB
 * @run 74:D400
 * @stop D403
 * WHAT IT DOES: A jump on to the code at $D409.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry and exit: the target's.
 */
void OnToD409_0ECB(void)
{
    run_routine(0xD409);                                /* a JMP: the registers go through */
}

void abi_OnToD409_0ECB(void)
{
    OnToD409_0ECB();
}

/*
 * @routine 0ECB:406 OnToD987_0ECB
 * @run 74:D406
 * @stop D409
 * WHAT IT DOES: A jump on to the code at $D987.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry and exit: the target's.
 */
void OnToD987_0ECB(void)
{
    run_routine(0xD987);                                /* a JMP: the registers go through */
}

void abi_OnToD987_0ECB(void)
{
    OnToD987_0ECB();
}

/*
 * @routine 0ECB:429 RippleUnderPlayer0ECB
 * @run 74:D429
 * @stop D477
 * WHAT IT DOES: The player standing on the 23 columns bumps the counters of those under it and sinks 2 dots.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void RippleUnderPlayer0ECB(uint8_t slot)
{
    ripple(slot, BUMPS, RIPPLE_HALF, RIPPLE_WIDTH, RIPPLE_COLUMNS);
}

void abi_RippleUnderPlayer0ECB(void)
{
    RippleUnderPlayer0ECB(cpu.x);
}

/*
 * @routine 0ECB:6DA RippleUnderPlayerB0ECB
 * @run 74:D6DA
 * @stop D728
 * WHAT IT DOES: The player standing on the 20 columns bumps the counters of those under it and sinks 2 dots.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void RippleUnderPlayerB0ECB(uint8_t slot)
{
    ripple(slot, BUMPS_B, RIPPLE_HALF_B, RIPPLE_WIDTH_B, RIPPLE_COLUMNS_B);
}

void abi_RippleUnderPlayerB0ECB(void)
{
    RippleUnderPlayerB0ECB(cpu.x);
}

/*
 * @routine 0ECB:477 StepColumns0ECB
 * @run 74:D477
 * @stop D484
 * WHAT IT DOES: ColumnStep0ECB for each of the 23 columns, clearing its bumps.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: nothing. Exit: no caller reads a register after it.
 */
void StepColumns0ECB(void)
{
    step_columns(ColumnStep0ECB, 0xD47B, BUMPS, RIPPLE_COLUMNS);
}

void abi_StepColumns0ECB(void)
{
    StepColumns0ECB();
}

/*
 * @routine 0ECB:728 StepColumnsB0ECB
 * @run 74:D728
 * @stop D735
 * WHAT IT DOES: ColumnStepB0ECB for each of the 20 columns, clearing its bumps.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: nothing. Exit: no caller reads a register after it.
 */
void StepColumnsB0ECB(void)
{
    step_columns(ColumnStepB0ECB, 0xD72C, BUMPS_B, RIPPLE_COLUMNS_B);
}

void abi_StepColumnsB0ECB(void)
{
    StepColumnsB0ECB();
}

/*
 * @routine 0ECB:484 ColumnStep0ECB
 * @run 74:D484
 * @stop D4AB
 * WHAT IT DOES: Column X: drawn pressed when first bumped, and again 8 counts after the bumps stop.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X the column. Exit: X kept; no caller reads more.
 */
void ColumnStep0ECB(uint8_t column)
{
    column_step(column, BUMPS, RAISED, TIMERS, ColumnUp0ECB, 0xD491, ColumnDown0ECB, 0xD4A7);
}

void abi_ColumnStep0ECB(void)
{
    ColumnStep0ECB(cpu.x);
}

/*
 * @routine 0ECB:735 ColumnStepB0ECB
 * @run 74:D735
 * @stop D75C
 * WHAT IT DOES: Column X: drawn pressed when first bumped, and again 8 counts after the bumps stop.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X the column. Exit: X kept; no caller reads more.
 */
void ColumnStepB0ECB(uint8_t column)
{
    column_step(column, BUMPS_B, RAISED_B, TIMERS_B, ColumnUpB0ECB, 0xD742, ColumnDownB0ECB, 0xD758);
}

void abi_ColumnStepB0ECB(void)
{
    ColumnStepB0ECB(cpu.x);
}

/*
 * @routine 0ECB:4C1 ColumnUp0ECB
 * @run 74:D4C1
 * @stop D4D7
 * WHAT IT DOES: Column X's cell with the word of the table at $D5F6.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X the column. Exit: X kept; no caller reads more.
 */
void ColumnUp0ECB(uint8_t column)
{
    jsr_push(0xD4C4);
    ColumnPoint0ECB(column);
    jsr_pop();
    draw_column(column, CELLS_UP, 0xD4C7);
}

void abi_ColumnUp0ECB(void)
{
    ColumnUp0ECB(cpu.x);
}

/*
 * @routine 0ECB:4AB ColumnDown0ECB
 * @run 74:D4AB
 * @stop D4C1
 * WHAT IT DOES: Column X's cell with the word of the table at $D5C8.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X the column. Exit: X kept; no caller reads more.
 */
void ColumnDown0ECB(uint8_t column)
{
    jsr_push(0xD4AE);
    ColumnPoint0ECB(column);
    jsr_pop();
    draw_column(column, CELLS_DOWN, 0xD4B1);
}

void abi_ColumnDown0ECB(void)
{
    ColumnDown0ECB(cpu.x);
}

/*
 * @routine 0ECB:772 ColumnUpB0ECB
 * @run 74:D772
 * @stop D788
 * WHAT IT DOES: Column X's cell with the word of the table at $D825.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X the column. Exit: X kept; no caller reads more.
 */
void ColumnUpB0ECB(uint8_t column)
{
    jsr_push(0xD775);
    ColumnPointB0ECB(column);
    jsr_pop();
    draw_column(column, CELLS_UP_B, 0xD778);
}

void abi_ColumnUpB0ECB(void)
{
    ColumnUpB0ECB(cpu.x);
}

/*
 * @routine 0ECB:75C ColumnDownB0ECB
 * @run 74:D75C
 * @stop D772
 * WHAT IT DOES: Column X's cell with the word of the table at $D7FD.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X the column. Exit: X kept; no caller reads more.
 */
void ColumnDownB0ECB(uint8_t column)
{
    jsr_push(0xD75F);
    ColumnPointB0ECB(column);
    jsr_pop();
    draw_column(column, CELLS_DOWN_B, 0xD762);
}

void abi_ColumnDownB0ECB(void)
{
    ColumnDownB0ECB(cpu.x);
}

/*
 * @routine 0ECB:4D7 ColumnPoint0ECB
 * @run 74:D4D7
 * @stop D4FC
 * WHAT IT DOES: Column X's screen point from the object's place.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X the column. Exit: X kept; no caller reads more.
 */
void ColumnPoint0ECB(uint8_t column)
{
    column_point(column, POINT_X_LO, POINT_X_HI, POINT_Y_LO, POINT_Y_HI);
}

void abi_ColumnPoint0ECB(void)
{
    ColumnPoint0ECB(cpu.x);
}

/*
 * @routine 0ECB:788 ColumnPointB0ECB
 * @run 74:D788
 * @stop D7AD
 * WHAT IT DOES: Column X's screen point from the object's place.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X the column. Exit: X kept; no caller reads more.
 */
void ColumnPointB0ECB(uint8_t column)
{
    column_point(column, POINT_X_LO_B, POINT_X_HI_B, POINT_Y_LO_B, POINT_Y_HI_B);
}

void abi_ColumnPointB0ECB(void)
{
    ColumnPointB0ECB(cpu.x);
}

/*
 * @routine 0EC0:023 StopAtWall0EC0
 * @run 71:D823
 * @stop D842
 * WHAT IT DOES: Without a floor ahead stops in state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y and C (they reach the terrain probe). Exit: no caller reads a register after it.
 */
void StopAtWall0EC0(uint8_t slot, uint8_t y, bool carry)
{
    Probe probe;

    WR8(ZP->product.mid, 0x0A);
    jsr_push(0xD82C);
    probe = ProbeTerrain(0x2B, slot, y, carry);
    jsr_pop();
    if ((probe.answer & 0x01) != 0) {
        return;
    }
    zero_speeds(slot);
    WR8(OBJ->state[slot], 0x03);
}

void abi_StopAtWall0EC0(void)
{
    StopAtWall0EC0(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 0EC0:042 WalkUntilCount0EC0
 * @run 71:D842
 * @stop D869
 * WHAT IT DOES: Walks while the list plays; after OBJ_WORK_E, ChooseAfterWalk0EC0.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void WalkUntilCount0EC0(uint8_t slot)
{
    AxisMove moved;
    uint8_t y = 0, index, value;

    (void)step_list(slot, WALK_LIST, &y, 0xD84D);
    if (DEC8(OBJ->work_e[slot]) == 0) {
        ChooseAfterWalk0EC0(slot);
        return;
    }
    index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    value = table_byte(WALK_SPEEDS + 1, index);
    WR8(OBJ->vx_hi[slot], value);
    value = table_byte(WALK_SPEEDS, index);
    WR8(OBJ->vx_lo[slot], value);
    jsr_push(0xD866);
    moved = ApplyVelocityX(slot);
    jsr_pop();
    StopAtWall0EC0(slot, index, move_carry_shim(moved));
}

void abi_WalkUntilCount0EC0(void)
{
    WalkUntilCount0EC0(cpu.x);
}

/*
 * @routine 0EC0:06D ChooseAfterWalk0EC0
 * @run 71:D86D
 * @stop D8C0
 * WHAT IT DOES: Faces the player and by chance goes to state 6, state 4 or leaps.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ChooseAfterWalk0EC0(uint8_t slot)
{
    uint8_t side, choice;

    side = (uint8_t)(side_of_player(slot, 0xD870) & 0x01);
    WR8(OBJ->facing_left[slot], side);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    choice = table_byte(WALK_CHOICES, random_byte(0xD87E) >> 4);
    if (choice == 0) {
        WR8(OBJ->state[slot], 0x06);
        return;
    }
    if (choice == 1) {
        WR8(OBJ->state[slot], 0x04);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    WR8(OBJ->vy_hi[slot], 0xFE);
    WR8(OBJ->vy_lo[slot], 0x00);
    WR8(OBJ->hitbox_half_w[slot], 0x16);
    WR8(OBJ->hitbox_half_h[slot], 0x08);
    WR8(OBJ->frame[slot], 0x61);
    WR8(OBJ->work_k[slot], 0);
    WR8(OBJ->state[slot], 0x07);
    WR8(OBJ->substate[slot], 0);
    SpeedByFacing0EC0(slot);                            /* it falls into it */
}

void abi_ChooseAfterWalk0EC0(void)
{
    ChooseAfterWalk0EC0(cpu.x);
}

/*
 * @routine 0EC0:0C0 SpeedByFacing0EC0
 * @run 71:D8C0
 * @stop D8D2
 * WHAT IT DOES: Takes the X speed by the facing.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void SpeedByFacing0EC0(uint8_t slot)
{
    uint8_t index, value;

    index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    value = table_byte(FACING_SPEEDS + 1, index);
    WR8(OBJ->vx_hi[slot], value);
    value = table_byte(FACING_SPEEDS, index);
    WR8(OBJ->vx_lo[slot], value);
}

void abi_SpeedByFacing0EC0(void)
{
    SpeedByFacing0EC0(cpu.x);
}

/*
 * @routine 0EC0:0E6 ListSpawnThenState4_0EC0
 * @run 71:D8E6
 * @stop D90E
 * WHAT IT DOES: Plays the list at $D90E; at its end starts a kind $41 and goes to state 4.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y (it reaches the terrain probe). Exit: no caller reads a register after it.
 */
void ListSpawnThenState4_0EC0(uint8_t slot, uint8_t y)
{
    FrameStep step;
    uint8_t to, value;
    bool carry;

    step = step_list(slot, SPAWN_LIST, &y, 0xD8F1);
    carry = step == FRAME_CHANGED;
    if (step == FRAME_LIST_ENDED) {
        carry = find_slot(FindFreeSlotFrom30, &to, 0xD8F6);
        if (carry) {
            start_at_place(0x41, slot, to, 0xD8FD);
            value = RD8(OBJ->facing_left[slot]);
            WR8(OBJ->facing_left[to], value);
        }
        WR8(OBJ->state[slot], 0x04);
        WR8(OBJ->substate[slot], 0);
        y = to;
    }
    StopAtWall0EC0(slot, y, carry);
}

void abi_ListSpawnThenState4_0EC0(void)
{
    ListSpawnThenState4_0EC0(cpu.x, cpu.y);
}

/*
 * @routine 0EC0:11B BounceThenSlide0EC0
 * @run 71:D91B
 * @stop D94A
 * WHAT IT DOES: Bounces twice on landing, then SlideToStop0EC0.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y (the landing probe column). Exit: no caller reads a register after it.
 */
void BounceThenSlide0EC0(uint8_t slot, uint8_t y)
{
    Mover mover;
    uint8_t index, value;

    if (RD8(OBJ->substate[slot]) != 0) {
        SlideToStop0EC0(slot);
        return;
    }
    jsr_push(0xD925);
    mover = StopOnLanding(0x0C, slot, y, false);           /* the carry is not read */
    jsr_pop();
    if ((mover.hits & 0x01) == 0) {
        return;
    }
    jsr_push(0xD92A);
    SpeedByFacing0EC0(slot);
    jsr_pop();
    if (RD8(OBJ->work_k[slot]) >= 0x02) {
        INC8(OBJ->substate[slot]);
        return;
    }
    index = (uint8_t)(RD8(OBJ->work_k[slot]) << 1);
    value = table_byte(BOUNCE_SPEEDS + 1, index);
    WR8(OBJ->vy_hi[slot], value);
    value = table_byte(BOUNCE_SPEEDS, index);
    WR8(OBJ->vy_lo[slot], value);
    INC8(OBJ->work_k[slot]);
}

void abi_BounceThenSlide0EC0(void)
{
    BounceThenSlide0EC0(cpu.x, cpu.y);
}

/*
 * @routine 0EC0:14E SlideToStop0EC0
 * @run 71:D94E
 * @stop D9B0
 * WHAT IT DOES: Slows by the facing; stops in state 3 at a wall, at 0 speed or off a ledge.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void SlideToStop0EC0(uint8_t slot)
{
    Mover mover;
    uint8_t index, speed;
    Sum low, high;

    index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    speed = RD8(OBJ->vx_lo[slot]);
    low = add_bytes(speed, table_byte(DRAG_STEPS, index), false);
    WR8(OBJ->vx_lo[slot], low.value);
    speed = RD8(OBJ->vx_hi[slot]);
    high = add_bytes(speed, table_byte(DRAG_STEPS + 1, index), low.carry);
    WR8(OBJ->vx_hi[slot], high.value);
    if ((uint8_t)(high.value | RD8(OBJ->vx_lo[slot])) != 0) {
        jsr_push(0xD970);
        mover = MoveAndLand(0x0C, slot, index, false);     /* the carry is not read */
        jsr_pop();
        if ((mover.hits & 0x02) == 0) {
            if ((mover.hits & 0x01) != 0) {
                return;
            }
            zero_speeds(slot);
            WR8(OBJ->state[slot], 0x03);
            WR8(OBJ->substate[slot], 0);
            return;
        }
    }
    restart_animation(slot);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0xFD);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->hitbox_half_w[slot], 0x0C);
    WR8(OBJ->hitbox_half_h[slot], 0x10);
    WR8(OBJ->state[slot], 0x03);
}

void abi_SlideToStop0EC0(void)
{
    SlideToStop0EC0(cpu.x);
}

/*
 * @routine 0F6B:6D4 SevenFromFrame2_0F6B
 * @run 70:B6D4
 * @stop B70A
 * WHAT IT DOES: After 128 counts at frame 2: sound $19 and seven kind $B1 pieces in slots $11-$17.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void SevenFromFrame2_0F6B(uint8_t slot)
{
    uint8_t y, to, value;

    jsr_push(0xB6D7);
    y = ListThenScatter0F6B(slot);
    jsr_pop();
    INC8(OBJ->work_e[slot]);
    if ((RD8(OBJ->work_e[slot]) & 0x80) == 0) {
        return;
    }
    if (RD8(OBJ->frame[slot]) != 0x02) {
        return;
    }
    sound(0x19, slot, y, 0xB6EB);
    WR8(ZP->temp00, 0);
    to = 0x11;
    do {
        clear_slot(to, 0xB6F2);
        start_at_place(0xB1, slot, to, 0xB6F7);
        value = RD8(ZP->temp00);
        WR8(OBJ->start_arg[to], value);
        INC8(ZP->temp00);
        to++;
    } while (to != 0x18);
    WR8(OBJ->frame[slot], 0);
    INC8(OBJ->substate[slot]);
}

void abi_SevenFromFrame2_0F6B(void)
{
    SevenFromFrame2_0F6B(cpu.x);
}

/*
 * @routine 10CC:29C SideOfLevelEnds10CC
 * @run 70:BA9C
 * @stop BAF9
 * WHAT IT DOES: OBJ_WORK_O the half and OBJ_WORK_N how near the object is to the level ends at screens 4 and 5.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void SideOfLevelEnds10CC(uint8_t slot)
{
    uint8_t place, screen, side;
    Sum low, high;

    place = RD8(OBJ->x_lo[slot]);
    low = add_bytes(place, rd8(ScrollXLo), false);
    WR8(ZP->temp00, low.value);
    place = RD8(OBJ->x_hi[slot]);
    high = add_bytes(place, rd8(ScrollXHiScreen), low.carry);
    WR8(ZP->temp01, high.value);
    screen = high.value;
    if (screen >= 0x05) {
        WR8(OBJ->work_o[slot], 0x01);
        side = RD8(ZP->temp00) >= 0x20 ? 2 : 1;
    } else if (screen < 0x04) {
        WR8(OBJ->work_o[slot], 0);
        side = RD8(ZP->temp00) < 0xE0 ? 2 : 1;
    } else if ((RD8(ZP->temp00) & 0x80) != 0) {
        WR8(OBJ->work_o[slot], 0x01);
        side = RD8(ZP->temp00) < 0xE0 ? 0 : 1;
    } else {
        WR8(OBJ->work_o[slot], 0);
        side = RD8(ZP->temp00) >= 0x20 ? 0 : 1;
    }
    WR8(OBJ->work_n[slot], side);
}

void abi_SideOfLevelEnds10CC(void)
{
    SideOfLevelEnds10CC(cpu.x);
}

/*
 * @routine 10CC:35F TurnHop10CC
 * @run 70:BB5F
 * @stop BB87
 * WHAT IT DOES: Halves OBJ_WORK_F and hops by the facing.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void TurnHop10CC(uint8_t slot)
{
    uint8_t index, value;

    LSR8(OBJ->work_f[slot]);
    restart_animation(slot);
    index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    value = table_byte(HOP_VX, index);
    WR8(OBJ->vx_lo[slot], value);
    value = table_byte(HOP_VX + 1, index);
    WR8(OBJ->vx_hi[slot], value);
    WR8(OBJ->vy_hi[slot], 0xFE);
    WR8(OBJ->vy_lo[slot], 0x40);
    INC8(OBJ->substate[slot]);
}

void abi_TurnHop10CC(void)
{
    TurnHop10CC(cpu.x);
}

/*
 * @routine 10CC:38F LandUnlessPast10CC
 * @run 70:BB8F
 * @stop BBBD
 * WHAT IT DOES: Past the level's end substate 4; else lands playing its list, then substate 1.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y (it reaches the landing probe). Exit: no caller reads a register after it.
 */
void LandUnlessPast10CC(uint8_t slot, uint8_t y)
{
    Mover mover;

    jsr_push(0xBB92);
    SideOfLevelEnds10CC(slot);
    jsr_pop();
    if (RD8(OBJ->work_n[slot]) == 0x02) {
        WR8(OBJ->substate[slot], 0x04);
        return;
    }
    (void)step_list(slot, PAST_LIST, &y, 0xBBAA);
    jsr_push(0xBBAF);
    mover = StopOnLanding(0x04, slot, y, false);           /* the carry is not read */
    jsr_pop();
    if ((mover.hits & 0x01) == 0) {
        return;
    }
    restart_animation(slot);
    WR8(OBJ->substate[slot], 0x01);
}

void abi_LandUnlessPast10CC(void)
{
    LandUnlessPast10CC(cpu.x, cpu.y);
}

/*
 * @routine 13ED:0CB ResetKernelWords13ED
 * @run 6B:80CB
 * @stop 80E8
 * WHAT IT DOES: With $35 set: clears the random words and counters and sets $7E-$7F to $C64B.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: nothing. Exit: no caller reads a register after it.
 */
void ResetKernelWords13ED(void)
{
    if (rd8(zGameRunning) == 0) {
        return;
    }
    wr8(zRandom0, 0);
    wr8(zRandom1, 0);
    wr8(zRandom2, 0);
    wr8(zRandom3, 0);
    wr8(zWaveCounter, 0);
    wr8(zFrameTick, 0);
    wr8(zDemoPadLast, 0);
    wr8(zDemoPadFrames, 0);
    wr8(zScriptPtr, 0x4B);
    wr8(zScriptPtrHi, 0xC6);
}

void abi_ResetKernelWords13ED(void)
{
    ResetKernelWords13ED();
}

/*
 * @routine 13FB:3DA LimitThenSink13FB
 * @run 70:B3DA
 * @stop B3FF
 * WHAT IT DOES: Holds the scroll limit; after OBJ_WORK_E sets raster effect $0B and sinks.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LimitThenSink13FB(uint8_t slot)
{
    wr8(ScrollXMaxHi, 0x03);
    wr8(ScrollXMaxLo, 0x80);
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    WR8(ZP->raster_effect, 0x0B);
    WR8(ZP->raster_arg, 0xBF);
    WR8(OBJ->vy_hi[slot], 0x01);
    WR8(OBJ->vy_lo[slot], 0x00);
    INC8(OBJ->substate[slot]);
}

void abi_LimitThenSink13FB(void)
{
    LimitThenSink13FB(cpu.x);
}

/*
 * @routine 13FB:57D BySubstate13FB
 * @run 70:B57D
 * @stop B592
 * WHAT IT DOES: The substate's handler.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void BySubstate13FB(uint8_t slot)
{
    uint8_t substate, index, low, high;

    WR8(OBJ->work_l[slot], 0);
    substate = RD8(OBJ->substate[slot]);
    index = (uint8_t)(substate << 1);
    low = table_byte(SUBSTATE_HANDLERS, index);
    WR8(ZP->temp00, low);
    high = table_byte(SUBSTATE_HANDLERS + 1, index);
    WR8(ZP->temp01, high);
    by_substate_shim(slot, substate, high, RD16_LH2(ZP->temp00, ZP->temp01));
}

void abi_BySubstate13FB(void)
{
    BySubstate13FB(cpu.x);
}

/*
 * @routine 13FC:793 HideThenWait13FC
 * @run 70:BF93
 * @stop BFA5
 * WHAT IT DOES: Hit box off, OBJ_WORK_I 192, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void HideThenWait13FC(uint8_t slot)
{
    WR8(OBJ->hitbox_on[slot], 0);
    restart_animation(slot);
    WR8(OBJ->work_i[slot], 0xC0);
    INC8(OBJ->substate[slot]);
}

void abi_HideThenWait13FC(void)
{
    HideThenWait13FC(cpu.x);
}

/*
 * @routine 13FD:458 TimedCry13FD
 * @run 71:C458
 * @stop C49A
 * WHAT IT DOES: Once loaded takes a random delay; as it runs out a script and sound $4F; every frame a list on channel 4 by the scroll.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void TimedCry13FD(uint8_t slot)
{
    uint8_t state, value, script, nz;
    bool carry;

    state = RD8(OBJ->state[slot]);
    if (state == 0) {
        (void)LoadObjectRecord(slot, &nz, &carry);      /* a tail jump */
        return;
    }
    if (state == 1) {
        INC8(OBJ->state[slot]);
        value = rd8(zCharacter);
        if (value != 0) {
            value = random_byte(0xC46D);
        }
        set_delay(slot, value);
        return;
    }
    if (RD8(ZP->field83) == 0 && DEC8(OBJ->work_d[slot]) == 0) {
        push8(slot);                                    /* PHX around the script's start, X its slot */
        jsr_push(0xC484);
        script = StartScriptSlotKind1(0x89, 0x05);
        jsr_pop();
        (void)pull8();
        sound(0x4F, slot, script, 0xC48A);              /* Y: the script the start leaves there */
        jsr_push(0xC48C);                               /* a BSR into the delay's code above */
        set_delay(slot, random_byte(0xC46D));
        jsr_pop();
    }
    value = (uint8_t)((rd8(ScrollXLo) >> 1) & 0x07);
    push8(slot);                                        /* PHX around the list's start, X its channel */
    jsr_push(0xC498);
    (void)StartListChannelKind3(value, 0x04);
    jsr_pop();
    (void)pull8();
}

void abi_TimedCry13FD(void)
{
    TimedCry13FD(cpu.x);
}

/*
 * @routine 16CB:7A3 ThenLaunch16CB
 * @run 70:B7A3
 * @stop B7C3
 * WHAT IT DOES: Runs $B82E; after OBJ_WORK_D launches and steps the state.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y (it reaches the sound in DripAbove16CC). Exit: no caller reads a register after it.
 */
void ThenLaunch16CB(uint8_t slot, uint8_t y)
{
    jsr_push(0xB7A6);
    DripAbove16CC(slot, y);
    jsr_pop();
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    WR8(OBJ->vx_hi[slot], 0x02);
    WR8(OBJ->vx_lo[slot], 0x00);
    WR8(OBJ->vy_hi[slot], 0xFD);
    WR8(OBJ->vy_lo[slot], 0xC0);
    INC8(OBJ->state[slot]);
}

void abi_ThenLaunch16CB(void)
{
    ThenLaunch16CB(cpu.x, cpu.y);
}

/*
 * @routine 18DB:3E8 RestartWithSlot18Step7_18DB
 * @run 70:B3E8
 * @stop B3F9
 * WHAT IT DOES: At step 7 of slot $18's list restarts.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void RestartWithSlot18Step7_18DB(uint8_t slot)
{
    uint8_t step = RD8(OBJ->anim_step[0x18]);

    if (step == 0 || step != 0x07) {
        return;
    }
    WR8(OBJ->frame[slot], 0);
    WR8(OBJ->substate[slot], 0);
}

void abi_RestartWithSlot18Step7_18DB(void)
{
    RestartWithSlot18Step7_18DB(cpu.x);
}

/*
 * @routine 18DC:0DF CountRoundsThenState6_18DC
 * @run 70:B8DF
 * @stop B900
 * WHAT IT DOES: Three rounds of substate 2, then state 6.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void CountRoundsThenState6_18DC(uint8_t slot)
{
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    INC8(OBJ->work_i[slot]);
    if (RD8(OBJ->work_i[slot]) < 0x03) {
        WR8(OBJ->substate[slot], 0x02);
        return;
    }
    WR8(OBJ->work_j[slot], 0);
    WR8(OBJ->state[slot], 0x06);
    WR8(OBJ->substate[slot], 0);
}

void abi_CountRoundsThenState6_18DC(void)
{
    CountRoundsThenState6_18DC(cpu.x);
}

/*
 * @routine 18DC:190 CountThenState6_18DC
 * @run 70:B990
 * @stop B9A1
 * WHAT IT DOES: After OBJ_WORK_E state 6.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void CountThenState6_18DC(uint8_t slot)
{
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    WR8(OBJ->work_j[slot], 0);
    WR8(OBJ->state[slot], 0x06);
    WR8(OBJ->substate[slot], 0);
}

void abi_CountThenState6_18DC(void)
{
    CountThenState6_18DC(cpu.x);
}

/*
 * @routine 18DC:20B CountThenHold18DC
 * @run 70:BA0B
 * @stop BA1C
 * WHAT IT DOES: After OBJ_WORK_E: no frame, 32 counts, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void CountThenHold18DC(uint8_t slot)
{
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    WR8(OBJ->frame[slot], 0);
    WR8(OBJ->work_e[slot], 0x20);
    INC8(OBJ->substate[slot]);
}

void abi_CountThenHold18DC(void)
{
    CountThenHold18DC(cpu.x);
}
