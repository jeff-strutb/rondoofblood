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
#include "calls_b17.h"
#include "calls_b23.h"

/* ROL of A through the carry. */
static void load_record(uint8_t slot, uint16_t ret)
{
    uint8_t nz;
    bool carry;

    jsr_push(ret);
    (void)LoadObjectRecord(slot, &nz, &carry);
    jsr_pop();
}

static void sound(uint8_t command, uint8_t x, uint8_t y, uint16_t ret)
{
    jsr_push(ret);
    (void)SoundCommand(command, x, y);
    jsr_pop();
}

static FrameStep step_list(uint8_t slot, uint16_t list, bool low_first, uint16_t ret)
{
    uint8_t y = 0;                              /* StepObjectFrames only returns through it */
    FrameStep step;

    if (low_first) {
        WR8(ZP->temp10, (uint8_t)list);
        WR8(ZP->temp11, (uint8_t)(list >> 8));
    } else {
        WR8(ZP->temp11, (uint8_t)(list >> 8));
        WR8(ZP->temp10, (uint8_t)list);
    }
    jsr_push(ret);
    step = StepObjectFrames(slot, &y);
    jsr_pop();
    return step;
}

static void clear_slot(uint8_t object, uint16_t ret)
{
    jsr_push(ret);
    ClearObjectInY(object);
    jsr_pop();
}

static void start_at_place(uint8_t kind, uint8_t from, uint8_t to, uint16_t ret)
{
    jsr_push(ret);
    (void)StartObjectAtPlace(kind, from, to);
    jsr_pop();
}

static void move_x(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocityX(slot);
    jsr_pop();
}

static void move_y(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocityY(slot);
    jsr_pop();
}

static FrameStep step_list_at(uint8_t slot, uint8_t index, uint16_t table, uint8_t *exit_y, uint16_t ret)
{
    uint8_t byte;
    FrameStep step;

    index = (uint8_t)(index << 1);
    byte = rd8((uint16_t)(table + index));
    WR8(ZP->temp10, byte);
    byte = rd8((uint16_t)(table + 1 + index));
    WR8(ZP->temp11, byte);
    *exit_y = index;
    jsr_push(ret);
    step = StepObjectFrames(slot, exit_y);
    jsr_pop();
    return step;
}

static void move(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocity(slot);
    jsr_pop();
}

static bool find_free_30(uint8_t *to, uint16_t ret)
{
    uint8_t found_a;
    bool found;

    jsr_push(ret);
    *to = FindFreeSlotFrom30(&found_a, &found);
    jsr_pop();
    return found;
}

static RandomResult random_(uint16_t ret)
{
    RandomResult r;

    jsr_push(ret);
    r = NextRandom();
    jsr_pop();
    return r;
}

static uint8_t side_bit(uint8_t slot, uint16_t ret)
{
    SideResult side;

    jsr_push(ret);
    side = SideOfPlayer(slot);
    jsr_pop();
    return (uint8_t)(side.sides & 0x01);
}

static void add_vy(uint8_t slot, uint8_t value, bool carry)
{
    uint8_t byte;
    Sum sum;

    byte = RD8(OBJ->vy_lo[slot]);
    sum = add_bytes(byte, value, carry);
    WR8(OBJ->vy_lo[slot], sum.value);
    byte = RD8(OBJ->vy_hi[slot]);
    sum = add_bytes(byte, 0x00, sum.carry);
    WR8(OBJ->vy_hi[slot], sum.value);
}

static void velocity_from_angle(uint8_t angle, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)SetVelocityFromAngle(angle, slot);
    jsr_pop();
}

static PlayerDistance near_x(uint8_t slot, uint16_t ret)
{
    PlayerDistance d;

    jsr_push(ret);
    d = DistanceXToPlayer(slot);
    jsr_pop();
    return d;
}

static void negate_x(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)NegateVelocityX(slot);
    jsr_pop();
}

static void resident(uint8_t slot, uint16_t ret, uint16_t run)
{
    cpu.x = slot;
    call_routine(ret, run);
}

static void resident_a(uint8_t slot, uint8_t a, uint16_t ret, uint16_t run)
{
    cpu.a = a;
    abi_nz(a);
    resident(slot, ret, run);
}

