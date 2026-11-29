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
#include "calls_b24.h"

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

static void resident_probe(uint8_t slot, uint8_t y, uint8_t height, uint16_t ret)
{
    WR8(ZP->product.mid, height);
    cpu.x = slot;
    cpu.y = y;
    cpu.a = height;
    abi_nz(height);
    call_routine(ret, 0xAB3A);
}

/*
 * @routine 16CB:315 SwingBack16CB
 * @run 70:B315
 * WHAT IT DOES: Swings by angle OBJ_WORK_E, falling to $E0; reaching Y $B6 the sound is cut and substate 7.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SwingBack16CB(uint8_t slot, uint8_t y)
{
    uint8_t value;

    step_list_y(slot, 0xB36A, true, &y, 0xB320);
    if (RD8(OBJ->y_lo[slot]) >= 0xB6) {
        RMW8(ZP->field8e, old, old | 0x10);
        sound(0xFE, slot, y, 0xB32E);
        sound(0x72, slot, y, 0xB333);
        WR8(OBJ->substate[slot], 0x07);
        WR8(OBJ->y_lo[slot], 0xB6);
        WR8(OBJ->work_d[slot], 0x20);
        return;
    }
    WR8(ZP->temp00, 0x20);
    WR8(ZP->temp01, 0x01);
    value = RD8(OBJ->work_e[slot]);
    velocity_from_angle(value, slot, 0xB351);
    move(slot, 0xB354);
    value = (uint8_t)(RD8(OBJ->work_e[slot]) - 0x02);
    WR8(OBJ->work_e[slot], value);
    if (value != 0xE0) {
        return;
    }
    WR8(OBJ->work_e[slot], 0x40);
    (void)INC8(OBJ->substate[slot]);
}

void abi_SwingBack16CB(void)
{
    SwingBack16CB(cpu.x, cpu.y);
}

/*
 * @routine 16CB:373 SwingForth16CB
 * @run 70:B373
 * WHAT IT DOES: Swings by angle OBJ_WORK_E, rising to $A0; reaching Y $B6 the sound is cut and substate 7.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SwingForth16CB(uint8_t slot, uint8_t y)
{
    uint8_t value;

    step_list_y(slot, 0xB36A, true, &y, 0xB37E);
    if (RD8(OBJ->y_lo[slot]) >= 0xB6) {
        RMW8(ZP->field8e, old, old | 0x10);
        sound(0xFE, slot, y, 0xB38C);
        sound(0x72, slot, y, 0xB391);
        WR8(OBJ->substate[slot], 0x07);
        WR8(OBJ->y_lo[slot], 0xB6);
        WR8(OBJ->work_d[slot], 0x20);
        return;
    }
    WR8(ZP->temp00, 0x20);
    WR8(ZP->temp01, 0x01);
    value = RD8(OBJ->work_e[slot]);
    velocity_from_angle(value, slot, 0xB3AF);
    move(slot, 0xB3B2);
    value = (uint8_t)(RD8(OBJ->work_e[slot]) + 0x02);
    WR8(OBJ->work_e[slot], value);
    if (value != 0xA0) {
        return;
    }
    WR8(OBJ->work_e[slot], 0x40);
    (void)DEC8(OBJ->substate[slot]);
}

void abi_SwingForth16CB(void)
{
    SwingForth16CB(cpu.x, cpu.y);
}

/*
 * @routine 161C:399 PaceUntilHit161C
 * @run 70:BB99
 * WHAT IT DOES: Paces, turning at walls and at the screen's edges; a hard hit on an argument with bit 1 goes on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PaceUntilHit161C(uint8_t slot)
{
    uint8_t index, speed, facing;

    if (RD8(OBJ->hit_taken[slot]) >= 0x05) {
        if ((RD8(OBJ->start_arg[slot]) & 0x02) != 0) {
            WR8(OBJ->work_k[slot], 0x01);
            restart_animation(slot);
            (void)INC8(OBJ->state[slot]);
            return;
        }
    }
    (void)step_list(slot, 0xBBEF, true, 0xBBC1);
    index = RD8(OBJ->facing_left[slot]);
    speed = rd8((uint16_t)(0xBBFE + index));
    WR8(OBJ->vx_hi[slot], speed);
    resident_probe(slot, index, 0x08, 0xBBD1);   /* C: a wall or edge */
    if ((cpu.p & P_C) == 0) {
        if (RD8(OBJ->work_j[slot]) != 0) {
            (void)DEC8(OBJ->work_j[slot]);
            return;
        }
        if (RD8(OBJ->x_hi[slot]) == 0) {
            return;
        }
    }
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[slot], (uint8_t)(facing ^ 0x01));
    WR8(OBJ->work_j[slot], 0x10);
}

