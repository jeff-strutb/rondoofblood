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
#include "calls_b12.h"
#include "calls_b22.h"

static void restart_animation(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
}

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

static void clear_this(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    ClearObject(slot);
    jsr_pop();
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

static void copy_back(uint8_t from, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)CopyObjectPlaceBack(from, slot);
    jsr_pop();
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

static void turn_work_angle(uint8_t slot, uint8_t target, uint8_t step, uint16_t ret)
{
    TurnAngleResult turned;
    uint8_t value;

    WR8(ZP->temp02, target);
    WR8(ZP->temp00, step);
    value = RD8(OBJ->work_d[slot]);
    WR8(ZP->temp01, value);
    jsr_push(ret);
    turned = TurnAngleToward();
    jsr_pop();
    WR8(OBJ->work_d[slot], turned.equal ? turned.angle : turned.last.value);
}

static void step_list_y(uint8_t slot, uint16_t list, bool low_first, uint8_t *y, uint16_t ret)
{
    if (low_first) {
        WR8(ZP->temp10, (uint8_t)list);
        WR8(ZP->temp11, (uint8_t)(list >> 8));
    } else {
        WR8(ZP->temp11, (uint8_t)(list >> 8));
        WR8(ZP->temp10, (uint8_t)list);
    }
    jsr_push(ret);
    (void)StepObjectFrames(slot, y);
    jsr_pop();
}

static void resident_y(uint8_t slot, uint8_t y, uint16_t ret, uint16_t run)
{
    cpu.y = y;
    resident(slot, ret, run);
}

/*
 * @routine 12DC:491 SteerAndBob12DC
 * @run 70:BC91
 * WHAT IT DOES: Turns OBJ_WORK_D toward the facing's angle and adds a cosine bob into OBJ_WORK_E-F, restarted each cycle.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
uint8_t SteerAndBob12DC(uint8_t slot, bool *carry)
{
    uint8_t facing, target;

    facing = RD8(OBJ->facing_left[slot]);
    target = rd8((uint16_t)(0xBCD9 + facing));
    turn_work_angle(slot, target, 0x08, 0xBCA5);
    *carry = WaveAccumulate12DC(slot);
    return facing;
}

void abi_SteerAndBob12DC(void)
{
    bool carry;

    cpu.y = SteerAndBob12DC(cpu.x, &carry);     /* the Y and carry its callers carry on */
    abi_flag(P_C, carry);
}