static void bounce_then_open(uint8_t slot, uint8_t y, uint16_t counts, uint16_t kinds)
{
    uint8_t which, count, entry, value, bit;

    sound(0x19, slot, y, 0xA8C1);
    cpu.y = y;
    resident_a(slot, 0x01, 0xA8C6, 0xA90B);      /* StartDebrisBurst takes A, X and the Y it keeps */
    which = RD8(OBJ->work_e[slot]);
    (void)INC8(OBJ->work_d[slot]);
    count = RD8(OBJ->work_d[slot]);
    if (count < rd8((uint16_t)(counts + which))) {
        entry = (uint8_t)((uint8_t)(RD8(OBJ->work_d[slot]) - 1) << 1);
        entry = (uint8_t)(entry + RD8(OBJ->work_e[slot]));
        value = rd8((uint16_t)(kinds + 1 + entry));
        WR8(OBJ->vx_hi[slot], value);
        value = rd8((uint16_t)(kinds + 2 + entry));
        WR8(OBJ->vy_hi[slot], value);
        move(slot, 0xA8ED);
        return;
    }
    cpu.x = slot;                                /* the resident bit mask takes the index in Y */
    cpu.y = RD8(OBJ->start_arg[slot]);
    cpu.a = count;
    call_routine(0xA8F4, 0xA855);
    bit = cpu.a;
    WR8(ZP->field8f, (uint8_t)(bit | RD8(ZP->field8f)));
    which = RD8(OBJ->work_e[slot]);
    value = rd8((uint16_t)(kinds + which));
    WR8(OBJ->kind[slot], value);
    WR8(OBJ->state[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
}

static void halve_vy(uint8_t slot)
{
    bool carry = (RD8(OBJ->vy_hi[slot]) & 0x80) != 0;

    carry = ROR8(OBJ->vy_hi[slot], carry);
    (void)ROR8(OBJ->vy_lo[slot], carry);
}

/*
 * @routine 117A:0BC BounceThenOpen117A
 * @run 70:A8BC
 * WHAT IT DOES: A hit piece bounces a few times (sound $19), then notes itself broken in zField8F and becomes what it holds.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BounceThenOpen117A(uint8_t slot, uint8_t y)
{
    bounce_then_open(slot, y, 0xB072, 0xB077);
}

void abi_BounceThenOpen117A(void)
{
    BounceThenOpen117A(cpu.x, cpu.y);
}

/*
 * @routine 161A:0BC BounceThenOpen161A
 * @run 70:A8BC
 * WHAT IT DOES: A hit piece bounces a few times (sound $19), then notes itself broken in zField8F and becomes what it holds.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BounceThenOpen161A(uint8_t slot, uint8_t y)
{
    bounce_then_open(slot, y, 0xB0A2, 0xB0A7);
}

void abi_BounceThenOpen161A(void)
{
    BounceThenOpen161A(cpu.x, cpu.y);
}

/*
 * @routine 101E:4A5 LeadOrLaunch101E
 * @run 71:CCA5
 * WHAT IT DOES: While slot $10's OBJ_WORK_M is 1 follows the trail at its lag; else launches on its own angle, state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LeadOrLaunch101E(uint8_t slot)
{
    uint8_t value, index;

    resident(slot, 0xCCA8, 0xCC2B);              /* follow the previous piece */
    if (RD8(OBJ->work_m[0x10]) != 0x01) {
        WR8(OBJ->work_j[slot], 0);
        WR8(ZP->temp00, 0);
        value = RD8(OBJ->work_i[slot]);
        WR8(ZP->temp01, value);
        value = RD8(OBJ->work_e[slot]);
        velocity_from_angle(value, slot, 0xCCBF);
        halve_vy(slot);
        move(slot, 0xCCCC);
        (void)INC8(OBJ->state[slot]);
        return;
    }
    index = RD8(OBJ->work_d[slot]);
    index = rd8((uint16_t)(0xCC1B + index));
    WR8(ZP->temp00, 0);
    value = RD8(OBJ->work_i[slot]);
    WR8(ZP->temp01, value);
    value = rd8((uint16_t)(0xC7FC + index));
    WR8(OBJ->work_e[slot], value);
    velocity_from_angle(value, slot, 0xCCE7);
    halve_vy(slot);
    move(slot, 0xCCF4);
}

void abi_LeadOrLaunch101E(void)
{
    LeadOrLaunch101E(cpu.x);
}

/*
 * @routine 12DD:482 WalkByStateList12DD
 * @run 71:C482
 * WHAT IT DOES: On each new frame of the state's list walks at OBJ_WORK_E's speed, turning at walls.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WalkByStateList12DD(uint8_t slot)
{
    AxisMove moved;
    uint8_t y, entry, value, hit;

    if (step_list_at(slot, (uint8_t)(RD8(OBJ->state[slot]) - 0x02), 0xC4D6, &y, 0xC497) != FRAME_CHANGED) {
        return;
    }
    entry = (uint8_t)(RD8(OBJ->work_e[slot]) << 1);
    value = rd8((uint16_t)(0xC4D3 + entry));
    WR8(OBJ->vx_hi[slot], value);
    value = rd8((uint16_t)(0xC4D2 + entry));
    WR8(OBJ->vx_lo[slot], value);
    jsr_push(0xC4AD);
    moved = ApplyVelocityX(slot);
    jsr_pop();
    WR8(ZP->product.mid, 0x06);
    (void)axis_move_flags_shim(moved);           /* the move's C goes into the probe */
    jsr_push(0xC4B6);
    (void)ProbeTerrain(0x02, slot, entry, (cpu.p & P_C) != 0);
    jsr_pop();
    entry = (uint8_t)(((RD8(OBJ->vx_hi[slot]) >> 7) ^ 0x01) << 1);   /* two ROLs and AND #1: bit 7 */
    hit = rd8((uint16_t)(TileHit + entry));
    hit = (uint8_t)(hit | rd8((uint16_t)(TileHit + 1 + entry)));
    if ((hit & 0x02) == 0) {
        return;
    }
    jsr_push(0xC4CF);
    (void)NegateVelocityX(slot);
    jsr_pop();
    (void)ApplyVelocityX(slot);
}