void abi_PaceUntilHit161C(void)
{
    PaceUntilHit161C(cpu.x);
}

/*
 * @routine 0EBD:0ED FollowHolder0EBD
 * @run 71:C0ED
 * WHAT IT DOES: Held by the previous slot at an offset by its frame; gone when that slot is empty.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FollowHolder0EBD(uint8_t slot, uint8_t y)
{
    uint8_t value;
    Sum sum;

    if (RD8_IDX((uint16_t)(COL(OBJ->kind) - 1), slot) == 0) {
        ClearObject(slot);
        return;
    }
    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xC0FD);
        y = 11;                                  /* as LoadObjectRecord left it */
    }
    if (RD8(OBJ->hit_taken[slot]) >= 0x05) {
        sound(0x12, slot, y, 0xC109);
    }
    if (RD8_IDX((uint16_t)(COL(OBJ->frame) - 1), slot) != 0x13) {
        WR8(ZP->temp00, 0x16);
        WR8(ZP->temp01, 0x04);
    } else {
        WR8(ZP->temp00, 0x24);
        WR8(ZP->temp01, 0x14);
    }
    value = RD8(ZP->temp00);
    sum = add_bytes(value, RD8_IDX((uint16_t)(COL(OBJ->x_lo) - 1), slot), false);
    WR8(OBJ->x_lo[slot], sum.value);
    sum = add_bytes(0, RD8_IDX((uint16_t)(COL(OBJ->x_hi) - 1), slot), sum.carry);
    WR8(OBJ->x_hi[slot], sum.value);
    value = RD8(ZP->temp01);
    sum = add_bytes(value, RD8_IDX((uint16_t)(COL(OBJ->y_lo) - 1), slot), false);
    WR8(OBJ->y_lo[slot], sum.value);
    sum = add_bytes(0, RD8_IDX((uint16_t)(COL(OBJ->y_hi) - 1), slot), sum.carry);
    WR8(OBJ->y_hi[slot], sum.value);
}

void abi_FollowHolder0EBD(void)
{
    FollowHolder0EBD(cpu.x, cpu.y);
}

