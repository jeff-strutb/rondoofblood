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
#include "calls_b20.h"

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

static void move_y(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocityY(slot);
    jsr_pop();
}

static void load_record_tail_(uint8_t slot)
{
    uint8_t nz;
    bool carry;

    (void)LoadObjectRecord(slot, &nz, &carry);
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

static void list_channel2(uint8_t number, uint8_t at_slot, uint16_t ret)
{
    jsr_push(ret);
    (void)StartListChannelKind2(number, at_slot);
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

static PlayerDistance near_x(uint8_t slot, uint16_t ret)
{
    PlayerDistance d;

    jsr_push(ret);
    d = DistanceXToPlayer(slot);
    jsr_pop();
    return d;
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

static bool find_free_50(uint8_t *to, uint16_t ret)
{
    uint8_t found_a;
    bool found;

    jsr_push(ret);
    *to = FindFreeSlotFrom50(&found_a, &found);
    jsr_pop();
    return found;
}

/*
 * @routine 161C:732 BoxByPreviousFrame161C
 * @run 70:BF32
 * WHAT IT DOES: Hit-tested while the previous slot shows frames $10-$16, in its place and facing, with that frame's box offset.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BoxByPreviousFrame161C(uint8_t slot)
{
    uint8_t frame, value, entry;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record_tail_(slot);
        return;
    }
    frame = RD8_IDX((uint16_t)(COL(OBJ->frame) - 1), slot);
    if (frame >= 0x10 && frame < 0x17) {
        WR8(OBJ->hitbox_on[slot], 0x02);
        copy_back((uint8_t)(slot - 1), slot, 0xBF50);
        value = RD8_IDX((uint16_t)(COL(OBJ->facing_left) - 1), slot);
        WR8(OBJ->facing_left[slot], value);
        value = RD8_IDX((uint16_t)(COL(OBJ->frame) - 1), slot);
        entry = (uint8_t)((uint8_t)(value - 0x10) << 1);
        value = rd8((uint16_t)(0xBF6F + entry));
        WR8(OBJ->hitbox_dx[slot], value);
        value = rd8((uint16_t)(0xBF70 + entry));
        WR8(OBJ->hitbox_dy[slot], value);
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0);
}

void abi_BoxByPreviousFrame161C(void)
{
    BoxByPreviousFrame161C(cpu.x);
}

/*
 * @routine 0B4C:70C FlyFromSlot10_0B4C
 * @run 70:BF0C
 * WHAT IT DOES: Held a step ahead of slot $10 by the facing, its box sized by its frame.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FlyFromSlot10_0B4C(uint8_t slot)
{
    uint8_t index, value, entry;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record_tail_(slot);
        return;
    }
    (void)step_list(slot, 0xBF4C, false, 0xBF1F);
    copy_back(0x10, slot, 0xBF24);
    index = RD8(OBJ->facing_left[slot]);
    value = rd8((uint16_t)(0xBF4A + index));
    WR8(OBJ->vx_hi[slot], value);
    WR8(OBJ->vy_hi[slot], 0x08);
    move(slot, 0xBF35);
    entry = (uint8_t)((uint8_t)(RD8(OBJ->frame[slot]) - 0x01) << 1);
    value = rd8((uint16_t)(0xBF51 + entry));
    WR8(OBJ->hitbox_half_w[slot], value);
    value = rd8((uint16_t)(0xBF52 + entry));
    WR8(OBJ->hitbox_half_h[slot], value);
}

void abi_FlyFromSlot10_0B4C(void)
{
    FlyFromSlot10_0B4C(cpu.x);
}

/*
 * @routine 101E:0B2 StartLeaderAndTrail101E
 * @run 71:C8B2
 * WHAT IT DOES: Loads, fills the 128-byte trail with $40 and starts fifteen numbered kind $C2 pieces in the next slots.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StartLeaderAndTrail101E(uint8_t slot)
{
    uint8_t index = 0, to, count;

    load_record(slot, 0xC8B5);
    if (RD8(OBJ->start_arg[slot]) != 0) {
        WR8(OBJ->sprite_flip[slot], 0x80);
    }
    WR8(OBJ->work_k[slot], 0x48);
    WR8(OBJ->work_d[slot], 0x40);
    do {
        wr8((uint16_t)(0xC7FC + index), 0x40);
        index++;
    } while (index < 0x80);
    to = (uint8_t)(slot + 1);
    WR8(ZP->temp00, 0x0F);
    WR8(ZP->temp01, 0x01);
    do {
        clear_slot(to, 0xC8DE);
        start_at_place(0xC2, slot, to, 0xC8E3);
        count = RD8(ZP->temp01);
        WR8(OBJ->work_d[to], count);
        to++;
        (void)INC8(ZP->temp01);
    } while (DEC8(ZP->temp00) != 0);
}

void abi_StartLeaderAndTrail101E(void)
{
    StartLeaderAndTrail101E(cpu.x);
}

/*
 * @routine 117F:3D8 HoldThenDrop117F
 * @run 71:D3D8
 * WHAT IT DOES: Holds the player (forced pad) for OBJ_WORK_D counts, then a list channel and a kind $34 object off the left.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HoldThenDrop117F(uint8_t slot)
{
    uint8_t to;

    WR8(OBJ->work_e[0], 0x10);
    wr8(PlayerStartPose, 0x02);
    WR8(OBJ->work_f[0], 0);
    wr8(HitAttackFlags, 0);
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    push8(slot);
    list_channel2(0x83, 0x05, 0xD3F5);
    (void)pull8();
    to = (uint8_t)(slot + 0x03);
    clear_slot(to, 0xD3FE);
    start_at_place(0x34, slot, to, 0xD403);
    WR8(OBJ->x_hi[to], 0xFF);
    WR8(OBJ->x_lo[to], 0xE0);
    WR8(OBJ->start_arg[to], 0x01);
    (void)INC8(OBJ->substate[slot]);
}

void abi_HoldThenDrop117F(void)
{
    HoldThenDrop117F(cpu.x);
}

/*
 * @routine 18DC:373 DriftSpitting18DC
 * @run 70:BB73
 * WHAT IT DOES: Drifts, speeding by the facing, leaving a kind $2A object every fourth count of OBJ_WORK_D.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DriftSpitting18DC(uint8_t slot)
{
    uint8_t entry, value, to, facing;
    Sum sum;

    (void)step_list(slot, 0xBBB1, true, 0xBB7E);
    move(slot, 0xBB81);
    entry = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    value = RD8(OBJ->vx_lo[slot]);
    sum = add_bytes(value, rd8((uint16_t)(0xBB6F + entry)), false);
    WR8(OBJ->vx_lo[slot], sum.value);
    value = RD8(OBJ->vx_hi[slot]);
    sum = add_bytes(value, rd8((uint16_t)(0xBB70 + entry)), sum.carry);
    WR8(OBJ->vx_hi[slot], sum.value);
    if ((RD8(OBJ->work_d[slot]) & 0x03) != 0) {
        return;
    }
    if (!find_free_30(&to, 0xBBA3)) {
        return;
    }
    start_at_place(0x2A, slot, to, 0xBBAA);
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[to], facing);
}

void abi_DriftSpitting18DC(void)
{
    DriftSpitting18DC(cpu.x);
}

/*
 * @routine 12DB:643 SinkToB0_12DB
 * @run 70:B643
 * WHAT IT DOES: Sinks faster each count; at Y $B0 stops, a wait of $20, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SinkToB0_12DB(uint8_t slot)
{
    (void)step_list(slot, 0xB682, true, 0xB64E);
    move(slot, 0xB651);
    resident(slot, 0xB654, 0xB687);
    resident(slot, 0xB657, 0xB6A1);
    add_vy(slot, 0x18, false);
    if (RD8(OBJ->y_hi[slot]) != 0) {
        return;
    }
    if (RD8(OBJ->y_lo[slot]) < 0xB0) {
        return;
    }
    WR8(OBJ->y_lo[slot], 0xB0);
    WR8(OBJ->work_e[slot], 0x20);
    (void)INC8(OBJ->substate[slot]);
}

void abi_SinkToB0_12DB(void)
{
    SinkToB0_12DB(cpu.x);
}

/*
 * @routine 09EC:768 RainKind9D_09EC
 * @run 70:BF68
 * WHAT IT DOES: Moves to a random X; every other count starts a kind $9D object (a quarter of them in the other slots).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RainKind9D_09EC(uint8_t slot)
{
    RandomResult r;
    uint8_t to;

    (void)INC8(OBJ->work_d[slot]);
    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xBF73);
        WR8(OBJ->x_hi[slot], 0);
        WR8(OBJ->y_hi[slot], 0);
        WR8(OBJ->y_lo[slot], 0xC0);
        return;
    }
    r = random_(0xBF82);
    WR8(OBJ->x_lo[slot], r.value);
    if ((RD8(OBJ->work_d[slot]) & 0x01) != 0) {
        return;
    }
    r = random_(0xBF8F);
    if ((r.value & 0x03) != 0) {
        if (!find_free_30(&to, 0xBF96)) {
            return;
        }
    } else if (!find_free_50(&to, 0xBFA0)) {
        return;
    }
    (void)StartObjectAtPlace(0x9D, slot, to);
}

void abi_RainKind9D_09EC(void)
{
    RainKind9D_09EC(cpu.x);
}

/*
 * @routine 101B:1A8 BoxBesidePrevious101B
 * @run 70:B1A8
 * WHAT IT DOES: In the previous slot's place; a box of $0C while that slot shows frames $06-$15.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BoxBesidePrevious101B(uint8_t slot)
{
    uint8_t value, frame, entry;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record_tail_(slot);
        return;
    }
    copy_back((uint8_t)(slot - 1), slot, 0xB1B6);
    value = RD8_IDX((uint16_t)(COL(OBJ->facing_left) - 1), slot);
    WR8(OBJ->facing_left[slot], value);
    frame = RD8_IDX((uint16_t)(COL(OBJ->frame) - 1), slot);
    if (frame >= 0x06 && frame < 0x16) {
        entry = (uint8_t)((uint8_t)(frame - 0x06) << 1);
        value = rd8((uint16_t)(0xB1E8 + entry));
        WR8(OBJ->hitbox_dx[slot], value);
        value = rd8((uint16_t)(0xB1E9 + entry));
        WR8(OBJ->hitbox_dy[slot], value);
        WR8(OBJ->hitbox_half_w[slot], 0x0C);
        WR8(OBJ->hitbox_half_h[slot], 0x0C);
        return;
    }
    WR8(OBJ->hitbox_half_w[slot], 0);
    WR8(OBJ->hitbox_half_h[slot], 0);
}

void abi_BoxBesidePrevious101B(void)
{
    BoxBesidePrevious101B(cpu.x);
}

/*
 * @routine 101D:025 LoadSegmentByArg101D
 * @run 71:C025
 * WHAT IT DOES: With the player on one side only: loads with its box and delay by the start argument.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadSegmentByArg101D(uint8_t slot)
{
    uint8_t value, entry;

    if (side_bit(slot, 0xC028) != 0) {
        ClearObject(slot);
        return;
    }
    load_record(slot, 0xC032);
    value = RD8(OBJ->start_arg[slot]);
    WR8(OBJ->work_k[slot], (uint8_t)(value << 4));
    WR8(OBJ->work_i[slot], 0xA0);
    entry = (uint8_t)(RD8(OBJ->start_arg[slot]) << 2);
    value = rd8((uint16_t)(0xC065 + entry));
    WR8(OBJ->hitbox_dx[slot], value);
    value = rd8((uint16_t)(0xC066 + entry));
    WR8(OBJ->hitbox_dy[slot], value);
    value = rd8((uint16_t)(0xC067 + entry));
    WR8(OBJ->hitbox_half_w[slot], value);
    value = rd8((uint16_t)(0xC068 + entry));
    WR8(OBJ->hitbox_half_h[slot], value);
    WR8(OBJ->work_a[0x11], 0x03);
}

void abi_LoadSegmentByArg101D(void)
{
    LoadSegmentByArg101D(cpu.x);
}

/*
 * @routine 12DE:743 FallingBit12DE
 * @run 71:CF43
 * WHAT IT DOES: Starts above the screen with one of two frames and falls until below the first screen.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallingBit12DE(uint8_t slot)
{
    RandomResult r;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xCF4B);
        WR8(OBJ->x_hi[slot], 0);
        WR8(OBJ->y_hi[slot], 0xFF);
        WR8(OBJ->y_lo[slot], 0xF0);
        r = random_(0xCF5B);
        WR8(OBJ->frame[slot], (uint8_t)((r.value & 0x01) + 0x8D));
        return;
    }
    add_vy(slot, 0x18, false);
    move_y(slot, 0xCF78);
    if (RD8(OBJ->y_hi[slot]) != 0x01) {
        return;
    }
    ClearObject(slot);
}

void abi_FallingBit12DE(void)
{
    FallingBit12DE(cpu.x);
}

/*
 * @routine 161C:34B LoadWithPartner161C
 * @run 70:BB4B
 * WHAT IT DOES: Loads with a kind $48 partner, health by the start argument; an odd one starts in state 4.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadWithPartner161C(uint8_t slot)
{
    uint8_t next, value;

    load_record(slot, 0xBB4E);
    next = (uint8_t)(slot + 1);
    clear_slot(next, 0xBB54);
    start_at_place(0x48, slot, next, 0xBB59);
    value = side_bit(slot, 0xBB5C);
    WR8(OBJ->facing_left[slot], value);
    WR8(OBJ->work_d[slot], 0x50);
    value = rd8((uint16_t)(0xBB8B + (RD8(OBJ->start_arg[slot]) >> 4)));
    WR8(OBJ->health[slot], value);
    if ((RD8(OBJ->start_arg[slot]) & 0x01) == 0) {
        return;
    }
    WR8(OBJ->work_k[slot], 0x01);
    WR8(OBJ->frame[slot], 0x01);
    WR8(OBJ->state[slot], 0x04);
}

void abi_LoadWithPartner161C(void)
{
    LoadWithPartner161C(cpu.x);
}

/*
 * @routine 18DC:039 ChooseByEdge18DC
 * @run 70:B839
 * WHAT IT DOES: Faces the player; short of the edge picks the next substate, else state 6 with OBJ_WORK_F one less.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChooseByEdge18DC(uint8_t slot)
{
    uint8_t value, index;
    bool inside;

    value = side_bit(slot, 0xB83C);
    WR8(OBJ->facing_left[slot], value);
    if (RD8(OBJ->x_hi[slot]) == 0) {
        if (RD8(OBJ->facing_left[slot]) == 0) {
            inside = RD8(OBJ->x_lo[slot]) < 0x30;
        } else {
            inside = RD8(OBJ->x_lo[slot]) < 0xD0;
        }
        if (inside) {
            WR8(OBJ->work_i[slot], 0);
            index = (uint8_t)(RD8(OBJ->work_h[slot]) & 0x07);
            value = rd8((uint16_t)(0xB87A + index));
            WR8(OBJ->substate[slot], value);
            (void)INC8(OBJ->work_h[slot]);
            return;
        }
    }
    WR8(OBJ->state[slot], 0x06);
    WR8(OBJ->substate[slot], 0);
    (void)DEC8(OBJ->work_f[slot]);
}

void abi_ChooseByEdge18DC(void)
{
    ChooseByEdge18DC(cpu.x);
}

/*
 * @routine 0B4C:1F6 ChargeThenBrake0B4C
 * @run 70:B9F6
 * WHAT IT DOES: Runs the list at $BA3C moving two steps a frame; at its end sound $B6, a slower speed, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChargeThenBrake0B4C(uint8_t slot)
{
    uint8_t facing, speed;
    FrameStep step;
    uint8_t y = 0;

    step = step_list_both(slot, 0xBA3C, false, &y, 0xBA01);
    if (step == FRAME_LIST_ENDED) {
        sound(0xB6, slot, y, 0xBA19);
        facing = RD8(OBJ->facing_left[slot]);
        WR8(OBJ->work_f[slot], facing);
        speed = rd8((uint16_t)(0xBA3A + facing));
        WR8(OBJ->vx_hi[slot], speed);
        WR8(OBJ->vx_lo[slot], 0);
        WR8(OBJ->vy_hi[slot], 0);
        WR8(OBJ->vy_lo[slot], 0);
        WR8(OBJ->frame[slot], 0x19);
        (void)INC8(OBJ->substate[slot]);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    facing = RD8(OBJ->facing_left[slot]);
    speed = rd8((uint16_t)(0xBA38 + facing));
    WR8(OBJ->vx_hi[slot], speed);
    cpu.a = speed;
    abi_nz(speed);
    resident_y(slot, facing, 0xBA11, 0xB7CC);
    run_routine(0xB7CC);
}

void abi_ChargeThenBrake0B4C(void)
{
    ChargeThenBrake0B4C(cpu.x);
}

/*
 * @routine 10CC:0C9 WrapToTop10CC
 * @run 70:B8C9
 * WHAT IT DOES: Once above the screen before, comes back at the top at one of two places, state 5.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WrapToTop10CC(uint8_t slot)
{
    uint8_t index, value;

    move_y(slot, 0xB8CC);
    if (RD8(OBJ->y_hi[slot]) != 0xFE) {
        return;
    }
    WR8(OBJ->scroll_band[slot], 0x80);
    wr8(zRasterStage, 0);
    WR8(OBJ->x_hi[slot], 0);
    index = (uint8_t)((rd8(ScrollXHiScreen) >> 2) & 0x01);
    value = rd8((uint16_t)(0xB90B + index));
    WR8(OBJ->x_lo[slot], value);
    WR8(OBJ->y_hi[slot], 0xFF);
    WR8(OBJ->y_lo[slot], 0xC0);
    WR8(OBJ->frame[slot], 0x98);
    WR8(OBJ->state[slot], 0x05);
    wr8(zRasterStage, 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->substate[slot], 0);
}

void abi_WrapToTop10CC(void)
{
    WrapToTop10CC(cpu.x);
}

/*
 * @routine 10CC:1C0 LandStartShield10CC
 * @run 70:B9C0
 * WHAT IT DOES: On landing: two kind $2D objects in slots $11-$12, hit-tested and armed, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LandStartShield10CC(uint8_t slot)
{
    resident(slot, 0xB9C3, 0xBA02);              /* the landing: C landed */
    if ((cpu.p & P_C) == 0) {
        return;
    }
    clear_slot(0x11, 0xB9CA);
    start_at_place(0x2D, slot, 0x11, 0xB9CF);
    clear_slot(0x12, 0xB9D3);
    start_at_place(0x2D, slot, 0x12, 0xB9D8);
    WR8(OBJ->start_arg[0x12], 0x01);
    WR8(OBJ->work_a[slot], 0x03);
    WR8(OBJ->hitbox_on[slot], 0x02);
    WR8(OBJ->work_c[slot], 0x02);
    WR8(OBJ->work_b[slot], 0x16);
    WR8(OBJ->pace[slot], 0x87);
    WR8(OBJ->work_g[slot], 0);
    WR8(OBJ->work_f[slot], 0x80);
    (void)INC8(OBJ->substate[slot]);
}

void abi_LandStartShield10CC(void)
{
    LandStartShield10CC(cpu.x);
}

/*
 * @routine 117F:600 ListThrow117F
 * @run 71:D600
 * WHAT IT DOES: Throws kind $36 at frame $25, OBJ_WORK_K more times, then goes to $D65D.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThrow117F(uint8_t slot, uint8_t y)
{
    uint8_t to, facing;
    FrameStep step = step_list_both(slot, 0xD642, true, &y, 0xD60B);

    if (step == FRAME_LIST_ENDED) {
        if (RD8(OBJ->work_k[slot]) == 0) {
            cpu.x = slot;
            run_routine(0xD65D);
            return;
        }
        (void)DEC8(OBJ->work_k[slot]);
        WR8(OBJ->anim_step[slot], 0x06);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->frame[slot]) != 0x25) {
        return;
    }
    sound(0x1B, slot, y, 0xD61B);
    sound(0xE1, slot, y, 0xD620);
    if (!find_free_30(&to, 0xD623)) {
        return;
    }
    start_at_place(0x36, slot, to, 0xD62A);
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[to], facing);
}

void abi_ListThrow117F(void)
{
    ListThrow117F(cpu.x, cpu.y);
}

/*
 * @routine 161B:255 BobUntilRandom161B
 * @run 70:B255
 * WHAT IT DOES: Bobs by the cosine of OBJ_WORK_D until a 1-in-256 chance: then a wait of 8-39, state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BobUntilRandom161B(uint8_t slot)
{
    RandomResult r;
    uint8_t value;

    (void)step_list(slot, 0xB298, true, 0xB260);
    WR8(ZP->temp00, 0x00);
    WR8(ZP->temp01, 0x01);
    value = RD8(OBJ->work_d[slot]);
    jsr_push(0xB26E);
    (void)ScaleByCosine(value);
    jsr_pop();
    value = rd8(zProduct2);
    WR8(OBJ->vy_hi[slot], value);
    value = rd8(zProduct1);
    WR8(OBJ->vy_lo[slot], value);
    move(slot, 0xB27B);
    value = RD8(OBJ->work_d[slot]);
    WR8(OBJ->work_d[slot], (uint8_t)(value + 0x02));
    r = random_(0xB287);
    if (r.value != 0) {
        return;
    }
    r = random_(0xB28C);
    WR8(OBJ->work_e[slot], (uint8_t)((r.value & 0x1F) + 0x08));
    (void)INC8(OBJ->state[slot]);
}

void abi_BobUntilRandom161B(void)
{
    BobUntilRandom161B(cpu.x);
}

/*
 * @routine 0EBA:7D5 ExitByDoor0EBA
 * @run 70:AFD5
 * WHAT IT DOES: Waits for the player within $60, fades the CD music; 128 counts on asks the mode for what comes next (zFieldA3 9).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ExitByDoor0EBA(uint8_t slot)
{
    uint8_t state, value;

    state = RD8(OBJ->state[slot]);
    if (state == 0) {
        load_record(slot, 0xAFDD);
        WR8(OBJ->sprite_set[slot], 0x06);
        WR8(OBJ->frame[slot], 0x03);
        return;
    }
    if (state == 1) {
        if (near_x(slot, 0xAFEE).distance >= 0x60) {
            return;
        }
        push8(slot);
        jsr_push(0xAFF8);
        (void)vec_cd_fade(0x0C);
        jsr_pop();
        (void)pull8();
        (void)INC8(OBJ->state[slot]);
        return;
    }
    (void)DEC8(OBJ->work_d[slot]);
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    value = rd8(0x26EF);
    wr8(0x26EF, (uint8_t)(value & 0xFC));
    wr8(zModeEvents, (uint8_t)(rd8(zModeEvents) | 0x02));
    wr8(zFieldA3, 0x09);
}

void abi_ExitByDoor0EBA(void)
{
    ExitByDoor0EBA(cpu.x);
}

/*
 * @routine 161F:675 ExitByDoor161F
 * @run 71:D675
 * WHAT IT DOES: Waits for the player within $78, fades the CD music; 128 counts on asks the mode for what comes next (zFieldA3 8).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ExitByDoor161F(uint8_t slot)
{
    uint8_t state, value;

    state = RD8(OBJ->state[slot]);
    if (state == 0) {
        load_record(slot, 0xD67D);
        WR8(OBJ->sprite_set[slot], 0x06);
        WR8(OBJ->frame[slot], 0x37);
        return;
    }
    if (state == 1) {
        if (near_x(slot, 0xD68E).distance >= 0x78) {
            return;
        }
        push8(slot);
        jsr_push(0xD698);
        (void)vec_cd_fade(0x0C);
        jsr_pop();
        (void)pull8();
        (void)INC8(OBJ->state[slot]);
        return;
    }
    (void)DEC8(OBJ->work_d[slot]);
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    value = rd8(0x26EF);
    wr8(0x26EF, (uint8_t)(value & 0xF8));
    wr8(zModeEvents, (uint8_t)(rd8(zModeEvents) | 0x02));
    wr8(zFieldA3, 0x08);
}

void abi_ExitByDoor161F(void)
{
    ExitByDoor161F(cpu.x);
}
