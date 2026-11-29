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
#include "calls_b27.h"
#include "calls_lift_c.h"
#include "calls_b11.h"

enum {
    SHARD_PLACES_X = 0xB9D9, SHARD_PLACES_Y = 0xB9E0, SHARD_SPEEDS_X = 0xB9E7, SHARD_SPEEDS_Y = 0xB9F5,
    SHARD_FRAMES = 0xBA03,
    FLY_RIDER_KIND = 0x2D,
    PART_KIND = 0x25, FIRST_PART = 0x11, SCRIPT_A = 0x86, SCRIPT_A_SLOT = 0x05, SCRIPT_B = 0x84, SCRIPT_B_SLOT = 0x04,
    DEBRIS_LIST = 0xB9EA, DEBRIS_TOP = 0x18, DEBRIS_FIRST_SLOT = 0x20, DEBRIS_STEPS = 0xB9EF, DEBRIS_LIFTS = 0xBA07,
    GROUND_KIND = 0x9C, LEFT_KIND = 0x83,
    WEAVE_LIST = 0xD757, WEAVE_WAITS = 0xD747, DIVE_SOUND = 0xCB,
    PIECE_FRAMES = 0xC4AA, PIECE_SPEEDS = 0xC4AC, PIECE_RISES = 0xC4B0, PIECE_FLOORS = 0xC4B4, REST_KIND = 0x9B,
    SIDE_WAITS = 0xC420, SIDE_RISES = 0xC424, SIDE_LATER = 0xC3C9
};

/* A word of a table at a byte offset into a speed's two columns. */
#define PUT_WORD(low_column, high_column, table, index)                 \
    do {                                                                \
        WR8(low_column, table_byte((table), (index)));                  \
        WR8(high_column, table_byte((uint16_t)((table) + 1), (index))); \
    } while (0)

/* The jump to the other states' code loaded with the overlay, with A the state and X the object. */
static void jump_later_shim(uint8_t slot, uint8_t state)
{
    cpu.a = state;
    cpu.x = slot;
    run_routine(SIDE_LATER);
}

/* The throw (calls_b11.c, still on the registers): X the object. */
static void throw_on_turn_shim(uint8_t slot)
{
    cpu.x = slot;
    jsr_push(0xB987);
    abi_ThrowOnTurn0F6C();
    jsr_pop();
}