/*
 * @routine 0E0C:5D8 LoadShardByArg0E0C
 * @run 70:BDD8
 * WHAT IT DOES: Loads a shard: placed by the start argument (mirrored by facing), then flying at its speeds.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadShardByArg0E0C(uint8_t slot)
{
    uint8_t value, entry;

    load_record(slot, 0xBDDB);
    value = RD8(OBJ->sprite_attr[slot]);
    WR8(OBJ->sprite_attr[slot], (uint8_t)(value | 0x10));
    value = RD8(OBJ->start_arg[slot]);
    WR8(OBJ->frame[slot], (uint8_t)(value + 0x4E));
    entry = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
    value = rd8((uint16_t)(0xBE2F + entry));
    WR8(OBJ->vx_hi[slot], value);
    value = rd8((uint16_t)(0xBE30 + entry));
    WR8(OBJ->vy_hi[slot], value);
    if (RD8(OBJ->facing_left[slot]) != 0) {
        negate_x(slot, 0xBE05);
    }
    move(slot, 0xBE08);
    entry = (uint8_t)(RD8(OBJ->start_arg[slot]) << 2);
    value = rd8((uint16_t)(0xBE4E + entry));
    WR8(OBJ->vx_hi[slot], value);
    value = rd8((uint16_t)(0xBE4D + entry));
    WR8(OBJ->vx_lo[slot], value);
    value = rd8((uint16_t)(0xBE50 + entry));
    WR8(OBJ->vy_hi[slot], value);
    value = rd8((uint16_t)(0xBE4F + entry));
    WR8(OBJ->vy_lo[slot], value);
    if (RD8(OBJ->facing_left[slot]) == 0) {
        return;
    }
    negate_x(slot, 0xBE2E);
}

void abi_LoadShardByArg0E0C(void)
{
    LoadShardByArg0E0C(cpu.x);
}

/*
 * @routine 117E:521 StrikeByFrame117E
 * @run 71:CD21
 * WHAT IT DOES: Lunges on frames $0C-$0D (sound at $0E) with the next slot's OBJ_WORK_C 3; at the list's end 2 and state 4.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StrikeByFrame117E(uint8_t slot, uint8_t y)
{
    uint8_t value, index, speed;
    FrameStep step;

    WR8(OBJ->work_c[slot + 1], 0x03);
    step = step_list_both(slot, 0xCD80, false, &y, 0xCD31);
    if (step == FRAME_LIST_ENDED) {
        WR8(OBJ->work_c[slot + 1], 0x02);
        restart_animation(slot);
        WR8(OBJ->state[slot], 0x04);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->frame[slot]) == 0x0E) {
        sound(0x1A, slot, y, 0xCD41);
    }
    value = (uint8_t)(RD8(OBJ->frame[slot]) - 0x0C);
    if (value >= 0x02) {
        return;
    }
    WR8(ZP->temp00, (uint8_t)(value << 2));
    index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    index = (uint8_t)(index + RD8(ZP->temp00));
    speed = rd8((uint16_t)(0xCD79 + index));
    WR8(OBJ->vx_hi[slot], speed);
    speed = rd8((uint16_t)(0xCD78 + index));
    WR8(OBJ->vx_lo[slot], speed);
    cpu.a = speed;
    abi_nz(speed);
    resident_y(slot, index, 0xCD66, 0xCAE7);
}

void abi_StrikeByFrame117E(void)
{
    StrikeByFrame117E(cpu.x, cpu.y);
}

/*
 * @routine 13FB:30F DecideWhenNearOrHit13FB
 * @run 70:B30F
 * WHAT IT DOES: Hit, or the player near for $18 counts: halves OBJ_WORK_G and goes to state 3, OBJ_WORK_K 1 now and then at the right end.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DecideWhenNearOrHit13FB(uint8_t slot)
{
    RandomResult r;
    uint8_t value;
    Sum sum;

    if (RD8(OBJ->work_l[slot]) == 0) {
        return;
    }
    if (RD8(OBJ->hit_taken[slot]) == 0) {
        if (near_x(slot, 0xB31C).distance >= 0x50) {
            return;
        }
        (void)INC8(OBJ->work_f[slot]);
        if (RD8(OBJ->work_f[slot]) < 0x18) {
            return;
        }
    }
    (void)LSR8(OBJ->work_g[slot]);
    WR8(OBJ->work_k[slot], 0);
    r = random_(0xB334);
    if ((r.value & 0x01) != 0) {
        value = RD8(OBJ->x_lo[slot]);
        sum = add_bytes(value, rd8(ScrollXLo), false);
        WR8(ZP->temp00, sum.value);
        value = RD8(OBJ->x_hi[slot]);
        sum = add_bytes(value, rd8(ScrollXHiScreen), sum.carry);
        if (sum.value == 0x03) {
            if ((RD8(ZP->temp00) & 0x80) != 0) {
                WR8(OBJ->work_k[slot], 0x01);
            }
        }
    }
    restart_animation(slot);
    WR8(OBJ->work_f[slot], 0);
    WR8(OBJ->state[slot], 0x03);
    WR8(OBJ->substate[slot], 0);
}

void abi_DecideWhenNearOrHit13FB(void)
{
    DecideWhenNearOrHit13FB(cpu.x);
}

/*
 * @routine 12DC:6F6 ChargeCountHits12DC
 * @run 70:BEF6
 * WHAT IT DOES: Charges by the facing; at the list's end counts it, state 2, or state 4 substate 6 on the third.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChargeCountHits12DC(uint8_t slot)
{
    uint8_t entry, value;

    if (step_list(slot, 0xBF4E, true, 0xBF01) != FRAME_LIST_ENDED) {
        entry = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
        value = rd8((uint16_t)(0xBF56 + entry));
        WR8(OBJ->vx_hi[slot], value);
        value = rd8((uint16_t)(0xBF55 + entry));
        WR8(OBJ->vx_lo[slot], value);
        resident_y(slot, entry, 0xBF17, 0xBC5C);     /* the move that turns at a wall */
        value = RD8(OBJ->work_d[slot]);
        WR8(OBJ->work_d[slot], (uint8_t)(value + 0x04));
        return;
    }
    WR8(OBJ->invuln_timer[slot], 0x08);
    (void)LSR8(OBJ->work_k[slot]);
    (void)INC8(OBJ->work_p[slot]);
    (void)RD8(OBJ->work_p[slot]);
    WR8(OBJ->state[slot], 0x02);
    if (RD8(OBJ->work_p[slot]) < 0x03) {
        return;
    }
    WR8(OBJ->state[slot], 0x04);
    WR8(OBJ->substate[slot], 0x06);
    WR8(OBJ->work_k[slot], 0x20);
    WR8(OBJ->work_p[slot], 0);
}