void abi_WalkByStateList12DD(void)
{
    WalkByStateList12DD(cpu.x);
}

/*
 * @routine 16CC:4A5 DropThenScatter16CC
 * @run 70:BCA5
 * WHAT IT DOES: Falls to Y $B8 and breaks into six numbered kind $2C pieces.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DropThenScatter16CC(uint8_t slot)
{
    uint8_t to, value;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xBCAD);
        WR8(OBJ->sprite_attr[slot], 0x10);
        WR8(OBJ->frame[slot], 0x1F);
        return;
    }
    add_vy(slot, 0x18, false);
    move_y(slot, 0xBCCC);
    if (RD8(OBJ->y_lo[slot]) < 0xB8) {
        return;
    }
    WR8(OBJ->y_lo[slot], 0xB8);
    WR8(ZP->temp00, 0);
    do {
        if (!find_free_30(&to, 0xBCDD)) {
            break;
        }
        start_at_place(0x2C, slot, to, 0xBCE4);
        value = RD8(ZP->temp00);
        WR8(OBJ->start_arg[to], value);
        (void)INC8(ZP->temp00);
    } while (RD8(ZP->temp00) < 0x06);
    ClearObject(slot);
}

void abi_DropThenScatter16CC(void)
{
    DropThenScatter16CC(cpu.x);
}

/*
 * @routine 0EC0:3CC SwitchPlatform0EC0
 * @run 71:DBCC
 * WHAT IT DOES: Stood on: starts a kind $4A object with a count, goes down, holds the player, state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SwitchPlatform0EC0(uint8_t slot)
{
    uint8_t value;

    WR8(ZP->temp08, 0x30);
    WR8(ZP->temp09, 0x16);
    resident_a(slot, 0x16, 0xDBD7, 0xAA35);      /* the contact test: C on it */
    if ((cpu.p & P_C) == 0) {
        return;
    }
    clear_slot(0x10, 0xDBDE);
    start_at_place(0x4A, slot, 0x10, 0xDBE3);
    value = RD8(OBJ->work_g[slot]);
    WR8(OBJ->start_arg[0x10], value);
    if (value < 0x03) {
        (void)INC8(OBJ->work_g[slot]);
    }
    WR8(OBJ->vy_hi[slot], 0x01);
    WR8(OBJ->vy_lo[slot], 0x40);
    WR8(OBJ->work_d[slot], 0x01);
    WR8(OBJ->work_e[slot], 0x80);
    WR8(OBJ->work_e[0], 0xC0);
    wr8(PlayerStartPose, 0x02);
    WR8(OBJ->work_f[0], 0);
    value = RD8(OBJ->loop_flags[slot]);
    WR8(OBJ->loop_flags[slot], (uint8_t)(value | 0x01));
    (void)INC8(OBJ->state[slot]);
}

