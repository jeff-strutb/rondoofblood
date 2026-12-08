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
#include "calls_b40.h"
#include "calls_lift_c.h"
#include "calls_b2.h"
#include "calls_b9.h"
#include "calls_b12.h"
#include "calls_b26.h"
#include "calls_b38.h"
#include "calls_b39.h"
#include "leaf_b2.h"
#include "leaf_b3.h"
#include "calls_b.h"
#include "common_objects.h"
#include "stage_enemies_l7.h"

enum {
    CARD_FRAMES = 0xBD2A, CARD_SPEEDS = 0xBD30,
    ARCS = 0xC275, ARC_FIRST_SLOT = 0x13, ARC_LIST = 0xC314,
    LIST_117D = 0xC0D1, SPEEDS_117D = 0xC0CF, STEP_FRAME = 0x2D, STEP_SOUND = 0x46, DROP_KIND = 0x2E,
    FALL_LOOKS = 0xBBC0, FALL_SPEEDS = 0xBBC8, FALL_PROBE = 0x09,
    SHARD_SPEEDS = 0xBEB0, SHED_SPEEDS = 0xBF20, SHED_KIND = 0x9B,
    CARRIER_RANGES = 0xB112,
    HOP_LIST = 0xC790, HOPS = 0xC782, HOP_LAND = 0x06, HOP_FRAME = 0x5C, HOP_LAST = 0x06,
    WATER_LIST = 0xB31C, WATER_PIECE_SLOT = 0x11, WATER_PIECE_KIND = 0x31,
    TOP_LINE = 0x28, TOP_SOUND = 0xBE,
    SPLASH_X = 0xB3ED, SPLASH_Y = 0xB3F5, SINK_LIST = 0xB411, RISE_LIST = 0xB682,
    END_SOUND = 0x15, END_KIND = 0x9B, END_SCRIPT = 0x81, END_SCRIPT_SLOT = 0x05,
    TILE_SCRIPT = 0x07, COUNT_THROWS = 0xB387, COUNT_SPEEDS = 0xB38F,
    HOMING_OFFSETS = 0xC203,
    SPLINTER_STEPS = 0xB99E, SPLINTER_SPEEDS = 0xB9A0, SPLINTER_LIST = 0xB9BB,
    WAVER_STEPS = 0xBCDA, WAVER_HEADINGS = 0xBCDC, WAVER_FIRST_SLOT = 0x30, WAVER_LIST = 0xBD3C, WAVER_AIMS = 0xBCEC,
    BOB_LIST = 0xD128,
    SCATTER_STEPS = 0xC255, SCATTER_HEADINGS = 0xC257, SLOWING_LIST = 0xC27D,
    SCATTER_X = 0xC1E7, SCATTER_Y = 0xC1EF
};

/* A speed pair of four bytes read high byte first: vx high and low, then vy high and low. */
static void put_speeds(uint8_t slot, uint16_t table, uint8_t index)
{
    uint8_t value;

    value = table_byte((uint16_t)(table + 1), index);
    WR8(OBJ->vx_hi[slot], value);
    value = table_byte(table, index);
    WR8(OBJ->vx_lo[slot], value);
    value = table_byte((uint16_t)(table + 3), index);
    WR8(OBJ->vy_hi[slot], value);
    value = table_byte((uint16_t)(table + 2), index);
    WR8(OBJ->vy_lo[slot], value);
}

/* One speed word, high byte first. */
static void put_x_word(uint8_t slot, uint16_t table, uint8_t index)
{
    uint8_t value;

    value = table_byte((uint16_t)(table + 1), index);
    WR8(OBJ->vx_hi[slot], value);
    value = table_byte(table, index);
    WR8(OBJ->vx_lo[slot], value);
}

static void put_y_word(uint8_t slot, uint16_t table, uint8_t index)
{
    uint8_t value;

    value = table_byte((uint16_t)(table + 1), index);
    WR8(OBJ->vy_hi[slot], value);
    value = table_byte(table, index);
    WR8(OBJ->vy_lo[slot], value);
}

/* The Y speed grows by step. */
static void fall_by(uint8_t slot, uint8_t step)
{
    Sum low, high;

    low = add_bytes(RD8(OBJ->vy_lo[slot]), step, false);
    WR8(OBJ->vy_lo[slot], low.value);
    high = add_bytes(RD8(OBJ->vy_hi[slot]), 0x00, low.carry);
    WR8(OBJ->vy_hi[slot], high.value);
}

static void rise_by(uint8_t slot, uint8_t step)
{
    Sum low, high;

    low = sub_bytes(RD8(OBJ->vy_lo[slot]), step, true);
    WR8(OBJ->vy_lo[slot], low.value);
    high = sub_bytes(RD8(OBJ->vy_hi[slot]), 0x00, low.carry);
    WR8(OBJ->vy_hi[slot], high.value);
}

/* A random speed, mask wide about -centre. */
static uint8_t random_about(uint8_t mask, uint8_t centre, uint16_t ret)
{
    return (uint8_t)((random_byte(ret) & mask) - centre);
}

static void negate_if_facing_left(uint8_t slot)
{
    if (RD8(OBJ->facing_left[slot]) != 0) {
        jsr_push(0xBEAF);                                    /* a JSR, then the RTS */
        (void)NegateVelocityX(slot);
        jsr_pop();
    }
}

/* The velocity of angle OBJ_WORK_D at the speed in two columns' bytes. */
static void fly_at(uint8_t slot, uint8_t low, uint8_t high, uint16_t ret_velocity, uint16_t ret_move)
{
    WR8(ZP->temp00, low);
    WR8(ZP->temp01, high);
    velocity_from(RD8(OBJ->work_d[slot]), slot, ret_velocity);
    move(slot, ret_move);
}

