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
#include "calls_b8.h"
#include "calls_b19.h"
#include "calls_b21.h"

static void restart_animation(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
}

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

static void record_event(uint8_t slot, uint16_t ret)
{
    uint8_t stored, event, byte;

    jsr_push(ret);
    (void)RecordObjectEvent(slot, &stored, &event, &byte);
    jsr_pop();
}

static uint8_t speed_x_from(uint8_t slot, uint8_t which, uint16_t speeds)
{
    uint8_t entry = (uint8_t)(which << 1);
    uint8_t value;

    value = rd8((uint16_t)(speeds + 1 + entry));
    WR8(OBJ->vx_hi[slot], value);
    value = rd8((uint16_t)(speeds + entry));
    WR8(OBJ->vx_lo[slot], value);
    return entry;
}

static void move_bounce(uint8_t slot, uint8_t y, uint8_t height, uint16_t move_ret, uint16_t probe_ret, uint16_t turn_ret)
{
    AxisMove moved;
    uint8_t entry, hit;

    jsr_push(move_ret);
    moved = ApplyVelocityX(slot);
    jsr_pop();
    WR8(ZP->product.mid, height);
    (void)axis_move_flags_shim(moved);           /* the move's C goes into the probe */
    jsr_push(probe_ret);
    (void)ProbeTerrain(0x02, slot, y, (cpu.p & P_C) != 0);
    jsr_pop();
    entry = (uint8_t)(((RD8(OBJ->vx_hi[slot]) >> 7) ^ 0x01) << 1);   /* two ROLs and AND #1: bit 7 */
    hit = rd8((uint16_t)(TileHit + entry));
    hit = (uint8_t)(hit | rd8((uint16_t)(TileHit + 1 + entry)));
    if ((hit & 0x02) == 0) {
        return;
    }
    jsr_push(turn_ret);
    (void)NegateVelocityX(slot);
    jsr_pop();
    (void)ApplyVelocityX(slot);
}

/*
 * @routine 101E:151 WalkByTable101E
 * @run 71:C951
 * WHAT IT DOES: Animates and moves across at the speed OBJ_WORK_I picks, turning round at a wall.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WalkByTable101E(uint8_t slot, uint8_t y)
{
    step_list_y(slot, 0xC999, true, &y, 0xC95C);
    y = speed_x_from(slot, RD8(OBJ->work_i[slot]), 0xC995);  /* the probe column is the table offset */
    move_bounce(slot, y, 0x08, 0xC970, 0xC979, 0xC992);
}

void abi_WalkByTable101E(void)
{
    WalkByTable101E(cpu.x, cpu.y);
}

