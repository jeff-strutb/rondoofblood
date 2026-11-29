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
#include "calls_b19.h"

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

static bool find_free_20(uint8_t *to, uint16_t ret)
{
    uint8_t found_a;
    bool found;

    jsr_push(ret);
    *to = FindFreeSlotFrom20(&found_a, &found);
    jsr_pop();
    return found;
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

static void script_at(uint8_t number, uint8_t at_slot, uint16_t ret)
{
    jsr_push(ret);
    (void)StartScriptSlotKind1(number, at_slot);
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

static void swing(uint8_t slot, uint8_t height, uint16_t scale_ret)
{
    uint8_t value;

    WR8(ZP->temp00, height);
    WR8(ZP->temp01, 0);
    value = RD8(OBJ->work_g[slot]);
    jsr_push(scale_ret);
    (void)ScaleByCosine(value);
    jsr_pop();
    value = rd8(zProduct1);
    WR8(OBJ->vy_lo[slot], value);
    value = rd8(zProduct2);
    WR8(OBJ->vy_hi[slot], value);
}

static void swing_on(uint8_t slot, uint8_t step)
{
    uint8_t value = RD8(OBJ->work_g[slot]);

    WR8(OBJ->work_g[slot], (uint8_t)(value + step));
}

/*
 * @routine 12DB:25E CountThenFire12DB
 * @run 70:B25E
 * WHAT IT DOES: Runs the list and $B297; after OBJ_WORK_D counts: script $86, a kind $27 object in slot $40, sound $72, rising, state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CountThenFire12DB(uint8_t slot, uint8_t y)
{
    step_list_y(slot, 0xB168, true, &y, 0xB269);
    resident_y(slot, y, 0xB26C, 0xB297);         /* the spawn on odd frames: it takes Y */
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    push8(slot);
    script_at(0x86, 0x05, 0xB279);
    (void)pull8();
    clear_slot(0x40, 0xB27F);
    start_at_place(0x27, slot, 0x40, 0xB284);
    sound(0x72, slot, 0x40, 0xB289);
    WR8(OBJ->vy_hi[slot], 0xFF);
    WR8(OBJ->vy_lo[slot], 0x80);
    (void)INC8(OBJ->state[slot]);
}

void abi_CountThenFire12DB(void)
{
    CountThenFire12DB(cpu.x, cpu.y);
}

/*
 * @routine 12DE:348 MoveBounceByTable12DE
 * @run 71:CB48
 * WHAT IT DOES: Moves across at the speed OBJ_WORK_E picks, turning round at a wall.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void MoveBounceByTable12DE(uint8_t slot, uint8_t y)
{
    AxisMove moved;
    uint8_t entry, value, hit;

    entry = (uint8_t)(RD8(OBJ->work_e[slot]) << 1);
    value = rd8((uint16_t)(0xCB82 + entry));
    WR8(OBJ->vx_hi[slot], value);
    value = rd8((uint16_t)(0xCB81 + entry));
    WR8(OBJ->vx_lo[slot], value);
    jsr_push(0xCB5C);
    moved = ApplyVelocityX(slot);
    jsr_pop();
    WR8(ZP->product.mid, 0x0A);
    (void)axis_move_flags_shim(moved);           /* the move's C goes into the probe */
    jsr_push(0xCB65);
    (void)ProbeTerrain(0x02, slot, y, (cpu.p & P_C) != 0);
    jsr_pop();
    entry = (uint8_t)(((RD8(OBJ->vx_hi[slot]) >> 7) ^ 0x01) << 1);   /* two ROLs and AND #1: bit 7 */
    hit = rd8((uint16_t)(TileHit + entry));
    hit = (uint8_t)(hit | rd8((uint16_t)(TileHit + 1 + entry)));
    if ((hit & 0x02) == 0) {
        return;
    }
    jsr_push(0xCB7E);
    (void)NegateVelocityX(slot);
    jsr_pop();
    (void)ApplyVelocityX(slot);
}