void abi_SwitchPlatform0EC0(void)
{
    SwitchPlatform0EC0(cpu.x);
}

/*
 * @routine 0EC0:59F ReleaseOnStateChange0EC0
 * @run 71:DD9F
 * WHAT IT DOES: When $DC1D changes the state, throws the item for OBJ_WORK_G (by zField93 for the last).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ReleaseOnStateChange0EC0(uint8_t slot)
{
    uint8_t state, value, index;

    state = RD8(OBJ->state[slot]);
    push8(state);
    resident(slot, 0xDDA6, 0xDC1D);
    state = pull8();
    if (state == RD8(OBJ->state[slot])) {
        return;
    }
    index = RD8(OBJ->work_g[slot]);
    value = rd8((uint16_t)(0xDDF0 + index));
    if (value == 0xFF) {
        index = 0;
        if (RD8(ZP->field93) == 0x07) {
            index++;
        }
        value = rd8((uint16_t)(0xDDF4 + index));
    }
    clear_slot(0x11, 0xDDC6);
    jsr_push(0xDDC9);
    (void)StartObjectAtPlace(value, slot, 0x11);
    jsr_pop();
    value = RD8(OBJ->y_lo[0x11]);
    WR8(OBJ->y_lo[0x11], (uint8_t)(0xE8 + value));
    value = RD8(OBJ->x_lo[0x11]);
    WR8(OBJ->x_lo[0x11], (uint8_t)(0xF0 + value));
    WR8(OBJ->vy_hi[0x11], 0xFA);
    WR8(OBJ->vx_hi[0x11], 0x01);
    WR8(OBJ->vx_lo[0x11], 0x80);
    WR8(OBJ->invuln_timer[0x11], 0x50);
}

void abi_ReleaseOnStateChange0EC0(void)
{
    ReleaseOnStateChange0EC0(cpu.x);
}

/*
 * @routine 117E:005 LoadLeapByKind117E
 * @run 71:C805
 * WHAT IT DOES: Loads and leaps: by OBJ_WORK_E, or for 2 by the distance to the player; mirrored by facing.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadLeapByKind117E(uint8_t slot)
{
    uint8_t kind, entry, value;

    load_record(slot, 0xC808);
    resident(slot, 0xC80B, 0xC86C);              /* the speed by OBJ_WORK_E */
    WR8(OBJ->work_f[slot], 0x38);
    kind = RD8(OBJ->work_e[slot]);
    if (kind != 0x02) {
        entry = (uint8_t)(kind << 1);
        value = rd8((uint16_t)(0xC857 + entry));
        WR8(OBJ->vx_hi[slot], value);
        value = rd8((uint16_t)(0xC856 + entry));
        WR8(OBJ->vx_lo[slot], value);
        WR8(OBJ->vy_hi[slot], 0);
        WR8(OBJ->vy_lo[slot], 0);
    } else {
        entry = (uint8_t)((near_x(slot, 0xC83C).distance >> 5) << 1);
        value = rd8((uint16_t)(0xC85D + entry));
        WR8(OBJ->vx_hi[slot], value);
        value = rd8((uint16_t)(0xC85C + entry));
        WR8(OBJ->vx_lo[slot], value);
        WR8(OBJ->vy_hi[slot], 0xFB);
    }
    if (RD8(OBJ->facing_left[slot]) == 0) {
        return;
    }
    negate_x(slot, 0xC833);
    WR8(OBJ->work_d[slot], 0x01);
}

void abi_LoadLeapByKind117E(void)
{
    LoadLeapByKind117E(cpu.x);
}