void abi_ChargeCountHits12DC(void)
{
    ChargeCountHits12DC(cpu.x);
}

/*
 * @routine 09EC:340 ScatterBit09EC
 * @run 70:BB40
 * WHAT IT DOES: A bit thrown at random from the foot of the screen, one of eight frames, cleared below.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ScatterBit09EC(uint8_t slot)
{
    RandomResult r;
    uint8_t entry, value;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xBB48);
        r = random_(0xBB4B);
        WR8(OBJ->vx_hi[slot], (uint8_t)((r.value & 0x1F) - 0x10));
        move_x(slot, 0xBB56);
        WR8(OBJ->y_hi[slot], 0);
        WR8(OBJ->y_lo[slot], 0xC0);
        r = random_(0xBB61);
        entry = (uint8_t)((r.value & 0x0F) << 2);
        value = rd8((uint16_t)(0xBB9A + entry));
        WR8(OBJ->vx_hi[slot], value);
        value = rd8((uint16_t)(0xBB99 + entry));
        WR8(OBJ->vx_lo[slot], value);
        value = rd8((uint16_t)(0xBB9C + entry));
        WR8(OBJ->vy_hi[slot], value);
        value = rd8((uint16_t)(0xBB9B + entry));
        WR8(OBJ->vy_lo[slot], value);
        r = random_(0xBB81);
        WR8(OBJ->frame[slot], (uint8_t)((r.value & 0x07) + 0x46));
        return;
    }
    jsr_push(0xBB8D);
    (void)ApplyGravityUnlimited(slot);
    jsr_pop();
    move(slot, 0xBB90);
    if (RD8(OBJ->y_hi[slot]) == 0) {
        return;
    }
    ClearObject(slot);
}

void abi_ScatterBit09EC(void)
{
    ScatterBit09EC(cpu.x);
}

/*
 * @routine 101E:618 SpawnerPastStart101E
 * @run 71:CE18
 * WHAT IT DOES: Past the first $C0 of the level, starts kind $45 objects in slots $20-$22 at random intervals.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpawnerPastStart101E(uint8_t slot)
{
    RandomResult r;
    uint8_t value, to = 0x20;
    Sum sum;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record_tail_(slot);
        return;
    }
    if (rd8(ScrollXHiScreen) == 0) {
        if (rd8(ScrollXLo) < 0xC0) {
            return;
        }
    }
    value = RD8(OBJ->work_d[slot]);
    if ((uint8_t)(value | RD8(OBJ->work_e[slot])) != 0) {
        value = RD8(OBJ->work_e[slot]);
        sum = sub_bytes(value, 0x01, true);
        WR8(OBJ->work_e[slot], sum.value);
        value = RD8(OBJ->work_d[slot]);
        sum = sub_bytes(value, 0x00, sum.carry);
        WR8(OBJ->work_d[slot], sum.value);
        return;
    }
    while (RD8(OBJ->kind[to]) != 0) {
        to++;
        if (to >= 0x23) {
            r = random_(0xCE55);
            WR8(OBJ->work_e[slot], (uint8_t)((r.value & 0x3F) + 0x40));
            return;
        }
    }
    start_at_place(0x45, slot, to, 0xCE63);
    r = random_(0xCE66);
    WR8(OBJ->work_e[slot], (uint8_t)(r.value & 0x3F));
    WR8(OBJ->work_d[slot], 0x01);
}

void abi_SpawnerPastStart101E(void)
{
    SpawnerPastStart101E(cpu.x);
}