void abi_MoveBounceByTable12DE(void)
{
    MoveBounceByTable12DE(cpu.x, cpu.y);
}

/*
 * @routine 13FB:74E StrikeSoundsByStep13FB
 * @run 70:B74E
 * WHAT IT DOES: Runs the list at $B787, the sound for OBJ_WORK_I at step 10; at its end state 2.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StrikeSoundsByStep13FB(uint8_t slot, uint8_t y)
{
    uint8_t index;
    FrameStep step = step_list_both(slot, 0xB787, true, &y, 0xB759);

    if (step == FRAME_LIST_ENDED) {
        WR8(OBJ->state[slot], 0x02);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->anim_step[slot]) == 0x0A) {
        index = (uint8_t)(RD8(OBJ->work_i[slot]) - 1);
        sound(rd8((uint16_t)(0xB7AC + index)), slot, index, 0xB76E);
    }
    if (RD8(OBJ->anim_step[slot]) != 0x0B) {
        return;
    }
    WR8(OBJ->work_i[slot], 0);
    WR8(OBJ->work_l[slot], 0x01);
}

void abi_StrikeSoundsByStep13FB(void)
{
    StrikeSoundsByStep13FB(cpu.x, cpu.y);
}

/*
 * @routine 161C:283 TossThenBecome9B161C
 * @run 70:BA83
 * WHAT IT DOES: Loads moving away from or toward the player; falls animated for OBJ_WORK_E counts and then becomes kind $9B.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void TossThenBecome9B161C(uint8_t slot)
{
    SideResult side;
    uint8_t y;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xBA8B);
        jsr_push(0xBA8E);
        side = SideOfPlayer(slot);
        jsr_pop();
        if ((side.sides & 0x01) != 0) {
            jsr_push(0xBA95);
            (void)NegateVelocityX(slot);
            jsr_pop();
        }
        return;
    }
    if (DEC8(OBJ->work_e[slot]) == 0) {
        WR8(OBJ->kind[slot], 0x9B);
        WR8(OBJ->state[slot], 0);
        return;
    }
    (void)step_list_at(slot, RD8(OBJ->work_d[slot]), 0xBABC, &y, 0xBAB6);
    jsr_push(0xBAB9);
    (void)ApplyGravityUnlimited(slot);
    jsr_pop();
    (void)ApplyVelocity(slot);
}

void abi_TossThenBecome9B161C(void)
{
    TossThenBecome9B161C(cpu.x);
}

/*
 * @routine 161D:3F4 FallDroppingKind9C161D
 * @run 71:C3F4
 * WHAT IT DOES: Falls, cleared below the first screen; every eighth count of OBJ_WORK_E leaves a kind $9C object.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallDroppingKind9C161D(uint8_t slot)
{
    uint8_t to;

    (void)step_list(slot, 0xC42D, true, 0xC3FF);
    add_vy(slot, 0x14, false);
    move_y(slot, 0xC413);
    if (RD8(OBJ->y_hi[slot]) != 0) {
        ClearObject(slot);
        return;
    }
    if ((RD8(OBJ->work_e[slot]) & 0x07) != 0) {
        return;
    }
    if (!find_free_30(&to, 0xC425)) {
        return;
    }
    start_at_place(0x9C, slot, to, 0xC42C);
}

void abi_FallDroppingKind9C161D(void)
{
    FallDroppingKind9C161D(cpu.x);
}

/*
 * @routine 18DB:53C SwingThenScript18DB
 * @run 70:B53C
 * WHAT IT DOES: Bobs by the cosine of OBJ_WORK_G; after OBJ_WORK_E counts script $83, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SwingThenScript18DB(uint8_t slot)
{
    swing(slot, 0xE0, 0xB548);
    move_y(slot, 0xB555);
    swing_on(slot, 0x04);
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    push8(slot);
    script_at(0x83, 0x04, 0xB56B);
    (void)pull8();
    WR8(OBJ->work_e[slot], 0x80);
    (void)INC8(OBJ->substate[slot]);
}

void abi_SwingThenScript18DB(void)
{
    SwingThenScript18DB(cpu.x);
}

/*
 * @routine 18DB:575 SwingThenChannel18DB
 * @run 70:B575
 * WHAT IT DOES: Bobs by the cosine of OBJ_WORK_G; after OBJ_WORK_E counts list channel $82, state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SwingThenChannel18DB(uint8_t slot)
{
    swing(slot, 0xE0, 0xB581);
    move_y(slot, 0xB58E);
    swing_on(slot, 0x04);
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    push8(slot);
    list_channel2(0x82, 0x05, 0xB5A4);
    (void)pull8();
    WR8(OBJ->frame[slot], 0);
    (void)INC8(OBJ->state[slot]);
    WR8(OBJ->substate[slot], 0);
}

void abi_SwingThenChannel18DB(void)
{
    SwingThenChannel18DB(cpu.x);
}

/*
 * @routine 18DC:100 WalkInsideScreen18DC
 * @run 70:B900
 * WHAT IT DOES: Between X $40 and $C0 on the first screen walks; outside it the substate counts on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WalkInsideScreen18DC(uint8_t slot)
{
    uint8_t x, entry, speed;

    if (RD8(OBJ->x_hi[slot]) == 0) {
        x = RD8(OBJ->x_lo[slot]);
        if (x < 0xC0 && x >= 0x40) {
            (void)step_list(slot, 0xB6E9, true, 0xB91B);
            entry = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
            speed = rd8((uint16_t)(0xB6FA + entry));
            WR8(OBJ->vx_lo[slot], speed);
            speed = rd8((uint16_t)(0xB6FB + entry));
            WR8(OBJ->vx_hi[slot], speed);
            (void)ApplyVelocityX(slot);
            return;
        }
    }
    restart_animation(slot);
    (void)INC8(OBJ->substate[slot]);
}

void abi_WalkInsideScreen18DC(void)
{
    WalkInsideScreen18DC(cpu.x);
}

/*
 * @routine 0B4C:19B ListSpit0B4C
 * @run 70:B99B
 * WHAT IT DOES: Runs the list at $B9D5, spitting kind $25 at frame $15; at its end clears it and goes to state 5.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListSpit0B4C(uint8_t slot, uint8_t y)
{
    uint8_t facing;
    FrameStep step = step_list_both(slot, 0xB9D5, false, &y, 0xB9A6);

    if (step == FRAME_LIST_ENDED) {
        clear_slot(0x51, 0xB9C9);
        restart_animation(slot);
        WR8(OBJ->state[slot], 0x05);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->frame[slot]) != 0x15) {
        return;
    }
    sound(0x20, slot, y, 0xB9B6);
    start_at_place(0x25, slot, 0x51, 0xB9BD);
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[0x51], facing);
}

void abi_ListSpit0B4C(void)
{
    ListSpit0B4C(cpu.x, cpu.y);
}

/*
 * @routine 0EBE:460 ThrowThenWait0EBE
 * @run 71:CC60
 * WHAT IT DOES: Animates, throwing kind $39 at frame $2C; at the list's end (or off the first screen) state 3 with the next wait.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ThrowThenWait0EBE(uint8_t slot)
{
    uint8_t to, index, value;

    if (RD8(OBJ->y_hi[slot]) == 0) {
        resident_y(slot, 0x02, 0xCC6A, 0xCB86);         /* face and animate: Z ended, C a new frame */
        if ((cpu.p & P_Z) == 0) {
            if ((cpu.p & P_C) == 0) {
                return;
            }
            if (RD8(OBJ->frame[slot]) != 0x2C) {
                return;
            }
            if (!find_free_30(&to, 0xCC78)) {
                return;
            }
            (void)StartObjectAtPlace(0x39, slot, to);
            return;
        }
    }
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x03);
    (void)INC8(OBJ->work_f[slot]);
    index = (uint8_t)(RD8(OBJ->work_f[slot]) & 0x03);
    value = rd8((uint16_t)(0xCC9A + index));
    WR8(OBJ->work_d[slot], value);
}