/*
 * @routine 101E:1A2 SteerAndBob101E
 * @run 71:C9A2
 * WHAT IT DOES: Turns OBJ_WORK_D toward angle $40 and adds a cosine bob into OBJ_WORK_E-F; each cycle restarts it with OBJ_WORK_J $80.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SteerAndBob101E(uint8_t slot)
{
    uint8_t value;
    Sum sum;

    turn_work_angle(slot, 0x40, 0x08, 0xC9B2);
    WR8(ZP->temp00, 0x00);
    WR8(ZP->temp01, 0x02);
    value = RD8(OBJ->work_g[slot]);
    jsr_push(0xC9C3);
    (void)ScaleByCosine(value);
    jsr_pop();
    value = RD8(OBJ->work_f[slot]);
    sum = add_bytes(value, rd8(zProduct1), false);
    WR8(OBJ->work_f[slot], sum.value);
    value = RD8(OBJ->work_e[slot]);
    sum = add_bytes(value, rd8(zProduct2), sum.carry);
    WR8(OBJ->work_e[slot], sum.value);
    value = RD8(OBJ->work_g[slot]);
    sum = add_bytes(value, 0x04, false);
    WR8(OBJ->work_g[slot], sum.value);
    if (!sum.carry) {
        return;
    }
    WR8(OBJ->work_e[slot], 0);
    WR8(OBJ->work_f[slot], 0);
    WR8(OBJ->work_j[slot], 0x80);
}

void abi_SteerAndBob101E(void)
{
    SteerAndBob101E(cpu.x);
}

/*
 * @routine 12DB:2F4 SpiralDown12DB
 * @run 70:B2F4
 * WHAT IT DOES: Circles at half the Y speed while OBJ_WORK_D opens to $8E; off the left, placed at Y $50 for the next state.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpiralDown12DB(uint8_t slot)
{
    uint8_t value;
    bool carry;

    if (RD8(OBJ->work_d[slot]) < 0x8E) {
        value = RD8(OBJ->work_d[slot]);
        WR8(OBJ->work_d[slot], (uint8_t)(value + 0x03));
    }
    WR8(ZP->temp00, 0x80);
    WR8(ZP->temp01, 0x03);
    value = RD8(OBJ->work_d[slot]);
    velocity_from_angle(value, slot, 0xB312);
    carry = (RD8(OBJ->vy_hi[slot]) & 0x80) != 0;  /* halves the Y speed, keeping its sign */
    carry = ROR8(OBJ->vy_hi[slot], carry);
    (void)ROR8(OBJ->vy_lo[slot], carry);
    move(slot, 0xB31F);
    if (RD8(OBJ->x_hi[slot]) != 0) {
        return;
    }
    if (RD8(OBJ->x_lo[slot]) >= 0x10) {
        return;
    }
    WR8(OBJ->frame[slot], 0);
    WR8(OBJ->y_lo[slot], 0x50);
    WR8(OBJ->work_e[slot], 0x80);
    (void)INC8(OBJ->state[slot]);
}

void abi_SpiralDown12DB(void)
{
    SpiralDown12DB(cpu.x);
}

/*
 * @routine 0E0B:3AF ChooseAttack0E0B
 * @run 70:B3AF
 * WHAT IT DOES: Picks the next attack: by the health and a count when the player is near in height, at random when not; 0 means state 4.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChooseAttack0E0B(uint8_t slot)
{
    PlayerDistance d;
    RandomResult r;
    uint8_t pick, value, index;

    jsr_push(0xB3B2);
    d = DistanceYToPlayer(slot);
    jsr_pop();
    if (d.distance >= 0x30) {
        r = random_(0xB3B9);
        pick = (uint8_t)((r.value & 0x01) + 0x04);
    } else {
        value = (uint8_t)((RD8(OBJ->health[slot]) >> 1) & 0xF0);
        WR8(ZP->temp00, value);
        index = (uint8_t)(RD8(OBJ->work_g[slot]) & 0x0F);
        index = (uint8_t)(index + RD8(ZP->temp00));
        (void)INC8(OBJ->work_g[slot]);
        pick = rd8((uint16_t)(0xB3F8 + index));
        if (pick == 0) {
            WR8(OBJ->state[slot], 0x04);
            WR8(OBJ->substate[slot], 0);
            return;
        }
    }
    value = rd8((uint16_t)(0xB428 + pick));
    WR8(OBJ->substate[slot], value);
    value = side_bit(slot, 0xB3EC);
    WR8(OBJ->facing_left[slot], value);
    restart_animation(slot);
}

void abi_ChooseAttack0E0B(void)
{
    ChooseAttack0E0B(cpu.x);
}

/*
 * @routine 0EC0:44A PlatformCarry0EC0
 * @run 71:DC4A
 * WHAT IT DOES: A moving platform: carries the player at its speed; the first step on it at Y $BC starts it down.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PlatformCarry0EC0(uint8_t slot)
{
    uint8_t value;

    WR8(ZP->temp08, 0x30);
    WR8(ZP->temp09, 0x16);
    resident_a(slot, 0x16, 0xDC55, 0xAA35);      /* the contact test: C on it */
    if ((cpu.p & P_C) == 0) {
        if (RD8(OBJ->work_d[slot]) != 0) {
            WR8(OBJ->work_e[slot], 0x08);
        }
        WR8(OBJ->work_d[slot], 0);
        return;
    }
    value = rd8(zPlayerPush);
    wr8(zPlayerPush, (uint8_t)((value | 0x10) & 0xF9));
    value = RD8(OBJ->vx_lo[slot]);
    wr8(zPushXLo, value);
    value = RD8(OBJ->vx_hi[slot]);
    wr8(zPushXHi, value);
    if (RD8(OBJ->work_d[slot]) == 0) {
        if (RD8(OBJ->y_lo[slot]) == 0xBC) {
            WR8(OBJ->vy_hi[slot], 0x01);
            WR8(OBJ->vy_lo[slot], 0x40);
        }
    }
    WR8(OBJ->work_d[slot], 0x01);
}