/* The heading turned toward the angle in aim, by one. */
static uint8_t turn_work_d(uint8_t slot, uint8_t aim, uint8_t rate, uint16_t ret)
{
    uint8_t heading;

    WR8(ZP->temp02, aim);
    WR8(ZP->temp00, rate);
    heading = RD8(OBJ->work_d[slot]);
    WR8(ZP->temp01, heading);
    return turn_toward(ret);
}

static uint8_t angle_to_offset(uint8_t slot, uint16_t ret)
{
    AngleExit aim;

    jsr_push(ret);
    aim = AngleToPlayerOffset(slot);
    jsr_pop();
    return aim.a;
}

static uint8_t angle_to_point(uint8_t slot, uint16_t ret)
{
    AngleExit aim;

    jsr_push(ret);
    aim = AngleToPoint(slot);
    jsr_pop();
    return aim.a;
}

/* ProbeHeight12Tail117C (calls_b.c, still on the registers): X the object, Y the speed's index; true on C. */
static bool probe_height_shim(uint8_t slot, uint8_t y)
{
    bool floor;

    cpu.x = slot;
    cpu.y = y;
    jsr_push(0xC0C1);
    floor = ProbeHeight12Tail117C(slot);
    jsr_pop();
    return floor;
}

/*
 * @routine 16CC:4F5 LoadByArgTables16CC
 * @run 70:BCF5
 * @stop BD2A
 * WHAT IT DOES: Loads, frame and speed by argument.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void LoadByArgTables16CC(uint8_t slot, uint8_t y)
{
    uint8_t value, index;

    if (RD8(OBJ->state[slot]) != 0) {
        SpawnFallThenWait16CC(slot, RD8(OBJ->state[slot]), y);
        return;
    }
    load_record(slot, 0xBCFD);
    WR8(OBJ->sprite_attr[slot], 0x10);
    value = table_byte(CARD_FRAMES, RD8(OBJ->start_arg[slot]));
    WR8(OBJ->frame[slot], value);
    index = (uint8_t)(RD8(OBJ->start_arg[slot]) << 2);
    value = table_byte(CARD_SPEEDS, index);
    WR8(OBJ->vx_lo[slot], value);
    value = table_byte(CARD_SPEEDS + 1, index);
    WR8(OBJ->vx_hi[slot], value);
    value = table_byte(CARD_SPEEDS + 2, index);
    WR8(OBJ->vy_lo[slot], value);
    value = table_byte(CARD_SPEEDS + 3, index);
    WR8(OBJ->vy_hi[slot], value);
}

void abi_LoadByArgTables16CC(void)
{
    LoadByArgTables16CC(cpu.x, cpu.y);
}

/*
 * @routine 16CC:548 SpawnFallThenWait16CC
 * @run 70:BD48
 * @stop BD83
 * WHAT IT DOES: With A the state: 1 falls to Y $BC spawning, then waits 64 spawning and is cleared.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, A the state (its one caller loads OBJ_STATE), Y as the dispatch left it (it reaches the calls
 * below). Exit: no caller reads a register after it.
 */
void SpawnFallThenWait16CC(uint8_t slot, uint8_t state, uint8_t y)
{
    if ((uint8_t)(state - 1) == 0) {
        jsr_push(0xBD4E);
        (void)SpawnAtRandom16CC(slot, y);
        jsr_pop();
        fall_by(slot, 0x18);
        move(slot, 0xBD62);
        if (RD8(OBJ->y_lo[slot]) < 0xBC) {
            return;
        }
        WR8(OBJ->y_lo[slot], 0xBC);
        WR8(OBJ->work_d[slot], 0x40);
        INC8(OBJ->state[slot]);
        return;
    }
    jsr_push(0xBD7A);
    (void)SpawnAtRandom16CC(slot, y);
    jsr_pop();
    if (DEC8(OBJ->work_d[slot]) == 0) {
        ClearObject(slot);
    }
}

void abi_SpawnFallThenWait16CC(void)
{
    SpawnFallThenWait16CC(cpu.x, cpu.a, cpu.y);
}