/*
 * @routine 161E:33B LoadColumnOfFour161E
 * @run 71:CB3B
 * WHAT IT DOES: The first of four starts three more, $20 apart to the left; the fourth shows frame 4.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadColumnOfFour161E(uint8_t slot)
{
    uint8_t value, to;
    Sum sum;

    load_record(slot, 0xCB3E);
    value = RD8(OBJ->start_arg[slot]);
    WR8(OBJ->work_g[slot], value);
    value = (uint8_t)(value & 0x0F);
    WR8(OBJ->start_arg[slot], value);
    value = (uint8_t)(value & 0x03);
    WR8(OBJ->work_d[slot], value);
    if (value == 0) {
        WR8(ZP->temp00, 0x03);
        to = (uint8_t)(slot + 1);
        do {
            clear_slot(to, 0xCB5A);
            start_at_place(0xA1, slot, to, 0xCB5F);
            value = (uint8_t)(RD8_IDX((uint16_t)(COL(OBJ->work_g) - 1), to) + 1);
            WR8(OBJ->start_arg[to], value);
            WR8(OBJ->work_g[to], value);
            value = RD8_IDX((uint16_t)(COL(OBJ->x_lo) - 1), to);
            sum = sub_bytes(value, 0x20, true);
            WR8(OBJ->x_lo[to], sum.value);
            value = RD8_IDX((uint16_t)(COL(OBJ->x_hi) - 1), to);
            sum = sub_bytes(value, 0x00, sum.carry);
            WR8(OBJ->x_hi[to], sum.value);
            to++;
        } while (DEC8(ZP->temp00) != 0);
    }
    if (RD8(OBJ->work_d[slot]) != 0x03) {
        return;
    }
    WR8(OBJ->frame[slot], 0x04);
}

void abi_LoadColumnOfFour161E(void)
{
    LoadColumnOfFour161E(cpu.x);
}

/*
 * @routine 101E:7F5 GateStates101E
 * @run 71:CFF5
 * WHAT IT DOES: In state 0 loads the gate and starts its marker (the code of StartMarkerLeft101F); other states go to $D027.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void GateStates101E(uint8_t slot)
{
    bool marked;

    if (RD8(OBJ->state[slot]) != 0) {
        cpu.x = slot;
        cpu.a = RD8(OBJ->state[slot]);                    /* the LDA before the BNE: GateLaterStates101F takes it */
        abi_nz(cpu.a);
        run_routine(0xD027);
        return;
    }
    load_record(slot, 0xCFFD);
    WR8(OBJ->frame[slot], 0x12);
    marked = RD8_IDX((uint16_t)(COL(OBJ->kind) - 2), slot) == 0xBB;
    StartMarkerLeft101F(slot, marked);
}

void abi_GateStates101E(void)
{
    GateStates101E(cpu.x);
}