void abi_PlatformCarry0EC0(void)
{
    PlatformCarry0EC0(cpu.x);
}

/*
 * @routine 161F:5DE BreakableDoor161F
 * @run 71:D5DE
 * WHAT IT DOES: A door that first needs a hit with kind 7 in slot 5 (PlayerKind7Caught set); then a weak hit takes the route in the start argument.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BreakableDoor161F(uint8_t slot, uint8_t y)
{
    uint8_t value;

    if (RD8(OBJ->work_f[slot]) == 0) {
        if (RD8(OBJ->hit_taken[slot]) == 0) {
            return;
        }
        if (RD8(OBJ->kind[5]) != 0x07) {
            return;
        }
        wr8(PlayerKind7Caught, 0x01);
        (void)INC8(OBJ->work_f[slot]);
    }
    value = (uint8_t)(rd8(StageDoorHeld) ^ 0x01);
    if ((uint8_t)(value & rd8(PlayerDoorReady)) == 0) {
        return;
    }
    value = RD8(OBJ->hit_taken[slot]);
    if (value == 0) {
        return;
    }
    if (value >= 0x03) {
        return;
    }
    value = (uint8_t)((RD8(OBJ->start_arg[slot]) & 0x0F) + 1);
    WR8(ZP->field8c, value);
    WR8(ZP->sub_step, 0x03);
    sound(0x85, slot, y, 0xD61B);
    (void)INC8(OBJ->state[slot]);
    WR8(OBJ->work_e[slot], 0);
    WR8(OBJ->work_d[slot], 0x04);
}

void abi_BreakableDoor161F(void)
{
    BreakableDoor161F(cpu.x, cpu.y);
}

/*
 * @routine 0B4D:03B WaterByLeader0B4D
 * @run 71:C03B
 * WHAT IT DOES: Rides $80 above slot $10 for OBJ_WORK_D counts, flickering, waving the water line; then the line off and cleared.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WaterByLeader0B4D(uint8_t slot)
{
    uint8_t value, entry;
    Sum sum;

    copy_back(0x10, slot, 0xC040);
    value = RD8(OBJ->y_lo[slot]);
    sum = sub_bytes(value, 0x80, true);
    WR8(OBJ->y_lo[slot], sum.value);
    value = RD8(OBJ->y_hi[slot]);
    sum = sub_bytes(value, 0x00, sum.carry);
    WR8(OBJ->y_hi[slot], sum.value);
    value = RD8(OBJ->facing_left[0x10]);
    WR8(OBJ->facing_left[slot], value);
    value = rd8((uint16_t)(0xC085 + (RD8(OBJ->work_d[slot]) & 0x01)));
    WR8(OBJ->frame[slot], value);
    entry = (uint8_t)((RD8(OBJ->work_d[slot]) & 0x03) << 1);
    value = rd8((uint16_t)(0xC088 + entry));
    wr8(LevelYHi, value);
    value = rd8((uint16_t)(0xC087 + entry));
    wr8(RasterWaterWanted, value);
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    wr8(LevelYHi, 0);
    wr8(RasterWaterWanted, 0);
    ClearObject(slot);
}

void abi_WaterByLeader0B4D(void)
{
    WaterByLeader0B4D(cpu.x);
}

/*
 * @routine 0E0B:472 ListThenLeapByDistance0E0B
 * @run 70:B472
 * WHAT IT DOES: At the list's end sets the raster effect and leaps at speeds by the distance to the player.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenLeapByDistance0E0B(uint8_t slot)
{
    uint8_t entry, value;

    if (step_list(slot, 0xB4BC, true, 0xB47D) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(ZP->raster_effect, 0x0B);
    WR8(ZP->raster_arg, 0xBF);
    entry = (uint8_t)((near_x(slot, 0xB48A).distance >> 5) << 2);
    value = rd8((uint16_t)(0xB4CA + entry));
    WR8(OBJ->vx_hi[slot], value);
    value = rd8((uint16_t)(0xB4C9 + entry));
    WR8(OBJ->vx_lo[slot], value);
    value = rd8((uint16_t)(0xB4CC + entry));
    WR8(OBJ->vy_hi[slot], value);
    value = rd8((uint16_t)(0xB4CB + entry));
    WR8(OBJ->vy_lo[slot], value);
    restart_animation(slot);
    (void)INC8(OBJ->substate[slot]);
    if (RD8(OBJ->facing_left[slot]) == 0) {
        return;
    }
    negate_x(slot, 0xB4BB);
}

void abi_ListThenLeapByDistance0E0B(void)
{
    ListThenLeapByDistance0E0B(cpu.x);
}

/*
 * @routine 12DD:6F9 FlyOverWater12DD
 * @run 71:C6F9
 * WHAT IT DOES: Crosses down the screen with a raster effect, cleared below.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FlyOverWater12DD(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xC701);
        WR8(OBJ->vx_hi[slot], 0x04);
        move_x(slot, 0xC709);
        WR8(OBJ->y_hi[slot], 0xFF);
        WR8(OBJ->y_lo[slot], 0x60);
        WR8(OBJ->vy_hi[slot], 0x03);
        WR8(OBJ->vy_lo[slot], 0x00);
        WR8(ZP->raster_effect, 0x0B);
        WR8(ZP->raster_arg, 0xBF);
        return;
    }
    (void)step_list(slot, 0xC743, true, 0xC731);
    move_y(slot, 0xC734);
    if (RD8(OBJ->y_hi[slot]) != 0x02) {
        return;
    }
    WR8(ZP->raster_effect, 0);
    WR8(ZP->raster_arg, 0);
    clear_this(slot, 0xC742);
}

void abi_FlyOverWater12DD(void)
{
    FlyOverWater12DD(cpu.x);
}

/*
 * @routine 072C:43F RiseTrailingDebris072C
 * @run 70:BC3F
 * WHAT IT DOES: Rises with debris every fourth count until falling; then not hit-tested and substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RiseTrailingDebris072C(uint8_t slot, uint8_t y)
{
    if ((RD8(OBJ->work_d[slot]) & 0x03) == 0) {
        sound(0x23, slot, y, 0xBC4B);
        cpu.y = y;
        resident_a(slot, 0, 0xBC4F, 0xA90B);     /* StartDebrisBurst takes A, X and the Y it keeps */
    }
    (void)step_list(slot, 0xBC8A, true, 0xBC5A);
    add_vy(slot, 0x2C, false);
    move(slot, 0xBC6E);
    if ((RD8(OBJ->vy_hi[slot]) & 0x80) != 0) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->work_i[slot], 0x07);
    restart_animation(slot);
    WR8(OBJ->work_j[slot], 0x16);
    (void)INC8(OBJ->substate[slot]);
}

