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
#include "calls_b25.h"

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

static void copy_back(uint8_t from, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)CopyObjectPlaceBack(from, slot);
    jsr_pop();
}

static FrameStep step_list_both(uint8_t slot, uint16_t list, bool low_first, uint8_t *y, uint16_t ret)
{
    FrameStep step;

    if (low_first) {
        WR8(ZP->temp10, (uint8_t)list);
        WR8(ZP->temp11, (uint8_t)(list >> 8));
    } else {
        WR8(ZP->temp11, (uint8_t)(list >> 8));
        WR8(ZP->temp10, (uint8_t)list);
    }
    jsr_push(ret);
    step = StepObjectFrames(slot, y);
    jsr_pop();
    return step;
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

static void resident_y(uint8_t slot, uint8_t y, uint16_t ret, uint16_t run)
{
    cpu.y = y;
    resident(slot, ret, run);
}

static void shard(uint8_t to, uint16_t table)
{
    uint8_t index, value;

    value = (uint8_t)(rd8(zHitSlot) << 1);
    WR8(ZP->temp00, value);
    index = (uint8_t)((uint8_t)(value << 1) + RD8(ZP->temp00));
    value = rd8((uint16_t)(table + index));
    WR8(OBJ->work_d[to], value);
    value = rd8((uint16_t)(table + 1 + index));
    WR8(OBJ->work_e[to], value);
    value = rd8((uint16_t)(table + 2 + index));
    WR8(OBJ->vx_hi[to], value);
    value = rd8((uint16_t)(table + 3 + index));
    WR8(OBJ->vx_lo[to], value);
    value = rd8((uint16_t)(table + 4 + index));
    WR8(OBJ->vy_hi[to], value);
    value = rd8((uint16_t)(table + 5 + index));
    WR8(OBJ->vy_lo[to], value);
}

static void resident_probe(uint8_t slot, uint8_t y, uint8_t height, uint16_t ret)
{
    WR8(ZP->product.mid, height);
    cpu.x = slot;
    cpu.y = y;
    cpu.a = height;
    abi_nz(height);
    call_routine(ret, 0xAB3A);
}

static void halve_vy(uint8_t slot)
{
    bool carry = (RD8(OBJ->vy_hi[slot]) & 0x80) != 0;

    carry = ROR8(OBJ->vy_hi[slot], carry);
    (void)ROR8(OBJ->vy_lo[slot], carry);
}

static void pull_toward_player(uint8_t slot, uint16_t pull, uint16_t side_ret)
{
    uint8_t side, entry, value;
    Sum sum;

    side = side_bit(slot, side_ret);
    WR8(ZP->temp00, side);
    entry = (uint8_t)(side << 1);
    value = RD8(OBJ->vx_lo[slot]);
    sum = add_bytes(value, rd8((uint16_t)(pull + entry)), false);
    WR8(OBJ->vx_lo[slot], sum.value);
    value = RD8(OBJ->vx_hi[slot]);
    sum = add_bytes(value, rd8((uint16_t)(pull + 1 + entry)), sum.carry);
    WR8(OBJ->vx_hi[slot], sum.value);
}

static bool sink_slower(uint8_t slot)
{
    uint8_t value;
    Sum sum;

    value = RD8(OBJ->vy_lo[slot]);
    sum = sub_bytes(value, 0x10, true);
    WR8(OBJ->vy_lo[slot], sum.value);
    value = RD8(OBJ->vy_hi[slot]);
    sum = sub_bytes(value, 0x00, sum.carry);
    WR8(OBJ->vy_hi[slot], sum.value);
    return (sum.value & 0x80) == 0;
}

/*
 * @routine 117D:1E4 ShatterEight117D
 * @run 71:C1E4
 * WHAT IT DOES: Clears the neighbouring parts and scatters 8 pieces with their waits and speeds, then becomes kind $9C.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ShatterEight117D(uint8_t slot)
{
    uint8_t index = 0, to, value;

    clear_slot((uint8_t)(slot + 1), 0xC1EA);
    if (RD8(OBJ->y_hi[slot]) != 0) {
        ClearObject(slot);
        return;
    }
    do {
        wr8(zHitSlot, index);
        if (!find_free_30(&to, 0xC1F8)) {
            break;
        }
        start_at_place(0x2D, slot, to, 0xC1FF);
        value = RD8(OBJ->facing_left[slot]);
        WR8(OBJ->facing_left[to], value);
        wr8(zSpreadSource, slot);
        shard(to, 0xC247);
        slot = rd8(zSpreadSource);
        index = rd8(zHitSlot);
        index++;
    } while (index < 0x08);
    WR8(OBJ->kind[slot], 0x9C);
    WR8(OBJ->state[slot], 0);
}

void abi_ShatterEight117D(void)
{
    ShatterEight117D(cpu.x);
}

/*
 * @routine 0EBD:000 ShatterEleven0EBD
 * @run 71:C000
 * WHAT IT DOES: Clears the neighbouring parts and scatters 11 pieces with their waits and speeds, then becomes kind $9C.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ShatterEleven0EBD(uint8_t slot)
{
    uint8_t index = 0, to, value;

    clear_slot((uint8_t)(slot + 1), 0xC006);
    clear_slot((uint8_t)(slot - 1), 0xC00B);
    do {
        wr8(zHitSlot, index);
        cpu.x = slot;
        call_routine(0xC011, 0xC0A7);            /* the resident search: C found, Y the slot */
        if ((cpu.p & P_C) == 0) {
            break;
        }
        to = cpu.y;
        start_at_place(0x37, slot, to, 0xC018);
        value = RD8(OBJ->facing_left[slot]);
        WR8(OBJ->facing_left[to], value);
        wr8(zSpreadSource, slot);
        shard(to, 0xC065);
        slot = rd8(zSpreadSource);
        index = rd8(zHitSlot);
        index++;
    } while (index < 0x0B);
    WR8(OBJ->work_l[0x11], 0x30);
    WR8(OBJ->kind[slot], 0x9C);
    WR8(OBJ->state[slot], 0);
}