/*
 * @routine 12DC:440 WalkByTable12DC
 * @run 70:BC40
 * WHAT IT DOES: Animates and moves across at the speed OBJ_WORK_I picks, turning round at a wall.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WalkByTable12DC(uint8_t slot, uint8_t y)
{
    uint8_t entry;

    step_list_y(slot, 0xBC88, true, &y, 0xBC4B);
    entry = speed_x_from(slot, RD8(OBJ->work_i[slot]), 0xBC84);
    MoveBounceOffWall12DC(slot, entry);
}

void abi_WalkByTable12DC(void)
{
    WalkByTable12DC(cpu.x, cpu.y);
}

/*
 * @routine 12DE:33B WalkByTable12DE
 * @run 71:CB3B
 * WHAT IT DOES: On each new frame of the list moves across at the speed OBJ_WORK_E picks, turning round at a wall.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WalkByTable12DE(uint8_t slot, uint8_t y)
{
    if (step_list_both(slot, 0xCB85, true, &y, 0xCB46) != FRAME_CHANGED) {
        return;
    }
    MoveBounceByTable12DE(slot, y);
}

void abi_WalkByTable12DE(void)
{
    WalkByTable12DE(cpu.x, cpu.y);
}

/*
 * @routine 13FB:525 WalkByTable13FB
 * @run 70:B525
 * WHAT IT DOES: On each new frame of the list moves across at the speed OBJ_WORK_J picks, turning round at a wall.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WalkByTable13FB(uint8_t slot, uint8_t y)
{
    uint8_t entry;

    if (step_list_both(slot, 0xB56C, true, &y, 0xB530) != FRAME_CHANGED) {
        return;
    }
    entry = speed_x_from(slot, RD8(OBJ->work_j[slot]), 0xB579);
    move_bounce(slot, entry, 0x04, 0xB546, 0xB54F, 0xB568);
}

void abi_WalkByTable13FB(void)
{
    WalkByTable13FB(cpu.x, cpu.y);
}

/*
 * @routine 10CB:7A2 ThrowByFrame10CB
 * @run 70:B7A2
 * WHAT IT DOES: Runs the list at $B7E6, throwing kind $2B at frame $58 and $2C (with sound $E5) at $5C; at its end substate 6.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ThrowByFrame10CB(uint8_t slot, uint8_t y)
{
    uint8_t frame;
    FrameStep step = step_list_both(slot, 0xB7E6, true, &y, 0xB7AD);

    if (step == FRAME_LIST_ENDED) {
        WR8(OBJ->vy_lo[slot], 0);
        WR8(OBJ->vy_hi[slot], 0);
        WR8(OBJ->work_g[slot], 0);
        WR8(OBJ->substate[slot], 0x06);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    frame = RD8(OBJ->frame[slot]);
    if (frame == 0x58) {
        clear_slot(0x30, 0xB7D1);
        start_at_place(0x2B, slot, 0x30, 0xB7D6);
        return;
    }
    if (frame != 0x5C) {
        return;
    }
    sound(0xE5, slot, y, 0xB7C1);
    clear_slot(0x11, 0xB7C6);
    start_at_place(0x2C, slot, 0x11, 0xB7CB);
}

void abi_ThrowByFrame10CB(void)
{
    ThrowByFrame10CB(cpu.x, cpu.y);
}

/*
 * @routine 117F:07E StartSixSegments117F
 * @run 71:D07E
 * WHAT IT DOES: Health 3; starts six numbered kind $3E segments two slots on, lags 8 apart.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StartSixSegments117F(uint8_t slot)
{
    uint8_t to, value;

    restart_animation(slot);
    (void)INC8(OBJ->state[slot]);
    WR8(OBJ->work_d[slot], 0xF0);
    WR8(OBJ->health[slot], 0x03);
    to = (uint8_t)(slot + 2);
    WR8(ZP->temp00, 0x06);
    WR8(ZP->temp01, 0x03);
    WR8(ZP->temp02, 0);
    do {
        clear_slot(to, 0xD0A2);
        start_at_place(0x3E, slot, to, 0xD0A7);
        WR8(OBJ->work_l[to], slot);
        value = RD8(ZP->temp01);
        WR8(OBJ->work_d[to], value);
        WR8(ZP->temp01, (uint8_t)(value + 0x08));
        value = RD8(ZP->temp02);
        WR8(OBJ->work_m[to], value);
        (void)INC8(ZP->temp02);
        to++;
    } while (DEC8(ZP->temp00) != 0);
}

void abi_StartSixSegments117F(void)
{
    StartSixSegments117F(cpu.x);
}

/*
 * @routine 12DD:69D BoxByLeader12DD
 * @run 71:C69D
 * WHAT IT DOES: Rides slot $10 with a box by its frame ($43-$48); no box otherwise.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BoxByLeader12DD(uint8_t slot)
{
    uint8_t frame, entry, value;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record_tail_(slot);
        return;
    }
    frame = RD8(OBJ->frame[0x10]);
    if (frame >= 0x43 && frame < 0x49) {
        entry = (uint8_t)((uint8_t)(frame - 0x43) << 2);
        value = rd8((uint16_t)(0xC6E1 + entry));
        WR8(OBJ->hitbox_dx[slot], value);
        value = rd8((uint16_t)(0xC6E2 + entry));
        WR8(OBJ->hitbox_dy[slot], value);
        value = rd8((uint16_t)(0xC6E3 + entry));
        WR8(OBJ->hitbox_half_w[slot], value);
        value = rd8((uint16_t)(0xC6E4 + entry));
        WR8(OBJ->hitbox_half_h[slot], value);
        copy_back(0x10, slot, 0xC6D3);
        value = RD8(OBJ->facing_left[0x10]);
        WR8(OBJ->facing_left[slot], value);
        return;
    }
    WR8(OBJ->hitbox_half_w[slot], 0);
    WR8(OBJ->hitbox_half_h[slot], 0);
}

void abi_BoxByLeader12DD(void)
{
    BoxByLeader12DD(cpu.x);
}

/*
 * @routine 16CC:086 LoadWithLimbs16CC
 * @run 70:B886
 * WHAT IT DOES: Loads above the screen, counted in slot $10, with five kind $24 and two kind $25 limbs.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadWithLimbs16CC(uint8_t slot)
{
    uint8_t to = 0x11;

    load_record(slot, 0xB889);
    (void)INC8(OBJ->work_l[0x10]);
    WR8(OBJ->x_hi[slot], 0);
    WR8(OBJ->x_lo[slot], 0xA0);
    WR8(OBJ->y_hi[slot], 0xFF);
    WR8(OBJ->y_lo[slot], 0xA0);
    WR8(OBJ->vy_hi[slot], 0x02);
    WR8(OBJ->vy_lo[slot], 0x60);
    do {
        clear_slot(to, 0xB8AD);
        start_at_place(0x24, slot, to, 0xB8B2);
        to++;
    } while (to < 0x16);
    to++;
    clear_slot(to, 0xB8BB);
    start_at_place(0x25, slot, to, 0xB8C0);
    to++;
    clear_slot(to, 0xB8C4);
    start_at_place(0x25, slot, to, 0xB8C9);
}

void abi_LoadWithLimbs16CC(void)
{
    LoadWithLimbs16CC(cpu.x);
}

/*
 * @routine 088A:56A RunAndRecordPath088A
 * @run 70:AD6A
 * WHAT IT DOES: Runs the overlay's checks and state, records the place in two 64-byte paths, and starts the list channel for the frame.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RunAndRecordPath088A(uint8_t slot)
{
    uint8_t index = 0x3F, value, command;

    (void)INC8(OBJ->work_j[slot]);
    resident(slot, 0xAD70, 0xADAF);
    resident(slot, 0xAD73, 0xADD8);
    resident(slot, 0xAD76, 0xAE10);
    resident(slot, 0xAD79, 0xAE3F);
    resident(slot, 0xAD7C, 0xAE61);
    do {
        value = rd8((uint16_t)(0xBB65 + index));
        wr8((uint16_t)(0xBB66 + index), value);
        value = rd8((uint16_t)(0xBBA5 + index));
        wr8((uint16_t)(0xBBA6 + index), value);
        index--;
    } while (index != 0);
    value = RD8(OBJ->x_lo[slot]);
    wr8(0xBB66, value);
    value = RD8(OBJ->y_lo[slot]);
    wr8(0xBBA6, value);
    if (RD8(OBJ->work_l[slot]) != 0) {
        return;
    }
    push8(slot);
    command = (uint8_t)((uint8_t)(RD8(OBJ->frame[slot]) - 0x01) + 0x85);
    list_channel2(command, 0x05, 0xADAD);
    (void)pull8();
}

void abi_RunAndRecordPath088A(void)
{
    RunAndRecordPath088A(cpu.x);
}

/*
 * @routine 101B:483 SplitInTwo101B
 * @run 70:B483
 * WHAT IT DOES: Replaced by two kind $2D halves, each with its argument, wait and speeds.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SplitInTwo101B(uint8_t slot)
{
    uint8_t index = 0, to, piece, value;

    do {
        wr8(zHitSlot, index);
        if (!find_free_30(&to, 0xB489)) {
            break;
        }
        start_at_place(0x2D, slot, to, 0xB490);
        value = RD8(OBJ->facing_left[slot]);
        WR8(OBJ->facing_left[to], value);
        push8(slot);
        piece = rd8(zHitSlot);
        value = rd8((uint16_t)(0xB4C8 + piece));
        WR8(OBJ->start_arg[to], value);
        value = rd8((uint16_t)(0xB4CA + piece));
        WR8(OBJ->work_d[to], value);
        value = rd8((uint16_t)(0xB4CC + piece));
        WR8(OBJ->vx_hi[to], value);
        value = rd8((uint16_t)(0xB4CE + piece));
        WR8(OBJ->vx_lo[to], value);
        value = rd8((uint16_t)(0xB4D0 + piece));
        WR8(OBJ->vy_hi[to], value);
        value = rd8((uint16_t)(0xB4D2 + piece));
        WR8(OBJ->vy_lo[to], value);
        slot = pull8();
        index = rd8(zHitSlot);
        index++;
    } while (index < 0x02);
    ClearObject(slot);
}

void abi_SplitInTwo101B(void)
{
    SplitInTwo101B(cpu.x);
}

/*
 * @routine 101B:783 WakeBeforeLevelX101B
 * @run 70:B783
 * WHAT IT DOES: When the player's level X is in $200-$2ED: wakes, hit-tested, leaping by the side the player is on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WakeBeforeLevelX101B(uint8_t slot)
{
    uint8_t value, entry;
    Sum sum;

    value = RD8(OBJ->x_lo[0]);
    sum = add_bytes(value, rd8(ScrollXLo), false);
    WR8(ZP->temp00, sum.value);
    value = RD8(OBJ->x_hi[0]);
    sum = add_bytes(value, rd8(ScrollXHiScreen), sum.carry);
    if (sum.value != 0x02) {
        return;
    }
    if (RD8(ZP->temp00) >= 0xEE) {
        return;
    }
    record_event(slot, 0xB79F);
    WR8(OBJ->hitbox_on[slot], 0x02);
    value = RD8(OBJ->loop_flags[slot]);
    WR8(OBJ->loop_flags[slot], (uint8_t)(value | 0x40));
    entry = (uint8_t)(side_bit(slot, 0xB7AF) << 1);
    value = rd8((uint16_t)(0xB7C8 + entry));
    WR8(OBJ->vx_lo[slot], value);
    value = rd8((uint16_t)(0xB7C9 + entry));
    WR8(OBJ->vx_hi[slot], value);
    WR8(OBJ->vy_hi[slot], 0xFC);
    (void)INC8(OBJ->substate[slot]);
}

void abi_WakeBeforeLevelX101B(void)
{
    WakeBeforeLevelX101B(cpu.x);
}

/*
 * @routine 072C:708 FlyPatternUnlessHeld072C
 * @run 70:BF08
 * WHAT IT DOES: Not hit-tested; while slot $10 allows, flies the pattern for OBJ_WORK_D, cleared below the first screen.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FlyPatternUnlessHeld072C(uint8_t slot)
{
    uint8_t index, value;

    WR8(OBJ->hitbox_on[slot], 0);
    if ((RD8(OBJ->work_d[0x10]) & 0x03) != 0) {
        return;
    }
    (void)step_list(slot, 0xBF4E, true, 0xBF1D);
    index = RD8(OBJ->work_d[slot]);
    index = (uint8_t)(rd8((uint16_t)(0xBE24 + index)) + 0x04);
    value = rd8((uint16_t)(0xB46E + index));
    WR8(OBJ->vx_hi[slot], value);
    value = rd8((uint16_t)(0xB52E + index));
    WR8(OBJ->vx_lo[slot], value);
    value = rd8((uint16_t)(0xB5EE + index));
    WR8(OBJ->vy_hi[slot], value);
    value = rd8((uint16_t)(0xB6AE + index));
    WR8(OBJ->vy_lo[slot], value);
    move(slot, 0xBF42);
    resident_y(slot, index, 0xBF45, 0xBE56);
    if (RD8(OBJ->y_hi[slot]) == 0) {
        return;
    }
    ClearObject(slot);
}

void abi_FlyPatternUnlessHeld072C(void)
{
    FlyPatternUnlessHeld072C(cpu.x);
}

/*
 * @routine 09EB:239 StartParts09EB
 * @run 70:B239
 * WHAT IT DOES: Starts five kind $2B and eight kind $2C parts, places itself below the screen, waits $E0, state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StartParts09EB(uint8_t slot)
{
    uint8_t to = 0x20, facing;

    do {
        clear_slot(to, 0xB23E);
        start_at_place(0x2B, slot, to, 0xB243);
        facing = RD8(OBJ->facing_left[slot]);
        WR8(OBJ->facing_left[to], facing);
        to++;
    } while (to < 0x25);
    do {
        clear_slot(to, 0xB251);
        start_at_place(0x2C, slot, to, 0xB256);
        to++;
    } while (to < 0x2D);
    restart_animation(slot);
    WR8(OBJ->x_hi[slot], 0);
    WR8(OBJ->x_lo[slot], (uint8_t)(0xC0 - rd8(ScrollXLo)));
    WR8(OBJ->y_hi[slot], 0x01);
    WR8(OBJ->y_lo[slot], 0x80);
    WR8(OBJ->work_d[slot], 0xE0);
    (void)INC8(OBJ->state[slot]);
}

void abi_StartParts09EB(void)
{
    StartParts09EB(cpu.x);
}

/*
 * @routine 10CC:550 ListSeedFreeSlot10CC
 * @run 70:BD50
 * WHAT IT DOES: At step 1 of every fourth count starts a kind $28 object in a free slot of $13-$1F; at the list's end substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListSeedFreeSlot10CC(uint8_t slot)
{
    uint8_t to = 0x13, facing;

    if (step_list(slot, 0xBD97, true, 0xBD5B) == FRAME_LIST_ENDED) {
        WR8(OBJ->work_l[slot], 0x01);
        WR8(OBJ->work_e[slot], 0xB0);
        (void)INC8(OBJ->substate[slot]);
        return;
    }
    if (RD8(OBJ->anim_step[slot]) != 0x01) {
        return;
    }
    if ((RD8(OBJ->work_d[slot]) & 0x03) != 0) {
        return;
    }
    while (RD8(OBJ->kind[to]) != 0) {
        to++;
        if (to >= 0x20) {
            return;
        }
    }
    start_at_place(0x28, slot, to, 0xBD7D);
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[to], facing);
    WR8(OBJ->start_arg[to], 0x01);
}

void abi_ListSeedFreeSlot10CC(void)
{
    ListSeedFreeSlot10CC(cpu.x);
}

/*
 * @routine 12DB:16D HoldThenShoot12DB
 * @run 70:B16D
 * WHAT IT DOES: Holds the player and the scroll's limit at X $380; throws kind $25 at step 9; at the list's end a wait of $40 and state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HoldThenShoot12DB(uint8_t slot)
{
    FrameStep step;

    WR8(OBJ->work_e[0], 0x03);
    wr8(PlayerStartPose, 0x02);
    WR8(OBJ->work_f[0], 0);
    wr8(ScrollXMaxHi, 0x03);
    wr8(ScrollXMaxLo, 0x80);
    step = step_list(slot, 0xB1B4, true, 0xB18F);
    if (step == FRAME_LIST_ENDED) {
        restart_animation(slot);
        WR8(OBJ->work_d[slot], 0x40);
        (void)INC8(OBJ->state[slot]);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->anim_step[slot]) != 0x09) {
        return;
    }
    clear_slot(0x50, 0xB19F);
    start_at_place(0x25, slot, 0x50, 0xB1A4);
}

void abi_HoldThenShoot12DB(void)
{
    HoldThenShoot12DB(cpu.x);
}

/*
 * @routine 12DD:7D6 LoadShotByArg12DD
 * @run 71:C7D6
 * WHAT IT DOES: Loads at one of the places the start argument names, X mirrored while OBJ_WORK_D is set.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadShotByArg12DD(uint8_t slot)
{
    uint8_t value, entry;

    load_record(slot, 0xC7D9);
    value = RD8(OBJ->hitbox_on[slot]);
    WR8(OBJ->hitbox_on[slot], (uint8_t)(value | 0x80));
    WR8(OBJ->vy_hi[slot], 0xFC);
    WR8(OBJ->vy_lo[slot], 0x00);
    WR8(OBJ->work_e[slot], 0x24);
    entry = (uint8_t)(RD8(OBJ->start_arg[slot]) << 2);
    value = rd8((uint16_t)(0xC81E + entry));
    WR8(OBJ->x_hi[slot], value);
    value = rd8((uint16_t)(0xC81D + entry));
    WR8(OBJ->x_lo[slot], value);
    value = rd8((uint16_t)(0xC820 + entry));
    WR8(OBJ->y_hi[slot], value);
    value = rd8((uint16_t)(0xC81F + entry));
    WR8(OBJ->y_lo[slot], value);
    if (RD8(OBJ->work_d[slot]) == 0) {
        return;
    }
    value = RD8(OBJ->x_lo[slot]);
    WR8(OBJ->x_lo[slot], (uint8_t)((value ^ 0xFF) + 1));
}

void abi_LoadShotByArg12DD(void)
{
    LoadShotByArg12DD(cpu.x);
}

/*
 * @routine 161B:646 SpawnWhileWaiting161B
 * @run 70:B646
 * WHAT IT DOES: Throws kind $34 pieces while OBJ_WORK_H counts, then shows itself, waits again and becomes hit-tested, state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpawnWhileWaiting161B(uint8_t slot)
{
    RandomResult r;
    uint8_t to;

    if (RD8(OBJ->substate[slot]) != 0) {
        if (DEC8(OBJ->work_h[slot]) != 0) {
            return;
        }
        WR8(OBJ->hitbox_on[slot], 0x02);
        WR8(OBJ->sprite_attr[slot], 0);
        (void)INC8(OBJ->state[slot]);
        return;
    }
    if ((RD8(OBJ->work_h[slot]) & 0x07) == 0) {
        if (find_free_30(&to, 0xB655)) {
            start_at_place(0x34, slot, to, 0xB65C);
            r = random_(0xB65F);
            WR8(OBJ->start_arg[to], (uint8_t)(r.value & 0x07));
        }
    }
    if (DEC8(OBJ->work_h[slot]) != 0) {
        return;
    }
    WR8(OBJ->work_h[slot], 0x20);
    WR8(OBJ->frame[slot], 0x0E);
    WR8(OBJ->sprite_attr[slot], 0x10);
    (void)INC8(OBJ->substate[slot]);
}

void abi_SpawnWhileWaiting161B(void)
{
    SpawnWhileWaiting161B(cpu.x);
}

/*
 * @routine 161D:71F ListLunge161D
 * @run 71:C71F
 * WHAT IT DOES: Lunges during steps 7-10 of the list (sounds at 8); at its end state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListLunge161D(uint8_t slot, uint8_t y)
{
    uint8_t anim, entry, value;

    if (step_list_both(slot, 0xC766, true, &y, 0xC72A) == FRAME_LIST_ENDED) {
        WR8(OBJ->state[slot], 0x03);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    anim = RD8(OBJ->anim_step[slot]);
    if (anim < 0x07 || anim >= 0x0B) {
        return;
    }
    if (anim == 0x08) {
        sound(0x87, slot, y, 0xC740);
        jsr_push(0xC745);
        (void)SoundIfOnFirstScreen(0x1A, slot, y);
        jsr_pop();
    }
    entry = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    value = rd8((uint16_t)(0xC78A + entry));
    WR8(OBJ->vx_hi[slot], value);
    value = rd8((uint16_t)(0xC789 + entry));
    WR8(OBJ->vx_lo[slot], value);
    WR8(ZP->product.mid, 0x0C);
    cpu.x = slot;                               /* the resident probe takes the registers */
    cpu.y = entry;
    cpu.a = 0x0C;
    abi_nz(cpu.a);
    run_routine(0xAB3A);
}

void abi_ListLunge161D(void)
{
    ListLunge161D(cpu.x, cpu.y);
}

/*
 * @routine 10CB:72F SeedWhileLeader10CB
 * @run 70:B72F
 * WHAT IT DOES: Runs the list at $B777 throwing kind $27 at frame $4F; when slot 0 reaches state 9, substate 5.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SeedWhileLeader10CB(uint8_t slot)
{
    uint8_t to = 0x30, y = 0;
    FrameStep step;

    if (RD8(OBJ->state[0]) == 0x09) {
        restart_animation(slot);
        WR8(OBJ->substate[slot], 0x05);
        return;
    }
    step = step_list_both(slot, 0xB777, true, &y, 0xB74D);
    if (step == FRAME_LIST_ENDED) {
        (void)INC8(OBJ->substate[slot]);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->frame[slot]) != 0x4F) {
        return;
    }
    while (RD8(OBJ->kind[to]) != 0) {
        to++;
        if (to >= 0x34) {
            return;
        }
    }
    clear_slot(to, 0xB768);
    start_at_place(0x27, slot, to, 0xB76D);
    sound(0x1E, slot, to, 0xB772);
}

void abi_SeedWhileLeader10CB(void)
{
    SeedWhileLeader10CB(cpu.x);
}