void abi_ThrowThenWait0EBE(void)
{
    ThrowThenWait0EBE(cpu.x);
}

/*
 * @routine 161C:0F6 ThrowThenWait161C
 * @run 70:B8F6
 * WHAT IT DOES: Animates, throwing kind $36 at frame $21; at the list's end (or off the first screen) state 3 with the next wait.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ThrowThenWait161C(uint8_t slot)
{
    uint8_t to, index, value;

    if (RD8(OBJ->y_hi[slot]) == 0) {
        resident_y(slot, 0x02, 0xB900, 0xB81C);         /* face and animate: Z ended, C a new frame */
        if ((cpu.p & P_Z) == 0) {
            if ((cpu.p & P_C) == 0) {
                return;
            }
            if (RD8(OBJ->frame[slot]) != 0x21) {
                return;
            }
            if (!find_free_30(&to, 0xB90E)) {
                return;
            }
            (void)StartObjectAtPlace(0x36, slot, to);
            return;
        }
    }
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x03);
    (void)INC8(OBJ->work_f[slot]);
    index = (uint8_t)(RD8(OBJ->work_f[slot]) & 0x03);
    value = rd8((uint16_t)(0xB930 + index));
    WR8(OBJ->work_d[slot], value);
}

void abi_ThrowThenWait161C(void)
{
    ThrowThenWait161C(cpu.x);
}