void abi_ShatterEleven0EBD(void)
{
    ShatterEleven0EBD(cpu.x);
}

/*
 * @routine 161D:7AA SlideWhileList161D
 * @run 71:C7AA
 * WHAT IT DOES: Slides during steps 9-13 (sound at 9), speeding by facing until a wall; at the list's end state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SlideWhileList161D(uint8_t slot, uint8_t y)
{
    uint8_t anim, entry, value;
    Sum sum;
    FrameStep step;

    step = step_list_both(slot, 0xC80C, true, &y, 0xC7B5);
    if (step == FRAME_LIST_ENDED) {
        WR8(OBJ->state[slot], 0x03);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    anim = RD8(OBJ->anim_step[slot]);
    if (anim < 0x09 || anim >= 0x0E) {
        return;
    }
    if (anim == 0x09) {
        if (RD8(OBJ->anim_timer[slot]) == 0x10) {
            jsr_push(0xC7D2);
            (void)SoundIfOnFirstScreen(0x1F, slot, y);
            jsr_pop();
        }
    }
    value = RD8(OBJ->vx_hi[slot]);
    if ((uint8_t)(value | RD8(OBJ->vx_lo[slot])) == 0) {
        return;
    }
    resident_probe(slot, y, 0x0C, 0xC7E1);       /* C: a wall or edge */
    if ((cpu.p & P_C) != 0) {
        WR8(OBJ->vx_hi[slot], 0);
        WR8(OBJ->vx_lo[slot], 0);
        return;
    }
    entry = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    value = RD8(OBJ->vx_lo[slot]);
    sum = add_bytes(value, rd8((uint16_t)(0xC7A6 + entry)), false);
    WR8(OBJ->vx_lo[slot], sum.value);
    value = RD8(OBJ->vx_hi[slot]);
    sum = add_bytes(value, rd8((uint16_t)(0xC7A7 + entry)), sum.carry);
    WR8(OBJ->vx_hi[slot], sum.value);
}

void abi_SlideWhileList161D(void)
{
    SlideWhileList161D(cpu.x, cpu.y);
}