void abi_RiseTrailingDebris072C(void)
{
    RiseTrailingDebris072C(cpu.x, cpu.y);
}

/*
 * @routine 0E0B:302 WalkTurnOrStop0E0B
 * @run 70:B302
 * WHAT IT DOES: Walks; off the ground stops in state 3; at a wall turns round (carry set).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
bool WalkTurnOrStop0E0B(uint8_t slot, uint8_t *y)
{
    AxisMove moved;
    Probe floor;
    uint8_t entry, hit;

    jsr_push(0xB305);
    moved = ApplyVelocityX(slot);
    jsr_pop();
    WR8(ZP->product.mid, 0x04);
    (void)axis_move_flags_shim(moved);           /* the move's C goes into the probe */
    jsr_push(0xB30E);
    floor = ProbeTerrain(0x01, slot, *y, (cpu.p & P_C) != 0);
    jsr_pop();
    *y = floor.column;
    if ((floor.answer & 0x01) == 0) {
        WR8(OBJ->vx_hi[slot], 0);
        WR8(OBJ->vx_lo[slot], 0);
        WR8(OBJ->vy_hi[slot], 0);
        WR8(OBJ->vy_lo[slot], 0);
        WR8(OBJ->state[slot], 0x03);
        return false;
    }
    WR8(ZP->product.mid, 0x04);
    probe_exit_shim(floor);                      /* the first probe's C goes into the second */
    jsr_push(0xB31B);
    *y = ProbeTerrain(0x22, slot, *y, (cpu.p & P_C) != 0).column;
    jsr_pop();
    entry = (uint8_t)(((RD8(OBJ->vx_hi[slot]) >> 7) ^ 0x01) << 1);   /* two ROLs and AND #1: bit 7 */
    *y = entry;
    hit = rd8((uint16_t)(TileHit + entry));
    hit = (uint8_t)(hit | rd8((uint16_t)(TileHit + 1 + entry)));
    if ((hit & 0x02) == 0) {
        return false;
    }
    negate_x(slot, 0xB335);
    move_x(slot, 0xB338);
    return true;
}