/*
 * @routine 10CD:23E LoadArcBySlot10CD
 * @run 71:C23E
 * @stop C275
 * WHAT IT DOES: Loads a first step and heading by slot; speed 3.0.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadArcBySlot10CD(uint8_t slot)
{
    uint8_t index, value;

    if (RD8(OBJ->state[slot]) != 0) {
        HomeArc10CD(slot);
        return;
    }
    load_record(slot, 0xC246);
    index = (uint8_t)((uint8_t)(slot - ARC_FIRST_SLOT) << 2);
    value = table_byte(ARCS, index);
    WR8(OBJ->vx_hi[slot], value);
    value = table_byte(ARCS + 1, index);
    WR8(OBJ->vy_hi[slot], value);
    value = table_byte(ARCS + 2, index);
    WR8(OBJ->work_d[slot], value);
    if (RD8(OBJ->facing_left[slot]) != 0) {
        negate_x(slot, 0xC267);
    }
    move(slot, 0xC26A);
    WR8(OBJ->work_e[slot], 0x03);
    WR8(OBJ->work_f[slot], 0x00);
}

void abi_LoadArcBySlot10CD(void)
{
    LoadArcBySlot10CD(cpu.x);
}

/*
 * @routine 10CD:28D HomeArc10CD
 * @run 71:C28D
 * @stop C314
 * WHAT IT DOES: Flies on its heading turning to the player, speeding up to 3.75 while on target, else slowing to 0.5.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void HomeArc10CD(uint8_t slot)
{
    uint8_t y = 0, low, high, aim, heading;
    Sum sum_low, sum_high;

    (void)step_list(slot, ARC_LIST, &y, 0xC298);
    low = RD8(OBJ->work_f[slot]);
    WR8(ZP->temp00, low);
    high = RD8(OBJ->work_e[slot]);
    WR8(ZP->temp01, high);
    velocity_from(RD8(OBJ->work_d[slot]), slot, 0xC2A8);
    move(slot, 0xC2AB);
    aim = angle_to_player(slot, 0xC2AE);
    heading = (uint8_t)(turn_work_d(slot, aim, 0x04, 0xC2BC) & 0xFC);
    WR8(OBJ->work_d[slot], heading);
    aim = RD8(ZP->temp02);
    if ((uint8_t)(heading - aim + 0x08) < 0x10) {
        if (RD8(OBJ->work_e[slot]) >= 0x03 && RD8(OBJ->work_f[slot]) >= 0xC0) {
            WR8(OBJ->work_e[slot], 0x03);
            WR8(OBJ->work_f[slot], 0xC0);
            return;
        }
        sum_low = add_bytes(RD8(OBJ->work_f[slot]), 0x10, false);
        WR8(OBJ->work_f[slot], sum_low.value);
        sum_high = add_bytes(RD8(OBJ->work_e[slot]), 0x00, sum_low.carry);
        WR8(OBJ->work_e[slot], sum_high.value);
        return;
    }
    if (RD8(OBJ->work_e[slot]) == 0 && RD8(OBJ->work_f[slot]) < 0x50) {
        return;
    }
    sum_low = sub_bytes(RD8(OBJ->work_f[slot]), 0x10, true);
    WR8(OBJ->work_f[slot], sum_low.value);
    sum_high = sub_bytes(RD8(OBJ->work_e[slot]), 0x00, sum_low.carry);
    WR8(OBJ->work_e[slot], sum_high.value);
}

void abi_HomeArc10CD(void)
{
    HomeArc10CD(cpu.x);
}

/*
 * @routine 117D:097 WalkByList117D
 * @run 71:C097
 * @stop C0CF
 * WHAT IT DOES: Plays the list at $C0D1; on its steps walks by OBJ_WORK_E and probes ahead; at its end state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void WalkByList117D(uint8_t slot)
{
    uint8_t y = 0, index, speed;
    FrameStep step;

    WR8(OBJ->work_i[slot], 0);
    step = step_list_high_first(slot, LIST_117D, &y, 0xC0A5);
    if (step == FRAME_LIST_ENDED) {
        WR8(OBJ->work_i[slot], 0x01);
        WR8(OBJ->state[slot], 0x03);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->frame[slot]) == STEP_FRAME) {
        sound(STEP_SOUND, slot, y, 0xC0B5);
    }
    index = RD8(OBJ->work_e[slot]);
    speed = table_byte(SPEEDS_117D, index);
    WR8(OBJ->vx_hi[slot], speed);
    if (probe_height_shim(slot, index)) {
        DropOnFrame117D(slot);                               /* a branch into it */
    }
}

void abi_WalkByList117D(void)
{
    WalkByList117D(cpu.x);
}

/*
 * @routine 117D:0E4 DropOnFrame117D
 * @run 71:C0E4
 * @stop C102
 * WHAT IT DOES: From frame $2D starts a kind $2E piece with the facing and frame.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void DropOnFrame117D(uint8_t slot)
{
    uint8_t to, value;

    if (RD8(OBJ->frame[slot]) < STEP_FRAME) {
        return;
    }
    if (!find_slot(FindFreeSlotFrom30, &to, 0xC0EE)) {
        return;
    }
    start_at_place(DROP_KIND, slot, to, 0xC0F5);
    value = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[to], value);
    value = RD8(OBJ->frame[slot]);
    WR8(OBJ->work_d[to], value);
}

void abi_DropOnFrame117D(void)
{
    DropOnFrame117D(cpu.x);
}

/*
 * @routine 0E0C:381 LoadRandomFall0E0C
 * @run 70:BB81
 * @stop BBC0
 * WHAT IT DOES: Loads above the screen with a random X speed, frame and box.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void LoadRandomFall0E0C(uint8_t slot, uint8_t y)
{
    uint8_t index, value;

    if (RD8(OBJ->state[slot]) != 0) {
        FallUntilFloor0E0C(slot, y);
        return;
    }
    load_record(slot, 0xBB89);
    WR8(OBJ->x_hi[slot], 0);
    WR8(OBJ->y_hi[slot], 0xFF);
    WR8(OBJ->y_lo[slot], 0xF0);
    index = (uint8_t)((random_byte(0xBB99) & 0x0F) << 1);
    put_x_word(slot, FALL_SPEEDS, index);
    index = (uint8_t)((random_byte(0xBBAC) & 0x03) << 1);
    value = table_byte(FALL_LOOKS, index);
    WR8(OBJ->frame[slot], value);
    value = table_byte(FALL_LOOKS + 1, index);
    WR8(OBJ->hitbox_half_w[slot], value);
    WR8(OBJ->hitbox_half_h[slot], value);
}

void abi_LoadRandomFall0E0C(void)
{
    LoadRandomFall0E0C(cpu.x, cpu.y);
}

/*
 * @routine 0E0C:3E8 FallUntilFloor0E0C
 * @run 70:BBE8
 * @stop BC12
 * WHAT IT DOES: Falls; on the floor becomes kind $9B.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void FallUntilFloor0E0C(uint8_t slot, uint8_t y)
{
    AxisMove moved;
    Probe probe;
    bool carry;

    fall_by(slot, 0x20);
    jsr_push(0xBBFC);
    moved = ApplyVelocity(slot);
    jsr_pop();
    carry = move_carry_shim(moved);
    WR8(ZP->product.mid, 0x06);
    jsr_push(0xBC05);
    probe = ProbeTerrain(FALL_PROBE, slot, y, carry);
    probe_exit_shim(probe);
    jsr_pop();
    if ((probe.answer & 0x01) == 0) {
        return;
    }
    WR8(OBJ->kind[probe.object], 0x9B);
    WR8(OBJ->state[probe.object], 0);
}

void abi_FallUntilFloor0E0C(void)
{
    FallUntilFloor0E0C(cpu.x, cpu.y);
}

/*
 * @routine 161C:66E LoadShard161C
 * @run 70:BE6E
 * @stop BEB0
 * WHAT IT DOES: Loads a shard with its frame and speed by argument.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadShard161C(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) != 0) {
        FallShedding161C(slot);
        return;
    }
    load_record(slot, 0xBE76);
    WR8(OBJ->sprite_set[slot], 0x08);
    WR8(OBJ->sprite_attr[slot], 0x10);
    WR8(OBJ->frame[slot], (uint8_t)(RD8(OBJ->start_arg[slot]) + 0x28));
    put_speeds(slot, SHARD_SPEEDS, (uint8_t)(RD8(OBJ->start_arg[slot]) << 2));
    negate_if_facing_left(slot);
}

void abi_LoadShard161C(void)
{
    LoadShard161C(cpu.x);
}

/*
 * @routine 161C:6D4 FallShedding161C
 * @run 70:BED4
 * @stop BF20
 * WHAT IT DOES: Falls; at random sheds a kind $9B piece with a speed by argument.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FallShedding161C(uint8_t slot)
{
    uint8_t to, value, index;

    fall_by(slot, 0x20);
    move(slot, 0xBEE8);
    if ((random_byte(0xBEEB) & 0x07) != 0) {
        return;
    }
    if (!find_slot(FindFreeSlotFrom30, &to, 0xBEF2)) {
        return;
    }
    start_at_place(SHED_KIND, slot, to, 0xBEF9);
    value = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[to], value);
    push8(slot);
    index = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
    value = table_byte(SHED_SPEEDS, index);
    WR8(OBJ->vx_hi[to], value);
    value = table_byte(SHED_SPEEDS + 1, index);
    WR8(OBJ->vy_hi[to], value);
    if (RD8(OBJ->facing_left[to]) != 0) {
        negate_x(to, 0xBF1A);
    }
    move(to, 0xBF1D);
    (void)pull8();                                           /* X, which nothing reads after */
}