/*
 * @routine 161E:650 BobbingLift161E
 * @run 71:CE50
 * WHAT IT DOES: A lift that carries the player, swinging OBJ_WORK_E between 0 and $A0 and turning at each end.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BobbingLift161E(uint8_t slot)
{
    uint8_t phase, index, value;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xCE58);
        WR8(OBJ->work_e[slot], 0x50);
        goto speed;
    }
    move_y(slot, 0xCE70);
    resident(slot, 0xCE73, 0xCEB8);              /* the push of the player */
    if (RD8(OBJ->start_arg[slot]) != 0) {
        resident(slot, 0xCE7B, 0xD03A);
    } else {
        resident(slot, 0xCE80, 0xD052);
    }
    if (RD8(OBJ->work_d[slot]) != 0) {
        phase = (uint8_t)(RD8(OBJ->work_f[slot]) ^ 0x80);
        WR8(OBJ->work_f[slot], phase);
        if (phase == 0) {
            return;
        }
        (void)INC8(OBJ->work_e[slot]);
        if (RD8(OBJ->work_e[slot]) != 0xA0) {
            return;
        }
        WR8(OBJ->work_d[slot], 0);
        goto speed;
    }
    phase = (uint8_t)(RD8(OBJ->work_f[slot]) ^ 0x80);
    WR8(OBJ->work_f[slot], phase);
    if (phase == 0) {
        return;
    }
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    WR8(OBJ->work_d[slot], 0x02);
speed:
    index = RD8(OBJ->work_d[slot]);
    value = rd8((uint16_t)(0xCEB4 + index));
    WR8(OBJ->vy_lo[slot], value);
    value = rd8((uint16_t)(0xCEB5 + index));
    WR8(OBJ->vy_hi[slot], value);
}

void abi_BobbingLift161E(void)
{
    BobbingLift161E(cpu.x);
}