/*
 * @routine 12DC:0E1 LoadSpreadBySlot12DC
 * @run 70:B8E1
 * WHAT IT DOES: Loads by the slot from $20: a count, a first displacement, then a speed up or down.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadSpreadBySlot12DC(uint8_t slot)
{
    uint8_t index, value;

    load_record(slot, 0xB8E4);
    index = (uint8_t)(slot - 0x20);
    value = rd8((uint16_t)(0xB963 + index));
    WR8(OBJ->work_e[slot], value);
    index = (uint8_t)(index << 1);
    value = rd8((uint16_t)(0xB91B + index));
    WR8(OBJ->vx_hi[slot], value);
    value = rd8((uint16_t)(0xB91C + index));
    WR8(OBJ->vy_hi[slot], value);
    move(slot, 0xB901);
    index = (uint8_t)((uint8_t)(slot - 0x20) << 2);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    value = rd8((uint16_t)(0xB936 + index));
    WR8(OBJ->vy_hi[slot], value);
    value = rd8((uint16_t)(0xB935 + index));
    WR8(OBJ->vy_lo[slot], value);
}

void abi_LoadSpreadBySlot12DC(void)
{
    LoadSpreadBySlot12DC(cpu.x);
}

/*
 * @routine 12DE:1E5 PopThenRise12DE
 * @run 71:C9E5
 * WHAT IT DOES: Loads at a random height below; then rises animated until its list ends.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PopThenRise12DE(uint8_t slot)
{
    RandomResult r;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xC9ED);
        r = random_(0xC9F0);
        WR8(OBJ->vy_hi[slot], (uint8_t)((r.value & 0x0F) - 0x1C));
        move_y(slot, 0xC9FB);
        WR8(OBJ->vy_hi[slot], 0xFE);
        WR8(OBJ->vy_lo[slot], 0x80);
        return;
    }
    WR8(OBJ->sprite_attr[slot], 0x8C);
    move_y(slot, 0xCA0E);
    if (step_list(slot, 0xCA1F, true, 0xCA19) != FRAME_LIST_ENDED) {
        return;
    }
    ClearObject(slot);
}

void abi_PopThenRise12DE(void)
{
    PopThenRise12DE(cpu.x);
}

/*
 * @routine 16CB:7C3 FallThenGone16CB
 * @run 70:B7C3
 * WHAT IT DOES: Falls animated (sound $8E at step 3); below the first screen the raster effect off and cleared.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallThenGone16CB(uint8_t slot, uint8_t y)
{
    if (step_list_both(slot, 0xB7FD, true, &y, 0xB7CE) == FRAME_CHANGED) {
        if (RD8(OBJ->anim_step[slot]) == 0x03) {
            sound(0x8E, slot, y, 0xB7DC);
        }
    }
    move(slot, 0xB7DF);
    add_vy(slot, 0x09, false);
    if (RD8(OBJ->y_hi[slot]) == 0) {
        return;
    }
    wr8(zRasterArg, 0);
    wr8(zRasterEffect, 0);
    ClearObject(slot);
}

void abi_FallThenGone16CB(void)
{
    FallThenGone16CB(cpu.x, cpu.y);
}

/*
 * @routine 18DD:173 MarkInPool18DD
 * @run 71:C173
 * WHAT IT DOES: Marks (bit 7) one unmarked entry of the 112 at $3F90; with none left script $85, a wait and the state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void MarkInPool18DD(uint8_t slot)
{
    RandomResult r;
    uint8_t index, entry;

    WR8(ZP->temp00, 0x10);
    do {
        do {
            r = random_(0xC17A);
            index = (uint8_t)(r.value & 0x7F);
        } while (index >= 0x70);
        entry = rd8((uint16_t)(0x3F90 + index));
        if ((entry & 0x80) == 0) {
            goto mark;
        }
    } while (DEC8(ZP->temp00) != 0);
    index = 0;
    do {
        entry = rd8((uint16_t)(0x3F90 + index));
        if ((entry & 0x80) == 0) {
            goto mark;
        }
        index++;
    } while (index != 0x70);
    push8(slot);
    script_at(0x85, 0x0B, 0xC19D);
    (void)pull8();
    WR8(OBJ->work_e[slot], 0x40);
    (void)INC8(OBJ->state[slot]);
    return;
mark:
    wr8((uint16_t)(0x3F90 + index), (uint8_t)(entry | 0x80));
}

void abi_MarkInPool18DD(void)
{
    MarkInPool18DD(cpu.x);
}

/*
 * @routine 0B4A:679 BlinkThenWakeOther0B4A
 * @run 70:AE79
 * WHAT IT DOES: State 2 blinks for 4 counts; state 3 sets the slot in the start argument to state 2 and goes.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BlinkThenWakeOther0B4A(uint8_t slot)
{
    uint8_t state, index, value;

    state = RD8(OBJ->state[slot]);
    if (state == 0) {
        load_record(slot, 0xAE81);
        WR8(OBJ->frame[slot], 0);
        WR8(OBJ->work_d[slot], 0x04);
        return;
    }
    if (state == 1) {
        return;
    }
    if (state == 2) {
        index = (uint8_t)(RD8(OBJ->work_d[slot]) & 0x01);
        value = rd8((uint16_t)(0xAEB4 + index));
        WR8(OBJ->frame[slot], value);
        if (DEC8(OBJ->work_d[slot]) != 0) {
            return;
        }
        (void)INC8(OBJ->state[slot]);
        return;
    }
    index = RD8(OBJ->start_arg[slot]);
    if (index == 0) {
        return;
    }
    WR8(OBJ->state[index], 0x02);
    ClearObject(slot);
}

void abi_BlinkThenWakeOther0B4A(void)
{
    BlinkThenWakeOther0B4A(cpu.x);
}

/*
 * @routine 0CAC:0CE CircleCentre0CAC
 * @run 70:B8CE
 * WHAT IT DOES: Circles the screen's centre at radius $50 by OBJ_WORK_E; at angle $C0 the substate counts on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CircleCentre0CAC(uint8_t slot)
{
    uint8_t value;

    (void)step_list(slot, 0xB8AB, true, 0xB8D9);
    WR8(OBJ->x_hi[slot], 0);
    WR8(OBJ->x_lo[slot], 0x80);
    WR8(OBJ->y_hi[slot], 0);
    WR8(OBJ->y_lo[slot], 0x70);
    WR8(ZP->temp00, 0);
    WR8(ZP->temp01, 0x50);
    value = RD8(OBJ->work_e[slot]);
    velocity_from_angle(value, slot, 0xB8F5);
    move(slot, 0xB8F8);
    (void)INC8(OBJ->work_e[slot]);
    resident(slot, 0xB8FE, 0xB909);              /* the start at counts, with its sound */
    if (RD8(OBJ->work_e[slot]) != 0xC0) {
        return;
    }
    (void)INC8(OBJ->substate[slot]);
}