void abi_FallShedding161C(void)
{
    FallShedding161C(cpu.x);
}

/*
 * @routine 117B:0D2 LoadCarrier117B
 * @run 70:B0D2
 * @stop B112
 * WHAT IT DOES: Rises to the line; once loaded keeps its level place and range by argument.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadCarrier117B(uint8_t slot)
{
    uint8_t index, value;
    Sum low, high;

    jsr_push(0xB0D5);
    RiseToLine117B(slot);
    jsr_pop();
    if (RD8(OBJ->state[slot]) != 0) {
        RunCarrier117B(slot);
        return;
    }
    load_record(slot, 0xB0DD);
    WR8(OBJ->vx_hi[slot], 0xFF);
    WR8(OBJ->vx_lo[slot], 0x60);
    value = RD8(OBJ->x_lo[slot]);
    low = add_bytes(value, rd8(ScrollXLo), false);
    WR8(OBJ->work_k[slot], low.value);
    value = RD8(OBJ->x_hi[slot]);
    high = add_bytes(value, rd8(ScrollXHiScreen), low.carry);
    WR8(OBJ->work_j[slot], high.value);
    value = RD8(OBJ->y_lo[slot]);
    WR8(OBJ->work_e[slot], value);
    index = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
    value = table_byte(CARRIER_RANGES, index);
    WR8(OBJ->work_h[slot], value);
    value = table_byte(CARRIER_RANGES + 1, index);
    WR8(OBJ->work_g[slot], value);
}

void abi_LoadCarrier117B(void)
{
    LoadCarrier117B(cpu.x);
}

/*
 * @routine 117B:132 RunCarrier117B
 * @run 70:B132
 * @stop B14A
 * WHAT IT DOES: The carrier's frame, with a second step when far off screen.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void RunCarrier117B(uint8_t slot)
{
    bool off;

    jsr_push(0xB135);
    PlaceAtLevelWhenCount117B(slot);
    jsr_pop();
    jsr_push(0xB138);
    CarrierPlatform117B(slot, 0);                            /* the contact test reads no Y */
    jsr_pop();
    jsr_push(0xB13B);
    SpeedXTowardTarget117B(slot);
    jsr_pop();
    jsr_push(0xB13E);
    PaceBackAndForth117B(slot);
    jsr_pop();
    jsr_push(0xB141);
    off = FarOffScreenX117B(slot);
    jsr_pop();
    if (off) {
        jsr_push(0xB146);
        SpeedXTowardTarget117B(slot);
        jsr_pop();
        jsr_push(0xB149);
        PaceBackAndForth117B(slot);
        jsr_pop();
    }
}

void abi_RunCarrier117B(void)
{
    RunCarrier117B(cpu.x);
}