void abi_WalkTurnOrStop0E0B(void)
{
    uint8_t y = cpu.y;
    bool turned = WalkTurnOrStop0E0B(cpu.x, &y);

    cpu.y = y;
    abi_flag(P_C, turned);                      /* its callers branch on C */
}

/*
 * @routine 0EBD:1D8 AmbushFromBehind0EBD
 * @run 71:C1D8
 * WHAT IT DOES: Far from the player and on one side, becomes kind $38 $34 to the right; on the other side goes back a state.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AmbushFromBehind0EBD(uint8_t slot)
{
    uint8_t value;
    Sum sum;

    if (rd8(zGameSubMode) == 0x03) {
        return;
    }
    if (side_bit(slot, 0xC1E2) == 0) {
        if (near_x(slot, 0xC21B).distance < 0x78) {
            return;
        }
        (void)DEC8(OBJ->state[slot]);
        return;
    }
    if (near_x(slot, 0xC1E9).distance < 0x78) {
        return;
    }
    WR8_IDX((uint16_t)(COL(OBJ->work_d) - 1), slot, 0x10);
    WR8(OBJ->kind[slot], 0x38);
    WR8(OBJ->state[slot], 0);
    value = RD8(OBJ->x_lo[slot]);
    sum = add_bytes(value, 0x34, false);
    WR8(OBJ->x_lo[slot], sum.value);
    sum = add_bytes(0x00, RD8(OBJ->x_hi[slot]), sum.carry);
    WR8(OBJ->x_hi[slot], sum.value);
    WR8(OBJ->hitbox_on[slot], 0x02);
    WR8(OBJ->loop_flags[slot], 0x60);
    cpu.x = slot;
    run_routine(0xCC24);
}

void abi_AmbushFromBehind0EBD(void)
{
    AmbushFromBehind0EBD(cpu.x);
}

/*
 * @routine 13FB:5EF LeapUntilLand13FB
 * @run 70:B5EF
 * WHAT IT DOES: Falls until it lands at Y $A8; then hit-tested, turned round, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LeapUntilLand13FB(uint8_t slot, uint8_t y)
{
    AxisMove moved;
    uint8_t value;
    Sum sum;

    step_list_y(slot, 0xB63A, true, &y, 0xB5FA);
    resident_y(slot, y, 0xB5FD, 0xB63F);         /* the spawn: it leaves the Y the probe takes */
    jsr_push(0xB600);
    moved = ApplyVelocity(slot);
    jsr_pop();
    WR8(ZP->product.mid, 0x04);
    (void)axis_move_flags_shim(moved);           /* the move's C goes into the probe */
    jsr_push(0xB609);
    (void)ProbeTerrain(0x22, slot, cpu.y, (cpu.p & P_C) != 0);
    jsr_pop();
    value = RD8(OBJ->vy_lo[slot]);
    sum = add_bytes(value, 0x80, false);
    WR8(OBJ->vy_lo[slot], sum.value);
    value = RD8(OBJ->vy_hi[slot]);
    sum = add_bytes(value, 0x00, sum.carry);
    WR8(OBJ->vy_hi[slot], sum.value);
    if ((sum.value & 0x80) != 0) {
        return;
    }
    if (RD8(OBJ->y_lo[slot]) < 0xA8) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0x02);
    value = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[slot], (uint8_t)(value ^ 0x01));
    restart_animation(slot);
    (void)INC8(OBJ->substate[slot]);
}