/*
 * @routine 101D:4E8 OrbitSlot1F_101D
 * @run 71:C4E8
 * WHAT IT DOES: Orbits slot $1F at a widening radius until a hard hit; then state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void OrbitSlot1F_101D(uint8_t slot)
{
    uint8_t value;
    Sum sum;

    if (RD8(OBJ->work_e[slot]) < 0x78) {
        value = RD8(OBJ->work_f[slot]);
        sum = add_bytes(value, 0x40, false);
        WR8(OBJ->work_f[slot], sum.value);
        value = RD8(OBJ->work_e[slot]);
        sum = add_bytes(value, 0x00, sum.carry);
        WR8(OBJ->work_e[slot], sum.value);
    }
    (void)step_list(slot, 0xC54D, true, 0xC50B);
    copy_back(0x1F, slot, 0xC510);
    value = RD8(OBJ->work_f[slot]);
    WR8(ZP->temp00, value);
    value = RD8(OBJ->work_e[slot]);
    WR8(ZP->temp01, value);
    value = RD8(OBJ->work_d[slot]);
    velocity_from_angle(value, slot, 0xC520);
    halve_vy(slot);
    move(slot, 0xC52D);
    value = RD8(OBJ->work_d[slot]);
    WR8(OBJ->work_d[slot], (uint8_t)(value - 0x01));
    if (RD8(OBJ->hit_taken[slot]) < 0x05) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0);
    restart_animation(slot);
    (void)INC8(OBJ->state[slot]);
    WR8(OBJ->substate[slot], 0);
}

void abi_OrbitSlot1F_101D(void)
{
    OrbitSlot1F_101D(cpu.x);
}

/*
 * @routine 072C:3D9 RaiseColumn072C
 * @run 70:BBD9
 * WHAT IT DOES: After OBJ_WORK_J: placed under slot 0, the parts in slots $11-$26 spread down 16 apart, then launched upward.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RaiseColumn072C(uint8_t slot, uint8_t y)
{
    uint8_t object = 0x11, value;
    Sum sum;

    if (DEC8(OBJ->work_j[slot]) != 0) {
        return;
    }
    sound(0x8A, slot, y, 0xBBE3);
    copy_back(0x00, slot, 0xBBE8);
    WR8(OBJ->y_hi[slot], 0x01);
    WR8(OBJ->y_lo[slot], 0x40);
    resident_y(slot, 0x00, 0xBBF5, 0xB42E);
    WR8(ZP->temp00, 0x10);
    WR8(ZP->temp01, 0x00);
    do {
        value = RD8(OBJ->y_lo[object]);
        sum = add_bytes(value, RD8(ZP->temp00), false);
        WR8(OBJ->y_lo[object], sum.value);
        value = RD8(OBJ->y_hi[object]);
        sum = add_bytes(value, RD8(ZP->temp01), sum.carry);
        WR8(OBJ->y_hi[object], sum.value);
        value = RD8(ZP->temp00);
        sum = add_bytes(value, 0x10, false);
        WR8(ZP->temp00, sum.value);
        value = RD8(ZP->temp01);
        sum = add_bytes(value, 0x00, sum.carry);
        WR8(ZP->temp01, sum.value);
        object++;
    } while (object < 0x27);
    WR8(OBJ->hitbox_on[slot], 0x02);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0xF6);
    WR8(OBJ->vy_lo[slot], 0x80);
    restart_animation(slot);
    (void)INC8(OBJ->substate[slot]);
}

void abi_RaiseColumn072C(void)
{
    RaiseColumn072C(cpu.x, cpu.y);
}

/*
 * @routine 0EC0:2F7 HoverThenSwoop0EC0
 * @run 71:DAF7
 * WHAT IT DOES: Bobs along; near the player, now and then swoops at one of eight speeds (state on).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HoverThenSwoop0EC0(uint8_t slot)
{
    RandomResult r;
    uint8_t value, entry;

    (void)step_list(slot, 0xDB5D, false, 0xDB02);
    WR8(ZP->temp00, 0x40);
    WR8(ZP->temp01, 0x00);
    value = RD8(OBJ->work_d[slot]);
    jsr_push(0xDB10);
    (void)ScaleByCosine(value);
    jsr_pop();
    value = rd8(zProduct2);
    WR8(OBJ->vy_hi[slot], value);
    value = rd8(zProduct1);
    WR8(OBJ->vy_lo[slot], value);
    move_y(slot, 0xDB1D);
    (void)INC8(OBJ->work_d[slot]);
    move_x(slot, 0xDB23);
    if (near_x(slot, 0xDB26).distance >= 0x60) {
        return;
    }
    r = random_(0xDB2D);
    if (r.value >= 0x02) {
        return;
    }
    r = random_(0xDB34);
    entry = (uint8_t)((r.value & 0x07) << 2);
    value = rd8((uint16_t)(0xDB66 + entry));
    WR8(OBJ->vx_lo[slot], value);
    value = rd8((uint16_t)(0xDB67 + entry));
    WR8(OBJ->vx_hi[slot], value);
    value = rd8((uint16_t)(0xDB68 + entry));
    WR8(OBJ->vy_lo[slot], value);
    value = rd8((uint16_t)(0xDB69 + entry));
    WR8(OBJ->vy_hi[slot], value);
    if (RD8(OBJ->facing_left[slot]) != 0) {
        negate_x(slot, 0xDB59);
    }
    (void)INC8(OBJ->state[slot]);
}

void abi_HoverThenSwoop0EC0(void)
{
    HoverThenSwoop0EC0(cpu.x);
}

/*
 * @routine 0EC0:4BF StepOffThenWake0EC0
 * @run 71:DCBF
 * WHAT IT DOES: Steps forward four times at frame 3 of its list, slowing; then, when the player's flags allow, wakes.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StepOffThenWake0EC0(uint8_t slot)
{
    uint8_t value;
    Sum sum;

    if (RD8(OBJ->work_f[slot]) < 0x04) {
        if (step_list(slot, 0xDD25, false, 0xDCD1) == FRAME_CHANGED) {
            if (RD8(OBJ->frame[slot]) == 0x03) {
                (void)INC8(OBJ->work_f[slot]);
                WR8(OBJ->vx_hi[slot], 0x01);
                WR8(OBJ->vx_lo[slot], 0x70);
                goto step;
            }
        }
    }
    value = RD8(OBJ->vx_lo[slot]);
    sum = add_bytes(value, 0xFC, false);
    WR8(OBJ->vx_lo[slot], sum.value);
    value = RD8(OBJ->vx_hi[slot]);
    sum = add_bytes(value, 0xFF, sum.carry);
    WR8(OBJ->vx_hi[slot], sum.value);
    if ((sum.value & 0x80) != 0) {
        WR8(OBJ->vx_hi[slot], 0);
        WR8(OBJ->vx_lo[slot], 0);
        if (RD8(OBJ->work_f[slot]) == 0x04) {
            value = rd8(RichterColumnHit);
            value = (uint8_t)(value | rd8(RichterColumnHit + 1));
            value = (uint8_t)(value | rd8(RichterColumnHit + 2));
            if ((value & 0x01) != 0) {
                value = RD8(OBJ->loop_flags[slot]);
                WR8(OBJ->loop_flags[slot], (uint8_t)(value & 0xFE));
                (void)INC8(OBJ->state[slot]);
            }
        }
    }
step:
    move_x(slot, 0xDD24);
}

void abi_StepOffThenWake0EC0(void)
{
    StepOffThenWake0EC0(cpu.x);
}

/*
 * @routine 0EBF:308 SwoopAndClimb0EBF
 * @run 71:D308
 * WHAT IT DOES: Swoops toward the player: first falling (turning frame while moving the other way), then climbing to Y OBJ_WORK_J.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SwoopAndClimb0EBF(uint8_t slot)
{
    move(slot, 0xD30B);
    pull_toward_player(slot, 0xD36F, 0xD30E);
    resident(slot, 0xD32A, 0xD373);
    if (sink_slower(slot)) {
        resident_y(slot, 0x04, 0xD342, 0xD19C);      /* face and animate */
        if ((uint8_t)((RD8(OBJ->vx_hi[slot]) >> 7) ^ RD8(ZP->temp00)) == 0) {
            return;                                  /* two ROLs and AND #1: bit 7 */
        }
        WR8(OBJ->frame[slot], 0x4F);
        return;
    }
    resident(slot, 0xD356, 0xD398);
    resident_y(slot, 0x04, 0xD35B, 0xD19C);
    resident(slot, 0xD35E, 0xD3A8);
    if (RD8(OBJ->y_hi[slot]) != 0) {
        return;
    }
    if (RD8(OBJ->y_lo[slot]) >= RD8(OBJ->work_j[slot])) {
        return;
    }
    (void)INC8(OBJ->substate[slot]);
}