/*
 * @routine 117D:742 ThrowAndRise117D
 * @run 71:C742
 * @stop C782
 * WHAT IT DOES: Throws on its counts and hops higher step by step on frame $5C; cleared after OBJ_WORK_D frames.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ThrowAndRise117D(uint8_t slot)
{
    uint8_t y = 0, index, value;
    ThrowEnd thrown;
    Mover mover;

    (void)step_list_high_first(slot, HOP_LIST, &y, 0xC74D);
    if (DEC8(OBJ->work_d[slot]) == 0) {
        ClearObject(slot);
        return;
    }
    jsr_push(0xC758);
    thrown = ThrowOnCounts117D(slot);
    jsr_pop();
    slot = thrown.slot;
    jsr_push(0xC75D);
    mover = StopOnLanding(HOP_LAND, slot, thrown.y, thrown.carry);
    mover_exit_shim(mover, 0x01);
    jsr_pop();
    if ((mover.hits & 0x01) == 0) {
        return;
    }
    if (RD8(OBJ->frame[slot]) != HOP_FRAME) {
        return;
    }
    index = (uint8_t)(RD8(OBJ->work_h[slot]) << 1);
    value = table_byte(HOPS + 1, index);
    WR8(OBJ->vy_hi[slot], value);
    value = table_byte(HOPS, index);
    WR8(OBJ->vy_lo[slot], value);
    if (RD8(OBJ->work_h[slot]) != HOP_LAST) {
        INC8(OBJ->work_h[slot]);
    }
}

void abi_ThrowAndRise117D(void)
{
    ThrowAndRise117D(cpu.x);
}

/*
 * @routine 09EB:465 RideWaterThrowing09EB
 * @run 70:B465
 * @stop B4AB
 * WHAT IT DOES: Rides the water, pushing no more, throwing and spawning; below the screen starts kind $31 in slot $11 and goes.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void RideWaterThrowing09EB(uint8_t slot)
{
    uint8_t y = 0, push;
    ThrowEnd thrown;

    WR8(OBJ->sprite_attr[slot], 0x8D);
    (void)step_list(slot, WATER_LIST, &y, 0xB475);
    WR8(ZP->temp08, 0x20);
    WR8(ZP->temp09, 0x2C);
    (void)contact_shim(slot, &y, 0xB480);
    push = rd8(zPlayerPush);
    wr8(zPlayerPush, (uint8_t)(push & 0xF9));
    jsr_push(0xB489);
    (void)PickWaterLevel();
    jsr_pop();
    jsr_push(0xB48C);
    thrown = ThrowOnCounts09EB(slot);
    jsr_pop();
    slot = thrown.slot;
    jsr_push(0xB48F);
    (void)SpawnEveryFew09EB_3C4(slot, thrown.y);
    jsr_pop();
    move_y(slot, 0xB492);
    if (RD8(OBJ->y_hi[slot]) == 0) {
        return;
    }
    clear_slot(WATER_PIECE_SLOT, 0xB49C);
    start_at_place(WATER_PIECE_KIND, slot, WATER_PIECE_SLOT, 0xB4A1);
    wr8(LevelYHi, 0);
    wr8(RasterWaterWanted, 0);
    jsr_push(0xB4AA);                                        /* a JSR, then the RTS */
    ClearObject(slot);
    jsr_pop();
}

void abi_RideWaterThrowing09EB(void)
{
    RideWaterThrowing09EB(cpu.x);
}

/*
 * @routine 0CAC:19C AimUpUntilTop0CAC
 * @run 70:B99C
 * @stop B9DF
 * WHAT IT DOES: Flies up above the player; at the top stops with sound $BE and substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void AimUpUntilTop0CAC(uint8_t slot)
{
    uint8_t value, angle;

    value = RD8(OBJ->x_hi[0]);
    WR8(ZP->temp09, value);
    value = RD8(OBJ->x_lo[0]);
    WR8(ZP->temp08, value);
    WR8(ZP->temp0b, 0);
    WR8(ZP->temp0a, 0x20);
    angle = angle_to_point(slot, 0xB9AF);
    push8(angle);
    WR8(ZP->temp00, 0);
    WR8(ZP->temp01, 0x03);
    angle = pull8();
    velocity_from(angle, slot, 0xB9BA);
    move(slot, 0xB9BD);
    if (RD8(OBJ->y_lo[slot]) >= TOP_LINE) {
        return;
    }
    sound(TOP_SOUND, slot, 0, 0xB9C9);                       /* Y 0, as the velocity from the angle leaves it */
    restart_animation(slot);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    INC8(OBJ->substate[slot]);
}

void abi_AimUpUntilTop0CAC(void)
{
    AimUpUntilTop0CAC(cpu.x);
}