void abi_LeapUntilLand13FB(void)
{
    LeapUntilLand13FB(cpu.x, cpu.y);
}

/*
 * @routine 161C:19E BreakIntoSix161C
 * @run 70:B99E
 * WHAT IT DOES: Replaced by six kind $37 pieces, each with its waits and speeds.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BreakIntoSix161C(uint8_t slot)
{
    uint8_t index = 0, to, piece, value;

    do {
        wr8(zHitSlot, index);
        if (!find_free_30(&to, 0xB9A4)) {
            break;
        }
        start_at_place(0x37, slot, to, 0xB9AB);
        value = RD8(OBJ->facing_left[slot]);
        WR8(OBJ->facing_left[to], value);
        wr8(zSpreadSource, slot);
        piece = (uint8_t)(rd8(zHitSlot) << 3);
        value = rd8((uint16_t)(0xB9E9 + piece));
        WR8(OBJ->work_d[to], value);
        value = rd8((uint16_t)(0xB9EA + piece));
        WR8(OBJ->work_e[to], value);
        value = rd8((uint16_t)(0xB9EB + piece));
        WR8(OBJ->vx_hi[to], value);
        value = rd8((uint16_t)(0xB9EC + piece));
        WR8(OBJ->vx_lo[to], value);
        value = rd8((uint16_t)(0xB9ED + piece));
        WR8(OBJ->vy_hi[to], value);
        value = rd8((uint16_t)(0xB9EE + piece));
        WR8(OBJ->vy_lo[to], value);
        slot = rd8(zSpreadSource);
        index = rd8(zHitSlot);
        index++;
    } while (index < 0x06);
    ClearObject(slot);
}

void abi_BreakIntoSix161C(void)
{
    BreakIntoSix161C(cpu.x);
}

/*
 * @routine 161F:21E CrushingPlatform161F
 * @run 71:D21E
 * WHAT IT DOES: Stood on, sinks with the player, one every other frame; left, springs back to its height.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CrushingPlatform161F(uint8_t slot)
{
    uint8_t value;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xD226);
        WR8(OBJ->work_d[slot], 0x26);
        return;
    }
    WR8(ZP->temp08, 0x11);
    value = RD8(OBJ->work_d[slot]);
    WR8(ZP->temp09, value);
    resident_a(slot, value, 0xD238, 0xAA35);     /* the contact test: C on it */
    if ((cpu.p & P_C) != 0) {
        WR8(OBJ->work_e[slot], 0x01);
        value = rd8(zPlayerPush);
        wr8(zPlayerPush, (uint8_t)(value | 0x20));
        if ((rd8(zWaveCounter) & 0x01) != 0) {
            return;
        }
        wr8(zPushYHi, 0x01);
        (void)DEC8(OBJ->work_d[slot]);
        return;
    }
    jsr_push(0xD256);
    value = SideOfPlayer(slot).sides;
    jsr_pop();
    if ((value & 0x02) != 0) {
        value = rd8(zPlayerPush);
        wr8(zPlayerPush, (uint8_t)(value & 0xF9));
    }
    WR8(OBJ->work_d[slot], 0x26);
    WR8(OBJ->work_e[slot], 0);
}