/*
 * @routine 0F6C:135 ShardByArgArc0F6C
 * @run 70:B935
 * WHAT IT DOES: A shard flung by its start argument, falling at most 3 a count.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ShardByArgArc0F6C(uint8_t slot)
{
    uint8_t arg, value;
    Sum low, high;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xB93D);
        WR8(OBJ->sprite_attr[slot], 0x10);
        arg = RD8(OBJ->start_arg[slot]);
        value = table_byte(SHARD_FRAMES, arg);
        WR8(OBJ->frame[slot], value);
        value = table_byte(SHARD_PLACES_X, arg);
        WR8(OBJ->vx_hi[slot], value);
        value = table_byte(SHARD_PLACES_Y, arg);
        WR8(OBJ->vy_hi[slot], value);
        move_x(slot, 0xB95A);
        move_y(slot, 0xB95D);
        arg = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
        PUT_WORD(OBJ->vx_lo[slot], OBJ->vx_hi[slot], SHARD_SPEEDS_X, arg);
        PUT_WORD(OBJ->vy_lo[slot], OBJ->vy_hi[slot], SHARD_SPEEDS_Y, arg);
        return;
    }
    value = RD8(OBJ->vy_hi[slot]);
    if (value != 0 && (value & 0x80) == 0) {
        throw_on_turn_shim(slot);
    }
    move_x(slot, 0xB98A);
    move_y(slot, 0xB98D);
    low = add_bytes(RD8(OBJ->vy_lo[slot]), 0x10, false);
    WR8(OBJ->vy_lo[slot], low.value);
    high = add_bytes(RD8(OBJ->vy_hi[slot]), 0x00, low.carry);
    WR8(OBJ->vy_hi[slot], high.value);
    if ((high.value & 0x80) == 0 && high.value >= 0x03) {
        WR8(OBJ->vy_lo[slot], 0);
    }
}

void abi_ShardByArgArc0F6C(void)
{
    ShardByArgArc0F6C(cpu.x);
}

/*
 * @routine 161B:1DE LoadFlyInByArg161B
 * @run 70:B1DE
 * WHAT IT DOES: Flies in from the right, or now and then from the left, above slot 0, sometimes with a kind $2D rider.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadFlyInByArg161B(uint8_t slot)
{
    uint8_t value, to;
    bool from_left = false;
    Sum low, high;

    load_record(slot, 0xB1E1);
    WR8(OBJ->hitbox_dy[slot], 0x04);
    WR8(OBJ->work_f[slot], 0xF0);
    if ((RD8(OBJ->start_arg[slot]) & 0x03) == 0) {
        from_left = (random_byte(0xB1F5) & 0x03) != 0;
    }
    if (from_left) {
        WR8(OBJ->facing_left[slot], 0x01);
        WR8(OBJ->x_hi[slot], 0xFF);
        WR8(OBJ->x_lo[slot], 0xF0);
        WR8(OBJ->vx_hi[slot], 0x00);
        WR8(OBJ->vx_lo[slot], 0x10);
    } else {
        WR8(OBJ->x_hi[slot], 0x01);
        WR8(OBJ->x_lo[slot], 0x10);
        WR8(OBJ->vx_hi[slot], 0xFE);
        WR8(OBJ->vx_lo[slot], 0x40);
    }
    low = sub_bytes(RD8(OBJ->y_lo[0]), 0x10, true);
    WR8(OBJ->y_lo[slot], low.value);
    high = sub_bytes(RD8(OBJ->y_hi[0]), 0x00, low.carry);
    WR8(OBJ->y_hi[slot], high.value);
    if ((random_byte(0xB23C) & 0x03) != 0) {
        return;
    }
    if (!find_slot(FindFreeSlotFrom30, &to, 0xB243)) {
        return;
    }
    start_at_place(FLY_RIDER_KIND, slot, to, 0xB24A);
    value = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[to], value);
    WR8(OBJ->work_d[to], slot);
}

void abi_LoadFlyInByArg161B(void)
{
    LoadFlyInByArg161B(cpu.x);
}

/*
 * @routine 18DB:5C7 RaiseArmed18DB
 * @run 70:B5C7
 * WHAT IT DOES: Arms itself with its hit box and three numbered kind $25 parts, two scripts, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void RaiseArmed18DB(uint8_t slot)
{
    uint8_t part;

    WR8(OBJ->frame[slot], 0x59);
    WR8(OBJ->health[slot], 0x5C);
    WR8(OBJ->pace[slot], 0);
    WR8(OBJ->work_a[slot], 0x03);
    WR8(OBJ->hit_status[slot], 0);
    WR8(OBJ->hitbox_on[slot], 0x02);
    WR8(OBJ->hitbox_dx[slot], 0xE8);
    WR8(OBJ->hitbox_dy[slot], 0xF0);
    WR8(OBJ->hitbox_half_w[slot], 0x10);
    WR8(OBJ->hitbox_half_h[slot], 0x10);
    part = FIRST_PART;
    clear_slot(part, 0xB5FA);
    start_at_place(PART_KIND, slot, part, 0xB5FF);
    WR8(OBJ->start_arg[part], 0x01);
    part++;
    clear_slot(part, 0xB608);
    start_at_place(PART_KIND, slot, part, 0xB60D);
    WR8(OBJ->start_arg[part], 0x02);
    part++;
    clear_slot(part, 0xB616);
    start_at_place(PART_KIND, slot, part, 0xB61B);
    WR8(OBJ->start_arg[part], 0x03);
    push8(slot);
    jsr_push(0xB628);
    (void)StartScriptSlotKind1(SCRIPT_A, SCRIPT_A_SLOT);
    jsr_pop();
    jsr_push(0xB62F);
    (void)StartScriptSlotKind1(SCRIPT_B, SCRIPT_B_SLOT);
    jsr_pop();
    slot = pull8();
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->work_e[slot], 0x40);
    INC8(OBJ->substate[slot]);
}

void abi_RaiseArmed18DB(void)
{
    RaiseArmed18DB(cpu.x);
}

/*
 * @routine 12DC:16F DebrisFallThenGround12DC
 * @run 70:B96F
 * WHAT IT DOES: Debris spreading by slot until its time or the top of the screen; then kind $9C, with a kind $83 left there.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void DebrisFallThenGround12DC(uint8_t slot, uint8_t y)
{
    uint8_t high, index, to, value;
    Sum low, sum;

    (void)step_list(slot, DEBRIS_LIST, &y, 0xB97A);
    if (DEC8(OBJ->work_e[slot]) == 0) {
        goto ground;
    }
    high = RD8(OBJ->y_hi[slot]);
    if ((high & 0x80) != 0) {
        goto ground;
    }
    if (high == 0 && RD8(OBJ->y_lo[slot]) < DEBRIS_TOP) {
        goto ground;
    }
    if ((RD8(OBJ->work_d[slot]) & 0x01) != 0) {
        return;
    }
    move(slot, 0xB997);
    index = (uint8_t)((uint8_t)(slot - DEBRIS_FIRST_SLOT) << 1);
    value = RD8(OBJ->vx_lo[slot]);
    low = add_bytes(value, table_byte(DEBRIS_STEPS, index), false);
    WR8(OBJ->vx_lo[slot], low.value);
    value = RD8(OBJ->vx_hi[slot]);
    sum = add_bytes(value, table_byte(DEBRIS_STEPS + 1, index), low.carry);
    WR8(OBJ->vx_hi[slot], sum.value);
    value = RD8(OBJ->vy_lo[slot]);
    low = sub_bytes(value, table_byte(DEBRIS_LIFTS, index), true);
    WR8(OBJ->vy_lo[slot], low.value);
    sum = sub_bytes(RD8(OBJ->vy_hi[slot]), 0x00, low.carry);
    WR8(OBJ->vy_hi[slot], sum.value);
    return;
ground:
    WR8(OBJ->kind[slot], GROUND_KIND);
    WR8(OBJ->state[slot], 0);
    if (!find_slot(FindFreeSlotFrom30, &to, 0xB9CE)) {
        return;
    }
    if (RD8(OBJ->y_hi[slot]) != 0 || RD8(OBJ->y_lo[slot]) < DEBRIS_TOP) {
        WR8(OBJ->y_hi[slot], 0);
        WR8(OBJ->y_lo[slot], DEBRIS_TOP);
    }
    start_at_place(LEFT_KIND, slot, to, 0xB9E9);
}

void abi_DebrisFallThenGround12DC(void)
{
    DebrisFallThenGround12DC(cpu.x, cpu.y);
}

/*
 * @routine 0EBF:6CA WeaveThenDive0EBF
 * @run 71:D6CA
 * WHAT IT DOES: Weaves for OBJ_WORK_G counts; unless the player is near then, leaps (sound $CB) and goes on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void WeaveThenDive0EBF(uint8_t slot, uint8_t y)
{
    uint8_t value, pick;

    (void)step_list(slot, WEAVE_LIST, &y, 0xD6D5);
    WR8(ZP->temp00, 0x80);
    WR8(ZP->temp01, 0x00);
    scale_by(ScaleBySine, RD8(OBJ->work_i[slot]), 0xD6E3);
    value = rd8(zProduct2);
    WR8(OBJ->vy_hi[slot], value);
    value = rd8(zProduct1);
    WR8(OBJ->vy_lo[slot], value);
    move_y(slot, 0xD6F0);
    WR8(ZP->temp00, 0xA0);
    WR8(ZP->temp01, 0x00);
    scale_by(ScaleByCosine, RD8(OBJ->work_j[slot]), 0xD6FE);
    value = rd8(zProduct2);
    WR8(OBJ->vx_hi[slot], value);
    value = rd8(zProduct1);
    WR8(OBJ->vx_lo[slot], value);
    move_x(slot, 0xD70B);
    INC8(OBJ->work_i[slot]);
    INC8(OBJ->work_j[slot]);
    if (DEC8(OBJ->work_g[slot]) == 0) {
        return;
    }
    if (distance_x(slot, 0xD719).distance < 0x38) {
        return;
    }
    WR8(OBJ->vy_hi[slot], 0xF6);
    WR8(OBJ->vy_lo[slot], 0x80);
    WR8(OBJ->work_h[slot], 0x40);
    pick = (uint8_t)(random_byte(0xD72F) & 0x0E);
    value = table_byte(WEAVE_WAITS + 1, pick);
    WR8(OBJ->work_f[slot], value);
    value = table_byte(WEAVE_WAITS, pick);
    WR8(OBJ->work_g[slot], value);
    sound(DIVE_SOUND, slot, pick, 0xD743);
    INC8(OBJ->state[slot]);
}

void abi_WeaveThenDive0EBF(void)
{
    WeaveThenDive0EBF(cpu.x, cpu.y);
}

/*
 * @routine 0F6D:42D PieceArcThenRest0F6D
 * @run 71:C42D
 * WHAT IT DOES: A piece arcing by its start argument toward the player's side; landing, leaves a kind $9B object and goes.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void PieceArcThenRest0F6D(uint8_t slot)
{
    uint8_t state, arg, value, floor, to;

    state = RD8(OBJ->state[slot]);
    if (state == 0) {
        load_record(slot, 0xC435);
        WR8(OBJ->hitbox_on[slot], 0);
        arg = RD8(OBJ->start_arg[slot]);
        value = table_byte(PIECE_FRAMES, arg);
        WR8(OBJ->frame[slot], value);
        arg = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
        PUT_WORD(OBJ->vx_lo[slot], OBJ->vx_hi[slot], PIECE_SPEEDS, arg);
        PUT_WORD(OBJ->vy_lo[slot], OBJ->vy_hi[slot], PIECE_RISES, arg);
        if ((side_of_player(slot, 0xC461) & 0x01) != 0) {
            (void)NegateVelocityX(slot);                     /* a tail jump */
        }
        return;
    }
    if (state != 1) {
        if (DEC8(OBJ->work_d[slot]) == 0) {
            ClearObject(slot);
        }
        return;
    }
    move_x(slot, 0xC46F);
    move_y(slot, 0xC472);
    gravity(slot, 0xC475);
    if ((RD8(OBJ->vy_hi[slot]) & 0x80) != 0) {
        return;
    }
    arg = RD8(OBJ->start_arg[slot]);
    value = RD8(OBJ->y_lo[slot]);
    floor = table_byte(PIECE_FLOORS, arg);
    if (value < floor) {
        return;
    }
    floor = table_byte(PIECE_FLOORS, arg);
    WR8(OBJ->y_lo[slot], floor);
    WR8(OBJ->work_d[slot], 0x10);
    WR8(OBJ->sprite_attr[slot], 0x10);
    INC8(OBJ->state[slot]);
    (void)find_slot(FindFreeSlotFrom20, &to, 0xC49B);
    start_at_place(REST_KIND, slot, to, 0xC4A0);
}