/*
 * @routine 12DB:39F LoadSplash12DB
 * @run 70:B39F
 * @stop B3ED
 * WHAT IT DOES: Loads, scatters a random first step, then takes random speeds.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadSplash12DB(uint8_t slot)
{
    uint8_t value;

    if (RD8(OBJ->state[slot]) != 0) {
        ListSink12DB(slot);
        return;
    }
    load_record(slot, 0xB3A7);
    value = random_about(0x1F, 0x18, 0xB3AA);
    WR8(OBJ->vx_hi[slot], value);
    value = random_about(0x0F, 0x20, 0xB3B5);
    WR8(OBJ->vy_hi[slot], value);
    move(slot, 0xB3C0);
    value = (uint8_t)((random_byte(0xB3C3) & 0x03) << 1);
    put_x_word(slot, SPLASH_X, value);
    value = (uint8_t)((random_byte(0xB3D6) & 0x03) << 1);
    put_y_word(slot, SPLASH_Y, value);
    restart_animation(slot);
}

void abi_LoadSplash12DB(void)
{
    LoadSplash12DB(cpu.x);
}

/*
 * @routine 12DB:3FD ListSink12DB
 * @run 70:B3FD
 * @stop B411
 * WHAT IT DOES: Plays the list at $B411 moving along Y; cleared at its end.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ListSink12DB(uint8_t slot)
{
    uint8_t y = 0;

    if (step_list(slot, SINK_LIST, &y, 0xB408) == FRAME_LIST_ENDED) {
        ClearObject(slot);
        return;
    }
    move_y(slot, 0xB410);
}

void abi_ListSink12DB(void)
{
    ListSink12DB(cpu.x);
}

/*
 * @routine 12DB:5F4 RiseThenAim12DB
 * @run 70:B5F4
 * @stop B643
 * WHAT IT DOES: Rises speeding up; at the top aims at point (slot 0's X, 120) and substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void RiseThenAim12DB(uint8_t slot)
{
    uint8_t y = 0, value, angle;

    (void)step_list(slot, RISE_LIST, &y, 0xB5FF);
    move(slot, 0xB602);
    rise_by(slot, 0x18);
    if (RD8(OBJ->y_hi[slot]) == 0 && RD8(OBJ->y_lo[slot]) >= 0x30) {
        return;
    }
    value = RD8(OBJ->x_lo[0]);
    WR8(ZP->temp08, value);
    value = RD8(OBJ->x_hi[0]);
    WR8(ZP->temp09, value);
    WR8(ZP->temp0a, 0x78);
    WR8(ZP->temp0b, 0);
    angle = angle_to_point(slot, 0xB632);
    push8(angle);
    WR8(ZP->temp00, 0x00);
    WR8(ZP->temp01, 0x03);
    angle = pull8();
    velocity_from(angle, slot, 0xB63F);
    INC8(OBJ->substate[slot]);
}

void abi_RiseThenAim12DB(void)
{
    RiseThenAim12DB(cpu.x);
}

/*
 * @routine 101F:6AD SpillThenEnd101F
 * @run 71:D6AD
 * @stop D6F7
 * WHAT IT DOES: Spills kind $9B pieces until OBJ_WORK_D runs out; then a script, the event recorded, the doors released.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void SpillThenEnd101F(uint8_t slot, uint8_t y)
{
    uint8_t to, value, stored, event, byte;

    if (DEC8(OBJ->work_d[slot]) != 0) {
        if ((RD8(ZP->wave_counter) & 0x07) == 0) {
            sound(END_SOUND, slot, y, 0xD6BC);
        }
        if (!find_slot(FindFreeSlotFrom30, &to, 0xD6BF)) {
            return;
        }
        start_at_place(END_KIND, slot, to, 0xD6C6);
        value = random_about(0x3F, 0x20, 0xD6C9);
        WR8(OBJ->vy_hi[to], value);
        value = (uint8_t)((random_byte(0xD6D4) & 0x0F) + 0xE8);
        WR8(OBJ->vx_hi[to], value);
        move_y(to, 0xD6E0);
        move_x(to, 0xD6E3);
        return;
    }
    push8(slot);
    jsr_push(0xD6ED);
    (void)StartScriptSlotKind1(END_SCRIPT, END_SCRIPT_SLOT);
    jsr_pop();
    slot = pull8();
    jsr_push(0xD6F1);
    (void)RecordObjectEvent(slot, &stored, &event, &byte);
    jsr_pop();
    wr8(StageDoorHeld, 0);
    ClearObject(slot);
}

void abi_SpillThenEnd101F(void)
{
    SpillThenEnd101F(cpu.x, cpu.y);
}

/*
 * @routine 12DB:33C ThrowWhileCounting12DB
 * @run 70:B33C
 * @stop B387
 * WHAT IT DOES: Throws kind $9E pieces on its counts; at the end draws tile script 7 and is cleared.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ThrowWhileCounting12DB(uint8_t slot)
{
    uint8_t entry, count;

    if (DEC8(OBJ->work_e[slot]) == 0) {
        jsr_push(0xB347);
        (void)DrawTileScript(TILE_SCRIPT, 0);
        jsr_pop();
        jsr_push(0xB34A);
        ClearObject(slot);
        jsr_pop();
        return;
    }
    for (entry = 0; entry < 0x08; entry++) {
        count = (uint8_t)(RD8(OBJ->work_e[slot]) & 0x3F);    /* read again each time round */
        if (count == table_byte(COUNT_THROWS, entry)) {
            (void)throw_piece(FindFreeSlotFrom30, slot, entry, 0x9E, COUNT_SPEEDS, 0x15,
                              0xB363, 0xB36A, 0xB36F, 0xB383);
            return;
        }
    }
}

void abi_ThrowWhileCounting12DB(void)
{
    ThrowWhileCounting12DB(cpu.x);
}