void abi_SwoopAndClimb0EBF(void)
{
    SwoopAndClimb0EBF(cpu.x);
}

/*
 * @routine 117B:761 SwoopAndClimb117B
 * @run 70:B761
 * WHAT IT DOES: Swoops toward the player: first falling (turning frame while moving the other way), then climbing to Y OBJ_WORK_J.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SwoopAndClimb117B(uint8_t slot)
{
    move(slot, 0xB764);
    pull_toward_player(slot, 0xB7C8, 0xB767);
    resident(slot, 0xB783, 0xB7CC);
    if (sink_slower(slot)) {
        resident_y(slot, 0x04, 0xB79B, 0xB5F5);      /* face and animate */
        if ((uint8_t)((RD8(OBJ->vx_hi[slot]) >> 7) ^ RD8(ZP->temp00)) == 0) {
            return;                                  /* two ROLs and AND #1: bit 7 */
        }
        WR8(OBJ->frame[slot], 0x04);
        return;
    }
    resident(slot, 0xB7AF, 0xB7F1);
    resident_y(slot, 0x04, 0xB7B4, 0xB5F5);
    resident(slot, 0xB7B7, 0xB801);
    if (RD8(OBJ->y_hi[slot]) != 0) {
        return;
    }
    if (RD8(OBJ->y_lo[slot]) >= RD8(OBJ->work_j[slot])) {
        return;
    }
    (void)INC8(OBJ->substate[slot]);
}

void abi_SwoopAndClimb117B(void)
{
    SwoopAndClimb117B(cpu.x);
}

/*
 * @routine 0EBD:78F PlayerRidesBell0EBD
 * @run 71:C78F
 * WHAT IT DOES: Under it, pressing down: the player is held while its animation rings (sound $3B).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PlayerRidesBell0EBD(uint8_t slot)
{
    uint8_t across, value;
    FrameStep step;
    uint8_t y = 0;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xC797);
        WR8(OBJ->sprite_set[slot], 0x06);
        return;
    }
    if (RD8(OBJ->substate[slot]) == 0) {
        if (RD8(OBJ->state[0]) != 0) {
            return;
        }
        across = RD8(OBJ->x_lo[0]);
        across = (uint8_t)(across - RD8(OBJ->x_lo[slot]));
        across = (uint8_t)(across + 0x0C);
        if (across >= 0x18) {
            return;
        }
        if ((rd8(zPadPressed) & 0x10) == 0) {
            return;
        }
        (void)INC8(OBJ->substate[slot]);
        value = RD8(OBJ->x_lo[0]);
        WR8(OBJ->x_lo[slot], value);
        value = RD8(OBJ->y_lo[0]);
        WR8(OBJ->y_lo[slot], (uint8_t)(value + 0xD8));
        return;
    }
    WR8(OBJ->work_e[0], 0xC0);
    WR8(OBJ->work_f[0], 0x10);
    step = step_list_both(slot, 0xC780, true, &y, 0xC7E3);
    if (step == FRAME_LIST_ENDED) {
        WR8(OBJ->substate[slot], 0);
        WR8(OBJ->frame[slot], 0);
        WR8(OBJ->work_e[0], 0);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    sound(0x3B, slot, y, 0xC7F6);
}

void abi_PlayerRidesBell0EBD(void)
{
    PlayerRidesBell0EBD(cpu.x);
}