void abi_CircleCentre0CAC(void)
{
    CircleCentre0CAC(cpu.x);
}

/*
 * @routine 0EBC:2BE SprinkleKind9A0EBC
 * @run 70:BABE
 * WHAT IT DOES: Sound and load; then each time a kind $9A object scattered 0-15 to the right.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SprinkleKind9A0EBC(uint8_t slot, uint8_t y)
{
    RandomResult r;
    uint8_t to, value;
    Sum sum;

    if (RD8(OBJ->state[slot]) == 0) {
        sound(0x59, slot, y, 0xBAC8);
        load_record_tail_(slot);
        return;
    }
    if (!find_free_20(&to, 0xBACE)) {
        return;
    }
    start_at_place(0x9A, slot, to, 0xBAD5);
    value = (uint8_t)(RD8(OBJ->work_d[slot]) & 0x07);
    WR8(OBJ->work_e[to], value);
    WR8(OBJ->sprite_attr[to], 0x10);
    (void)INC8(OBJ->work_d[slot]);
    r = random_(0xBAE8);
    sum = add_bytes((uint8_t)(r.value & 0x0F), RD8(OBJ->x_lo[to]), false);
    WR8(OBJ->x_lo[to], sum.value);
    sum = add_bytes(0, RD8(OBJ->x_hi[to]), sum.carry);
    WR8(OBJ->x_hi[to], sum.value);
}

void abi_SprinkleKind9A0EBC(void)
{
    SprinkleKind9A0EBC(cpu.x, cpu.y);
}

/*
 * @routine 0EC0:2B0 LoadAtRandomSide0EC0
 * @run 71:DAB0
 * WHAT IT DOES: Loads at one side of the screen, at one of four heights, with that side's speed.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadAtRandomSide0EC0(uint8_t slot)
{
    RandomResult r;
    uint8_t entry, value;

    load_record(slot, 0xDAB3);
    r = random_(0xDAB6);
    WR8(OBJ->work_d[slot], r.value);
    entry = (uint8_t)((r.value & 0x01) << 2);
    value = rd8((uint16_t)(0xDAEC + entry));
    WR8(OBJ->vx_hi[slot], value);
    value = rd8((uint16_t)(0xDAEB + entry));
    WR8(OBJ->vx_lo[slot], value);
    value = rd8((uint16_t)(0xDAEE + entry));
    WR8(OBJ->x_hi[slot], value);
    value = rd8((uint16_t)(0xDAED + entry));
    WR8(OBJ->x_lo[slot], value);
    r = random_(0xDAD9);
    value = rd8((uint16_t)(0xDAF3 + (r.value & 0x03)));
    WR8(OBJ->y_lo[slot], value);
    value = side_bit(slot, 0xDAE5);
    WR8(OBJ->facing_left[slot], value);
}

void abi_LoadAtRandomSide0EC0(void)
{
    LoadAtRandomSide0EC0(cpu.x);
}

/*
 * @routine 10CC:02D BobWhileList10CC
 * @run 70:B82D
 * WHAT IT DOES: Bobs while its list runs; then starts upward, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BobWhileList10CC(uint8_t slot)
{
    swing(slot, 0x30, 0xB839);
    move_y(slot, 0xB846);
    swing_on(slot, 0x02);
    if (step_list(slot, 0xB868, true, 0xB85A) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->vy_hi[slot], 0xFC);
    WR8(OBJ->vy_lo[slot], 0);
    (void)INC8(OBJ->substate[slot]);
}

void abi_BobWhileList10CC(void)
{
    BobWhileList10CC(cpu.x);
}

/*
 * @routine 117C:38C LandAnimateByRise117C
 * @run 70:BB8C
 * WHAT IT DOES: Fades its attribute by OBJ_WORK_H, stops on landing, and shows frame $1B falling or the list rising.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LandAnimateByRise117C(uint8_t slot, uint8_t y)
{
    uint8_t wait;
    Mover mover;

    wait = RD8(OBJ->work_h[slot]);
    if (wait != 0) {
        y = (uint8_t)(wait >> 4);
        WR8(OBJ->sprite_attr[slot], (uint8_t)(y + 0x8C));
        (void)DEC8(OBJ->work_h[slot]);
    }
    resident_y(slot, y, 0xBBA2, 0xBBD8);         /* the landing by row; it keeps Y */
    WR8(ZP->product.mid, 0x08);
    jsr_push(0xBBA9);
    mover = StopOnLanding(0x08, slot, cpu.y, false);
    jsr_pop();
    if (mover_landed(mover)) {
        WR8(OBJ->substate[slot], 0);
        (void)INC8(OBJ->state[slot]);
    }
    if ((RD8(OBJ->vy_hi[slot]) & 0x80) == 0) {
        WR8(OBJ->frame[slot], 0x1B);
        return;
    }
    WR8(ZP->temp10, 0xC7);
    WR8(ZP->temp11, 0xBB);
    y = mover.wall.column;
    (void)StepObjectFrames(slot, &y);
}