/*
 * @routine 101D:18F HomeForAWhile101D
 * @run 71:C18F
 * @stop C203
 * WHAT IT DOES: Heads for a point beside the player, speeding up, for 96 frames, then the state back.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void HomeForAWhile101D(uint8_t slot)
{
    uint8_t value, index, aim;
    Sum low, high;

    if (RD8(OBJ->substate[slot]) == 0) {
        aim = angle_to_player(slot, 0xC197);
        WR8(OBJ->work_d[slot], aim);
        WR8(OBJ->work_e[slot], 0x01);
        WR8(OBJ->work_f[slot], 0);
        WR8(OBJ->work_j[slot], 0x60);
        INC8(OBJ->substate[slot]);
        return;
    }
    value = RD8(OBJ->work_f[slot]);
    WR8(ZP->temp00, value);
    value = RD8(OBJ->work_e[slot]);
    WR8(ZP->temp01, value);
    velocity_from(RD8(OBJ->work_d[slot]), slot, 0xC1BB);
    move(slot, 0xC1BE);
    index = (uint8_t)((RD8(OBJ->start_arg[slot]) & 0x01) << 1);
    value = table_byte(HOMING_OFFSETS, index);
    WR8(ZP->temp08, value);
    value = table_byte(HOMING_OFFSETS + 1, index);
    WR8(ZP->temp09, value);
    WR8(ZP->temp0a, 0x10);
    WR8(ZP->temp0b, 0);
    aim = angle_to_offset(slot, 0xC1D8);
    value = turn_work_d(slot, aim, 0x01, 0xC1E6);
    WR8(OBJ->work_d[slot], value);
    low = add_bytes(RD8(OBJ->work_f[slot]), 0x06, false);
    WR8(OBJ->work_f[slot], low.value);
    high = add_bytes(RD8(OBJ->work_e[slot]), 0x00, low.carry);
    WR8(OBJ->work_e[slot], high.value);
    if (DEC8(OBJ->work_j[slot]) != 0) {
        return;
    }
    DEC8(OBJ->state[slot]);
}

void abi_HomeForAWhile101D(void)
{
    HomeForAWhile101D(cpu.x);
}

/*
 * @routine 101D:207 FallShedByArg101D
 * @run 71:C207
 * @stop C285
 * WHAT IT DOES: Falls (or rises with OBJ_WORK_N) shedding pieces by argument; off screen it is cleared.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FallShedByArg101D(uint8_t slot)
{
    uint8_t value, turn, mine, to;

    value = RD8(OBJ->sprite_attr[slot]);
    WR8(OBJ->sprite_attr[slot], (uint8_t)(value | 0x10));
    if (RD8(OBJ->y_hi[slot]) != 0) {
        if (RD8(OBJ->start_arg[slot]) == 0) {
            wr8(ScrollXMaxHi, 0x06);
        }
        ClearObject(slot);
        return;
    }
    if (RD8(OBJ->work_n[slot]) != 0) {
        rise_by(slot, 0x20);
        move_y(slot, 0xC284);
        return;
    }
    fall_by(slot, 0x20);
    move_y(slot, 0xC23A);
    turn = (uint8_t)(RD8(ZP->wave_counter) & 0x03);
    WR8(ZP->temp00, turn);
    mine = (uint8_t)(RD8(OBJ->start_arg[slot]) & 0x03);
    turn = RD8(ZP->temp00);
    if (mine != turn) {
        return;
    }
    if (!find_slot(FindFreeSlotFrom30, &to, 0xC24C)) {
        return;
    }
    if (RD8(OBJ->start_arg[slot]) != 0) {
        start_at_place(0x9B, slot, to, 0xC258);
    } else {
        start_at_place(0x9C, slot, to, 0xC25F);
    }
    value = random_about(0x0F, 0x08, 0xC262);
    WR8(OBJ->vx_hi[to], value);
    move_x(to, 0xC26E);
}

void abi_FallShedByArg101D(void)
{
    FallShedByArg101D(cpu.x);
}

/*
 * @routine 13FC:14D LoadScatter13FC
 * @run 70:B94D
 * @stop B99E
 * WHAT IT DOES: Loads and scatters at random, stepping from slot $10 first with an argument.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadScatter13FC(uint8_t slot)
{
    uint8_t value;

    if (RD8(OBJ->state[slot]) != 0) {
        ListMoveY13FC(slot);
        return;
    }
    load_record(slot, 0xB955);
    if (RD8(OBJ->start_arg[slot]) != 0) {
        value = table_byte(SPLINTER_STEPS, RD8(OBJ->facing_left[0x10]));
        WR8(OBJ->vx_hi[slot], value);
        WR8(OBJ->vy_hi[slot], 0x20);
        move(slot, 0xB96B);
    }
    value = random_about(0x1F, 0x10, 0xB96E);
    WR8(OBJ->vx_hi[slot], value);
    value = random_about(0x0F, 0x20, 0xB979);
    WR8(OBJ->vy_hi[slot], value);
    move(slot, 0xB984);
    value = (uint8_t)((random_byte(0xB987) & 0x03) << 1);
    put_y_word(slot, SPLINTER_SPEEDS, value);
    restart_animation(slot);
}

void abi_LoadScatter13FC(void)
{
    LoadScatter13FC(cpu.x);
}

/*
 * @routine 13FC:1A8 ListMoveY13FC
 * @run 70:B9A8
 * @stop B9BB
 * WHAT IT DOES: Plays the list at $B9BB moving along Y; cleared at its end.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ListMoveY13FC(uint8_t slot)
{
    uint8_t y = 0;

    if (step_list(slot, SPLINTER_LIST, &y, 0xB9B3) == FRAME_LIST_ENDED) {
        ClearObject(slot);
        return;
    }
    (void)ApplyVelocityY(slot);                              /* a tail jump */
}

void abi_ListMoveY13FC(void)
{
    ListMoveY13FC(cpu.x);
}