void abi_CrushingPlatform161F(void)
{
    CrushingPlatform161F(cpu.x);
}

/*
 * @routine 0E0B:120 OpenArena0E0B
 * @run 70:B120
 * WHAT IT DOES: Entered with the raster effect in A: holds the scroll at X $280; there, $80 counts, the CD track again, state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void OpenArena0E0B(uint8_t slot, uint8_t effect, uint8_t y)
{
    wr8(zRasterEffect, effect);
    wr8(zRasterArg, 0xBF);
    wr8(ScrollXMaxHi, 0x02);
    wr8(ScrollXMaxLo, 0x80);
    if (RD8(OBJ->substate[slot]) == 0) {
        if (rd8(ScrollXHiScreen) != 0x02) {
            return;
        }
        WR8(OBJ->work_d[slot], 0x80);
        (void)INC8(OBJ->substate[slot]);
        return;
    }
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    RMW8(ZP->field8e, old, old & 0xF7);
    RMW8(ZP->field8e, old, old & 0xEF);
    jsr_push(0xB151);
    (void)CdPlayAgain(slot, y);
    jsr_pop();
    WR8(OBJ->work_d[slot], 0x48);
    WR8(OBJ->vy_hi[slot], 0xFF);
    WR8(OBJ->vy_lo[slot], 0xC0);
    WR8(OBJ->frame[slot], 0x01);
    (void)INC8(OBJ->state[slot]);
    WR8(OBJ->substate[slot], 0);
}

void abi_OpenArena0E0B(void)
{
    OpenArena0E0B(cpu.x, cpu.a, cpu.y);
}

/*
 * @routine 117E:38B ChooseState117E
 * @run 71:CB8B
 * WHAT IT DOES: Rushes (state 9) when slot 0 is in substate 1 and the player is far; else after OBJ_WORK_F counts picks the next state.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChooseState117E(uint8_t slot)
{
    Sum sum;
    uint8_t substate, index, value;
    bool carry;

    substate = RD8(OBJ->substate[0]);
    carry = substate >= 0x01;
    if (substate == 0x01) {
        carry = near_x(slot, 0xCB95).distance >= 0x50;
        if (carry) {
            jsr_push(0xCB9C);
            sum = PlayerDistanceSum(slot, carry);
            jsr_pop();
            carry = sum.carry;
            if ((sum.value & 0x01) == 0) {
                restart_animation(slot);
                WR8(OBJ->state[slot], 0x09);
                return;
            }
        }
    }
    if (DEC8(OBJ->work_f[slot]) != 0) {
        return;
    }
    restart_animation(slot);
    jsr_push(0xCBBA);
    sum = PlayerDistanceSum(slot, carry);
    jsr_pop();
    value = rd8((uint16_t)(0xCBE2 + (sum.value & 0x03)));
    WR8(OBJ->work_f[slot], value);
    index = (uint8_t)(RD8(OBJ->work_m[slot]) & 0x07);
    index = rd8((uint16_t)(0xCBD7 + index));
    value = rd8((uint16_t)(0xCBDF + index));
    WR8(OBJ->state[slot], value);
    (void)INC8(OBJ->work_m[slot]);
}

void abi_ChooseState117E(void)
{
    ChooseState117E(cpu.x);
}