void abi_LandAnimateByRise117C(void)
{
    LandAnimateByRise117C(cpu.x, cpu.y);
}

/*
 * @routine 12DB:70B RiseToTop12DB
 * @run 70:B70B
 * WHAT IT DOES: Rises faster each count; at Y $40 stops there and the substate counts on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RiseToTop12DB(uint8_t slot)
{
    uint8_t value;
    Sum sum;

    (void)step_list(slot, 0xB682, true, 0xB716);
    move(slot, 0xB719);
    resident(slot, 0xB71C, 0xB687);
    resident(slot, 0xB71F, 0xB6A1);
    value = RD8(OBJ->vy_lo[slot]);
    sum = sub_bytes(value, 0x18, true);
    WR8(OBJ->vy_lo[slot], sum.value);
    value = RD8(OBJ->vy_hi[slot]);
    sum = sub_bytes(value, 0x00, sum.carry);
    WR8(OBJ->vy_hi[slot], sum.value);
    if (RD8(OBJ->y_lo[slot]) >= 0x40) {
        return;
    }
    WR8(OBJ->y_lo[slot], 0x40);
    restart_animation(slot);
    (void)INC8(OBJ->substate[slot]);
}

void abi_RiseToTop12DB(void)
{
    RiseToTop12DB(cpu.x);
}

/*
 * @routine 12DE:4D6 ListFallThenCrash12DE
 * @run 71:CCD6
 * WHAT IT DOES: Runs the list and $CAF4; carry from it: two sounds, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListFallThenCrash12DE(uint8_t slot, uint8_t y)
{
    uint8_t value;
    Sum sum;
    FrameStep step = step_list_both(slot, 0xCD11, true, &y, 0xCCE1);

    cpu.x = slot;
    step_frames_exit_shim(step, y);              /* the resident fall takes Y and C */
    call_routine(0xCCE4, 0xCAF4);
    if ((cpu.p & P_C) == 0) {
        value = RD8(OBJ->vy_lo[slot]);
        sum = sub_bytes(value, 0x18, true);
        WR8(OBJ->vy_lo[slot], sum.value);
        value = RD8(OBJ->vy_hi[slot]);
        sum = sub_bytes(value, 0x00, sum.carry);
        WR8(OBJ->vy_hi[slot], sum.value);
        return;
    }
    sound(0x4A, slot, cpu.y, 0xCCFD);
    sound(0x7D, slot, cpu.y, 0xCD02);
    restart_animation(slot);
    WR8(OBJ->work_k[slot], 0x01);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListFallThenCrash12DE(void)
{
    ListFallThenCrash12DE(cpu.x, cpu.y);
}