/*
 * @routine 18DC:486 LoadWaver18DC
 * @run 70:BC86
 * @stop BCDA
 * WHAT IT DOES: Loads, steps by facing and takes a heading by slot, facing and how near the player stands.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadWaver18DC(uint8_t slot)
{
    uint8_t value, base, index;

    INC8(OBJ->work_e[slot]);
    if (RD8(OBJ->state[slot]) != 0) {
        Waver18DC(slot);
        return;
    }
    load_record(slot, 0xBC91);
    WR8(OBJ->work_f[slot], 0x02);
    WR8(OBJ->work_g[slot], 0x40);
    value = table_byte(WAVER_STEPS, RD8(OBJ->facing_left[slot]));
    WR8(OBJ->vx_hi[slot], value);
    WR8(OBJ->vy_hi[slot], 0x20);
    move(slot, 0xBCAC);
    WR8(ZP->temp00, (uint8_t)(slot - WAVER_FIRST_SLOT));
    index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 2);
    base = RD8(ZP->temp00);
    WR8(ZP->temp00, (uint8_t)(index + base));
    if (distance_x(slot, 0xBCBF).distance < 0x30) {
        if (RD8(OBJ->y_lo[0]) == 0xAA) {
            base = RD8(ZP->temp00);
            WR8(ZP->temp00, (uint8_t)(base + 0x08));
        }
    }
    index = RD8(ZP->temp00);
    value = table_byte(WAVER_HEADINGS, index);
    WR8(OBJ->work_d[slot], value);
}

void abi_LoadWaver18DC(void)
{
    LoadWaver18DC(cpu.x);
}

/*
 * @routine 18DC:4EE Waver18DC
 * @run 70:BCEE
 * @stop BD3C
 * WHAT IT DOES: Flies on its heading speeding up, turning every eighth frame to a heading by facing.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void Waver18DC(uint8_t slot)
{
    uint8_t y = 0, value, aim;
    Sum low, high;

    (void)step_list(slot, WAVER_LIST, &y, 0xBCF9);
    value = RD8(OBJ->work_g[slot]);
    WR8(ZP->temp00, value);
    value = RD8(OBJ->work_f[slot]);
    WR8(ZP->temp01, value);
    velocity_from(RD8(OBJ->work_d[slot]), slot, 0xBD09);
    move(slot, 0xBD0C);
    low = add_bytes(RD8(OBJ->work_g[slot]), 0x08, false);
    WR8(OBJ->work_g[slot], low.value);
    high = add_bytes(RD8(OBJ->work_f[slot]), 0x00, low.carry);
    WR8(OBJ->work_f[slot], high.value);
    if ((RD8(OBJ->work_e[slot]) & 0x07) != 0) {
        return;
    }
    aim = table_byte(WAVER_AIMS, RD8(OBJ->facing_left[slot]));
    value = turn_work_d(slot, aim, 0x01, 0xBD38);
    WR8(OBJ->work_d[slot], value);
}

void abi_Waver18DC(void)
{
    Waver18DC(cpu.x);
}

/*
 * @routine 117F:0CF HomeBobbing117F
 * @run 71:D0CF
 * @stop D128
 * WHAT IT DOES: Heads for the point 32 above the player with a speed that swells and falls.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void HomeBobbing117F(uint8_t slot)
{
    uint8_t y = 0, value, aim, low, high;
    Sum sum;

    (void)step_list(slot, BOB_LIST, &y, 0xD0DA);
    WR8(ZP->temp08, 0);
    WR8(ZP->temp09, 0);
    WR8(ZP->temp0a, 0xE0);
    WR8(ZP->temp0b, 0xFF);
    aim = angle_to_offset(slot, 0xD0E9);
    value = turn_work_d(slot, aim, 0x01, 0xD0F7);
    WR8(OBJ->work_d[slot], value);
    WR8(ZP->temp00, 0xC0);
    WR8(ZP->temp01, 0x00);
    scale_by(ScaleByCosine, RD8(OBJ->work_h[slot]), 0xD108);
    value = RD8(OBJ->work_h[slot]);
    WR8(OBJ->work_h[slot], (uint8_t)(value + 0x02));
    low = rd8(zProduct1);
    sum = add_bytes(low, 0x40, false);
    WR8(ZP->temp00, sum.value);
    high = rd8(zProduct2);
    sum = add_bytes(high, 0x01, sum.carry);
    WR8(ZP->temp01, sum.value);
    velocity_from(RD8(OBJ->work_d[slot]), slot, 0xD124);
    move(slot, 0xD127);
}

void abi_HomeBobbing117F(void)
{
    HomeBobbing117F(cpu.x);
}

/*
 * @routine 12DD:20F ScatterFromSlot16_12DD
 * @run 71:C20F
 * @stop C255
 * WHAT IT DOES: Placed ahead of slot $10; once loaded takes a random heading and speed by its facing.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ScatterFromSlot16_12DD(uint8_t slot)
{
    uint8_t value, base;

    jsr_push(0xC214);
    (void)CopyObjectPlaceBack(0x10, slot);
    jsr_pop();
    value = table_byte(SCATTER_STEPS, RD8(OBJ->facing_left[0x10]));
    WR8(OBJ->vx_hi[slot], value);
    WR8(OBJ->vy_hi[slot], 0xE8);
    move(slot, 0xC225);
    if (RD8(OBJ->state[slot]) != 0) {
        SlowingFlight12DD(slot);
        return;
    }
    load_record(slot, 0xC22D);
    base = RD8(OBJ->facing_left[0x10]);
    value = (uint8_t)(random_byte(0xC233) & 0x7F);
    value = (uint8_t)(value + table_byte(SCATTER_HEADINGS, base));
    WR8(OBJ->work_d[slot], value);
    value = (uint8_t)((random_byte(0xC23F) & 0x1F) + 0x08);
    WR8(OBJ->work_e[slot], value);
    WR8(ZP->temp01, value);
    WR8(ZP->temp00, 0);
    velocity_from(RD8(OBJ->work_d[slot]), slot, 0xC251);
    move(slot, 0xC254);
}

void abi_ScatterFromSlot16_12DD(void)
{
    ScatterFromSlot16_12DD(cpu.x);
}

/*
 * @routine 12DD:259 SlowingFlight12DD
 * @run 71:C259
 * @stop C27D
 * WHAT IT DOES: Flies on its heading slower each frame; cleared at 0.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void SlowingFlight12DD(uint8_t slot)
{
    uint8_t y = 0, value;

    (void)step_list(slot, SLOWING_LIST, &y, 0xC264);
    WR8(ZP->temp00, 0);
    value = RD8(OBJ->work_e[slot]);
    WR8(ZP->temp01, value);
    velocity_from(RD8(OBJ->work_d[slot]), slot, 0xC271);
    move(slot, 0xC274);
    if (DEC8(OBJ->work_e[slot]) == 0) {
        ClearObject(slot);
    }
}

void abi_SlowingFlight12DD(void)
{
    SlowingFlight12DD(cpu.x);
}

/*
 * @routine 088D:18D ScatterFromWork088D
 * @run 71:C18D
 * @stop C1E7
 * WHAT IT DOES: Takes the place of the object in OBJ_WORK_D, steps at random, then random speeds; state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ScatterFromWork088D(uint8_t slot)
{
    uint8_t from, value;

    from = RD8(OBJ->work_d[slot]);
    jsr_push(0xC194);
    (void)CopyObjectPlace(from, slot);
    jsr_pop();
    value = random_about(0x1F, 0x10, 0xC198);
    WR8(OBJ->vx_hi[slot], value);
    value = random_about(0x1F, 0x18, 0xC1A3);
    WR8(OBJ->vy_hi[slot], value);
    move(slot, 0xC1AE);
    value = (uint8_t)((random_byte(0xC1B1) & 0x03) + 1);
    WR8(OBJ->work_e[slot], value);
    value = (uint8_t)((random_byte(0xC1BA) & 0x03) << 1);
    put_x_word(slot, SCATTER_X, value);
    value = (uint8_t)((random_byte(0xC1CD) & 0x03) << 1);
    put_y_word(slot, SCATTER_Y, value);
    restart_animation(slot);
    INC8(OBJ->state[slot]);
}

void abi_ScatterFromWork088D(void)
{
    ScatterFromWork088D(cpu.x);
}