void abi_PieceArcThenRest0F6D(void)
{
    PieceArcThenRest0F6D(cpu.x);
}

/*
 * @routine 0EBD:351 LoadFromSide0EBD
 * @run 71:C351
 * WHAT IT DOES: Comes in from behind the player at its height, from screen 2 until the scroll's limit; other states go to $C3C9.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadFromSide0EBD(uint8_t slot)
{
    uint8_t state, screen, limit, index, value;

    state = RD8(OBJ->state[slot]);
    if (state != 0) {
        jump_later_shim(slot, state);
        return;
    }
    load_record(slot, 0xC35C);
    screen = rd8(ScrollXHiScreen);
    limit = rd8(ScrollXMaxHi);
    if (screen == limit) {
        ClearObject(slot);
        return;
    }
    if (rd8(ScrollXHiScreen) < 0x02) {
        ClearObject(slot);
        return;
    }
    if (RD8(OBJ->facing_left[0]) != 0) {
        WR8(OBJ->facing_left[slot], 0x01);
        WR8(OBJ->x_hi[slot], 0xFF);
        WR8(OBJ->x_lo[slot], 0xC0);
        WR8(OBJ->vx_hi[slot], 0x01);
        WR8(OBJ->vx_lo[slot], 0x40);
    } else {
        WR8(OBJ->x_hi[slot], 0x01);
        WR8(OBJ->x_lo[slot], 0x40);
        WR8(OBJ->vx_hi[slot], 0xFE);
        WR8(OBJ->vx_lo[slot], 0xC0);
    }
    index = RD8(OBJ->work_g[slot]);
    value = table_byte(SIDE_WAITS, index);
    WR8(OBJ->work_h[slot], value);
    INC8(OBJ->work_f[slot]);
    value = RD8(OBJ->y_hi[0]);
    WR8(OBJ->y_hi[slot], value);
    value = RD8(OBJ->y_lo[0]);
    WR8(OBJ->y_lo[slot], value);
    index = RD8(OBJ->work_i[slot]);
    value = table_byte(SIDE_RISES, index);
    WR8(OBJ->vy_hi[slot], value);
    (void)ApplyVelocityY(slot);                              /* a tail jump */
}

void abi_LoadFromSide0EBD(void)
{
    LoadFromSide0EBD(cpu.x);
}