/*
 * @routine 0EBF:15E DiveWhenNear0EBF
 * @run 71:D15E
 * WHAT IT DOES: On screen and within $60 across: dives (state 4, substate 2) with a random time.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DiveWhenNear0EBF(uint8_t slot)
{
    RandomResult r;
    uint8_t value;

    resident_y(slot, 0, 0xD162, 0xD19C);         /* face and animate */
    value = RD8(OBJ->x_hi[slot]);
    if ((uint8_t)(value | RD8(OBJ->y_hi[slot])) != 0) {
        return;
    }
    if (near_x(slot, 0xD16D).distance >= 0x60) {
        return;
    }
    restart_animation(slot);
    value = RD8(OBJ->scroll_band[slot]);
    WR8(OBJ->scroll_band[slot], (uint8_t)(value & 0x80));
    WR8(OBJ->vy_hi[slot], 0x03);
    r = random_(0xD187);
    WR8(OBJ->work_j[slot], (uint8_t)((r.value & 0x7F) + 0x44));
    WR8(OBJ->state[slot], 0x04);
    WR8(OBJ->substate[slot], 0x02);
}

void abi_DiveWhenNear0EBF(void)
{
    DiveWhenNear0EBF(cpu.x);
}

/*
 * @routine 0EBF:3B5 FlyTillLevel0EBF
 * @run 71:D3B5
 * WHAT IT DOES: Flies until its Y speed levels off (0 or $FFFF) or it is above Y $10; then state 5.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FlyTillLevel0EBF(uint8_t slot)
{
    uint8_t value;

    resident_y(slot, 0x04, 0xD3BA, 0xD19C);
    resident(slot, 0xD3BD, 0xD3A8);
    move(slot, 0xD3C0);
    if (RD8(OBJ->y_hi[slot]) != 0) {
        return;
    }
    if (RD8(OBJ->y_lo[slot]) >= 0x10) {
        if ((RD8(OBJ->work_h[slot]) & 0x01) != 0) {
            return;
        }
        resident(slot, 0xD3D6, 0xD2C9);
        value = RD8(OBJ->vy_hi[slot]);
        if ((uint8_t)(value | RD8(OBJ->vy_lo[slot])) != 0) {
            value = RD8(OBJ->vy_hi[slot]);
            if ((uint8_t)(value & RD8(OBJ->vy_lo[slot])) != 0xFF) {
                return;
            }
        }
    }
    WR8(OBJ->state[slot], 0x05);
    WR8(OBJ->substate[slot], 0);
}

void abi_FlyTillLevel0EBF(void)
{
    FlyTillLevel0EBF(cpu.x);
}

/*
 * @routine 117C:00E FlyTillLevel117C
 * @run 70:B80E
 * WHAT IT DOES: Flies until its Y speed levels off (0 or $FFFF) or it is above Y $10; then state 5.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FlyTillLevel117C(uint8_t slot)
{
    uint8_t value;

    resident_y(slot, 0x04, 0xB813, 0xB5F5);
    resident(slot, 0xB816, 0xB801);
    move(slot, 0xB819);
    if (RD8(OBJ->y_hi[slot]) != 0) {
        return;
    }
    if (RD8(OBJ->y_lo[slot]) >= 0x10) {
        if ((RD8(OBJ->work_h[slot]) & 0x01) != 0) {
            return;
        }
        resident(slot, 0xB82F, 0xB722);
        value = RD8(OBJ->vy_hi[slot]);
        if ((uint8_t)(value | RD8(OBJ->vy_lo[slot])) != 0) {
            value = RD8(OBJ->vy_hi[slot]);
            if ((uint8_t)(value & RD8(OBJ->vy_lo[slot])) != 0xFF) {
                return;
            }
        }
    }
    WR8(OBJ->state[slot], 0x05);
    WR8(OBJ->substate[slot], 0);
}

void abi_FlyTillLevel117C(void)
{
    FlyTillLevel117C(cpu.x);
}