/*
 * @routine 10CD:035 LoadDelaysAtRandom10CD
 * @run 71:C035
 * WHAT IT DOES: Loads random waits and speeds, by the start argument or the player's side.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadDelaysAtRandom10CD(uint8_t slot)
{
    RandomResult r;
    uint8_t index, value;

    load_record(slot, 0xC038);
    if (RD8(OBJ->start_arg[slot]) != 0) {
        r = random_(0xC040);
        WR8(OBJ->work_d[slot], (uint8_t)((r.value & 0x3F) + 0xA0));
        r = random_(0xC04B);
        value = rd8((uint16_t)(0xC08E + (r.value & 0x03)));
        WR8(OBJ->work_g[slot], value);
    } else {
        index = side_bit(slot, 0xC059);
        r = random_(0xC05F);
        WR8(OBJ->work_d[slot], (uint8_t)((r.value & 0x7F) + rd8((uint16_t)(0xC088 + index))));
        r = random_(0xC06B);
        value = rd8((uint16_t)(0xC08A + (r.value & 0x03)));
        WR8(OBJ->work_g[slot], value);
    }
    r = random_(0xC077);
    index = (uint8_t)((r.value & 0x03) << 1);
    value = rd8((uint16_t)(0xC092 + index));
    WR8(OBJ->work_f[slot], value);
    value = rd8((uint16_t)(0xC093 + index));
    WR8(OBJ->work_e[slot], value);
}

void abi_LoadDelaysAtRandom10CD(void)
{
    LoadDelaysAtRandom10CD(cpu.x);
}

/*
 * @routine 1020:1EA DriftingBackground1020
 * @run 71:D9EA
 * WHAT IT DOES: A drifting piece by slot and speed, wrapped from the left edge to the right.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DriftingBackground1020(uint8_t slot)
{
    uint8_t value, entry;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xD9F2);
        WR8(OBJ->sprite_attr[slot], 0x10);
        WR8(OBJ->sprite_flip[slot], 0x80);
        WR8(OBJ->work_d[slot], (uint8_t)(slot & 0x03));
        value = rd8((uint16_t)(0xD9E2 + (uint8_t)(slot - 0x48)));
        WR8(OBJ->y_lo[slot], value);
        return;
    }
    if (RD8(OBJ->start_arg[slot]) == 0) {
        entry = (uint8_t)((RD8(OBJ->work_d[slot]) & 0x03) << 1);
        value = rd8((uint16_t)(0xDA5A + entry));
        WR8(OBJ->vx_lo[slot], value);
        value = rd8((uint16_t)(0xDA5B + entry));
        WR8(OBJ->vx_hi[slot], value);
        move_x(slot, 0xDA29);
    }
    resident(slot, 0xDA2C, 0xDA3E);
    if (RD8(OBJ->x_hi[slot]) != 0xFF) {
        return;
    }
    if ((RD8(OBJ->x_lo[slot]) & 0x80) != 0) {
        return;
    }
    WR8(OBJ->x_hi[slot], 0x01);
}

void abi_DriftingBackground1020(void)
{
    DriftingBackground1020(cpu.x);
}

/*
 * @routine 072D:039 SparkFromSlot10_072D
 * @run 71:C039
 * WHAT IT DOES: A spark thrown from slot $10, falling until its list ends.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SparkFromSlot10_072D(uint8_t slot)
{
    RandomResult r;
    uint8_t value;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xC041);
        value = RD8(OBJ->sprite_flip[0x10]);
        WR8(OBJ->sprite_flip[slot], value);
        r = random_(0xC04A);
        WR8(OBJ->vx_hi[slot], (uint8_t)((r.value & 0x0F) - 0x08));
        WR8(OBJ->vy_hi[slot], 0xE0);
        move(slot, 0xC05A);
        WR8(OBJ->vx_hi[slot], 0);
        WR8(OBJ->vx_lo[slot], 0);
        WR8(OBJ->vy_hi[slot], 0x02);
        WR8(OBJ->vy_lo[slot], 0);
        return;
    }
    if (step_list(slot, 0xC08E, true, 0xC074) == FRAME_LIST_ENDED) {
        ClearObject(slot);
        return;
    }
    add_vy(slot, 0x18, false);
    move_y(slot, 0xC08D);
}

void abi_SparkFromSlot10_072D(void)
{
    SparkFromSlot10_072D(cpu.x);
}

/*
 * @routine 10CC:2F9 SlideWithCosine10CC
 * @run 70:BAF9
 * WHAT IT DOES: Slides at the facing's speed, with a cosine sway while OBJ_WORK_N is 0, until it lands.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SlideWithCosine10CC(uint8_t slot)
{
    uint8_t value, entry;
    Sum sum;

    if (RD8(OBJ->work_n[slot]) == 0) {
        WR8(ZP->temp00, 0x50);
        WR8(ZP->temp01, 0x00);
        value = RD8(OBJ->work_g[slot]);
        jsr_push(0xBB0C);
        (void)ScaleByCosine(value);
        jsr_pop();
        value = RD8(OBJ->work_g[slot]);
        WR8(OBJ->work_g[slot], (uint8_t)(value + 0x02));
        entry = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
        value = rd8(zProduct1);
        sum = add_bytes(value, rd8((uint16_t)(0xBB48 + entry)), false);
        WR8(OBJ->vx_lo[slot], sum.value);
        value = rd8(zProduct2);
        sum = add_bytes(value, rd8((uint16_t)(0xBB49 + entry)), sum.carry);
        WR8(OBJ->vx_hi[slot], sum.value);
        jsr_push(0xBB30);
        (void)StopOnLanding(0x04, slot, entry, false);
        jsr_pop();
        return;
    }
    entry = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    value = rd8((uint16_t)(0xBB48 + entry));
    WR8(OBJ->vx_lo[slot], value);
    value = rd8((uint16_t)(0xBB49 + entry));
    WR8(OBJ->vx_hi[slot], value);
    jsr_push(0xBB47);
    (void)StopOnLanding(0x04, slot, entry, false);
    jsr_pop();
}

void abi_SlideWithCosine10CC(void)
{
    SlideWithCosine10CC(cpu.x);
}
