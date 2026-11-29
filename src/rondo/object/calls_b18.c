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
#include "calls_b18.h"

static void restart_animation(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
}

/* LDA, ASL, TAY: a word index from an object column. */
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

/*
 * @routine 18DB:260 StopMusicOnStep18DB
 * @run 70:B260
 * WHAT IT DOES: At slot $18's animation step 7: list channel $81, the sound stopped, the CD track again, state on; before it, attribute $10.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StopMusicOnStep18DB(uint8_t slot, uint8_t y)
{
    uint8_t step, old;

    step = RD8(OBJ->anim_step[0x18]);
    if (step == 0) {
        return;
    }
    if (step != 0x07) {
        WR8(OBJ->sprite_attr[slot], 0x10);
        return;
    }
    WR8(OBJ->frame[slot], 0);
    push8(slot);
    list_channel2(0x81, 0x05, 0xB27A);          /* X stays 5 for the sound and the CD */
    RMW8(ZP->field8e, old, old | 0x10);
    sound(0xFE, 0x05, y, 0xB281);
    RMW8(ZP->field8e, old, old & 0xF7);
    RMW8(ZP->field8e, old, old & 0xEF);
    jsr_push(0xB288);
    (void)CdPlayAgain(0x05, y);
    jsr_pop();
    (void)pull8();
    old = RD8(ZP->field8e);
    WR8(ZP->field8e, (uint8_t)(old | 0x04));
    (void)INC8(OBJ->state[slot]);
    WR8(OBJ->substate[slot], 0);
}

void abi_StopMusicOnStep18DB(void)
{
    StopMusicOnStep18DB(cpu.x, cpu.y);
}

/*
 * @routine 0EBD:635 ArcAndSpin0EBD
 * @run 71:C635
 * WHAT IT DOES: Moves out at angle OBJ_WORK_P, which turns by $60/256 each count; at $F0 cleared.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ArcAndSpin0EBD(uint8_t slot)
{
    uint8_t value;
    Sum sum;

    (void)step_list(slot, 0xC52D, true, 0xC640);
    WR8(ZP->temp00, 0x80);
    WR8(ZP->temp01, 0x01);
    value = RD8(OBJ->work_p[slot]);
    velocity_from_angle(value, slot, 0xC64E);
    value = RD8(OBJ->work_o[slot]);
    sum = add_bytes(value, 0x60, false);
    WR8(OBJ->work_o[slot], sum.value);
    value = RD8(OBJ->work_p[slot]);
    sum = add_bytes(value, 0x00, sum.carry);
    WR8(OBJ->work_p[slot], sum.value);
    if (sum.value >= 0xF0) {
        ClearObject(slot);
        return;
    }
    move_x(slot, 0xC669);
    move_y(slot, 0xC66C);
}

void abi_ArcAndSpin0EBD(void)
{
    ArcAndSpin0EBD(cpu.x);
}

/*
 * @routine 117D:4AD KnockedLoose117D
 * @run 71:C4AD
 * WHAT IT DOES: Hit outside state 5: not hit-tested, the previous slot cleared, knocked upward, state 5.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void KnockedLoose117D(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) == 0x05) {
        return;
    }
    if ((RD8(OBJ->hit_status[slot]) & 0x80) == 0) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0);
    clear_slot((uint8_t)(slot - 1), 0xC4C4);
    restart_animation(slot);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0xFE);
    WR8(OBJ->vy_lo[slot], 0x40);
    WR8(OBJ->work_d[slot], 0x40);
    WR8(OBJ->state[slot], 0x05);
}

void abi_KnockedLoose117D(void)
{
    KnockedLoose117D(cpu.x);
}

/*
 * @routine 117E:0CF AccelerateToSpeed117E
 * @run 71:C8CF
 * WHAT IT DOES: Animates and moves, adding to the X speed until it reaches the target for OBJ_WORK_D; then the state goes on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AccelerateToSpeed117E(uint8_t slot)
{
    uint8_t entry, value;
    Sum sum;

    (void)step_list(slot, 0xC8BE, false, 0xC8DA);
    move(slot, 0xC8DD);
    entry = (uint8_t)(RD8(OBJ->work_d[slot]) << 2);
    value = RD8(OBJ->vx_lo[slot]);
    sum = add_bytes(value, rd8((uint16_t)(0xC907 + entry)), false);
    WR8(OBJ->vx_lo[slot], sum.value);
    value = RD8(OBJ->vx_hi[slot]);
    sum = add_bytes(value, rd8((uint16_t)(0xC908 + entry)), sum.carry);
    WR8(OBJ->vx_hi[slot], sum.value);
    if (sum.value != rd8((uint16_t)(0xC90A + entry))) {
        return;
    }
    value = RD8(OBJ->vx_lo[slot]);
    if (value != rd8((uint16_t)(0xC909 + entry))) {
        return;
    }
    (void)INC8(OBJ->state[slot]);
}

void abi_AccelerateToSpeed117E(void)
{
    AccelerateToSpeed117E(cpu.x);
}

/*
 * @routine 117F:500 ChargeUntilListEnds117F
 * @run 71:D500
 * WHAT IT DOES: Runs the list at $D538, moving at the facing's speed on each new frame (sounds at step 8); at its end substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChargeUntilListEnds117F(uint8_t slot, uint8_t y)
{
    uint8_t index, speed;
    FrameStep step = step_list_both(slot, 0xD538, true, &y, 0xD50B);

    if (step == FRAME_LIST_ENDED) {
        WR8(OBJ->work_d[slot], 0x40);
        (void)INC8(OBJ->substate[slot]);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->anim_step[slot]) == 0x08) {
        sound(0xE0, slot, y, 0xD51E);
        sound(0x1A, slot, y, 0xD523);
    }
    index = RD8(OBJ->facing_left[slot]);
    speed = rd8((uint16_t)(0xD551 + index));
    WR8(OBJ->vx_hi[slot], speed);
    cpu.x = slot;                               /* the resident probe takes the registers */
    cpu.y = index;
    cpu.a = speed;
    abi_nz(speed);
    run_routine(0xD46F);
}

void abi_ChargeUntilListEnds117F(void)
{
    ChargeUntilListEnds117F(cpu.x, cpu.y);
}

/*
 * @routine 12DE:122 TurnQuarterAlt12DE
 * @run 71:C922
 * WHAT IT DOES: TurnQuarter12DE with OBJ_WORK_G as the speed's low byte (zTemp00): the entry five bytes before it.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void TurnQuarterAlt12DE(uint8_t slot)
{
    uint8_t value = RD8(OBJ->work_g[slot]);

    WR8(ZP->temp00, value);
    TurnQuarter12DE(slot);
}

void abi_TurnQuarterAlt12DE(void)
{
    TurnQuarterAlt12DE(cpu.x);
}

/*
 * @routine 161B:2A1 BobAndCount161B
 * @run 70:B2A1
 * WHAT IT DOES: Bobs by the cosine of OBJ_WORK_D; after OBJ_WORK_E counts the state goes back.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BobAndCount161B(uint8_t slot)
{
    uint8_t value;

    (void)step_list(slot, 0xB2D9, true, 0xB2AC);
    WR8(ZP->temp00, 0x00);
    WR8(ZP->temp01, 0x01);
    value = RD8(OBJ->work_d[slot]);
    jsr_push(0xB2BA);
    (void)ScaleByCosine(value);
    jsr_pop();
    value = rd8(zProduct2);
    WR8(OBJ->vy_hi[slot], value);
    value = rd8(zProduct1);
    WR8(OBJ->vy_lo[slot], value);
    move_y(slot, 0xB2C7);
    value = RD8(OBJ->work_d[slot]);
    WR8(OBJ->work_d[slot], (uint8_t)(value + 0x02));
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    (void)DEC8(OBJ->state[slot]);
}

void abi_BobAndCount161B(void)
{
    BobAndCount161B(cpu.x);
}

/*
 * @routine 072C:6C4 LaunchByPattern072C
 * @run 70:BEC4
 * WHAT IT DOES: Animates, hit-tested, moving at the speeds the pattern for OBJ_WORK_D picks, then $BE56.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LaunchByPattern072C(uint8_t slot)
{
    uint8_t index, value;

    (void)step_list(slot, 0xBEFD, true, 0xBECF);
    WR8(OBJ->hitbox_on[slot], 0x02);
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
    move(slot, 0xBEF9);
    resident_y(slot, index, 0xBEFC, 0xBE56);
}

void abi_LaunchByPattern072C(void)
{
    LaunchByPattern072C(cpu.x);
}

/*
 * @routine 0EBE:1AE LoadAtTopOrFace0EBE
 * @run 71:C9AE
 * WHAT IT DOES: Loads; with no start argument placed at one of four spots along the top, cleared if $C9EF says so, else facing the player.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadAtTopOrFace0EBE(uint8_t slot)
{
    RandomResult r;
    uint8_t entry, value;

    load_record(slot, 0xC9B1);
    WR8(OBJ->work_d[slot], 0x50);
    if (RD8(OBJ->start_arg[slot]) != 0) {
        return;
    }
    r = random_(0xC9BE);
    entry = (uint8_t)((r.value & 0x03) << 1);
    value = rd8((uint16_t)(0xC9E8 + entry));
    WR8(OBJ->x_hi[slot], value);
    value = rd8((uint16_t)(0xC9E7 + entry));
    WR8(OBJ->x_lo[slot], value);
    WR8(OBJ->y_hi[slot], 0);
    WR8(OBJ->y_lo[slot], 0x02);
    resident_y(slot, entry, 0xC9D9, 0xC9EF);     /* C: off the map */
    if ((cpu.p & P_C) != 0) {
        ClearObject(slot);
        return;
    }
    value = side_bit(slot, 0xC9E1);
    WR8(OBJ->facing_left[slot], value);
}

void abi_LoadAtTopOrFace0EBE(void)
{
    LoadAtTopOrFace0EBE(cpu.x);
}

/*
 * @routine 0EBE:611 TossThenBecome9B0EBE
 * @run 71:CE11
 * WHAT IT DOES: Loads moving away from or toward the player; falls animated for OBJ_WORK_E counts and then becomes kind $9B.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void TossThenBecome9B0EBE(uint8_t slot)
{
    SideResult side;
    uint8_t y;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xCE19);
        jsr_push(0xCE1C);
        side = SideOfPlayer(slot);
        jsr_pop();
        if ((side.sides & 0x01) != 0) {
            jsr_push(0xCE23);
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
    (void)step_list_at(slot, RD8(OBJ->work_d[slot]), 0xCE4A, &y, 0xCE44);
    jsr_push(0xCE47);
    (void)ApplyGravityUnlimited(slot);
    jsr_pop();
    (void)ApplyVelocity(slot);
}

void abi_TossThenBecome9B0EBE(void)
{
    TossThenBecome9B0EBE(cpu.x);
}

/*
 * @routine 117B:4DC DoorByHit117B
 * @run 70:B4DC
 * WHAT IT DOES: A flagged door: a weak hit while it is open takes the route; start arguments other than 0 and 2 set zField82 to 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DoorByHit117B(uint8_t slot)
{
    uint8_t value;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xB4E4);
        WR8(OBJ->hitbox_half_w[slot], 0x0C);
        return;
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
    value = RD8(OBJ->start_arg[slot]);
    if (value != 0) {
        if (value != 0x02) {
            WR8(ZP->field82, 0x03);
        }
    }
    WR8(ZP->field8c, 0x80);
    WR8(ZP->sub_step, 0x03);
}

void abi_DoorByHit117B(void)
{
    DoorByHit117B(cpu.x);
}

/*
 * @routine 117D:5FF NextSubstateByHeight117D
 * @run 71:C5FF
 * WHAT IT DOES: Far above or below: state 3 (every fourth time substate 3); near: the next substate from the list for the start argument.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void NextSubstateByHeight117D(uint8_t slot)
{
    PlayerDistance d;
    uint8_t value, index;

    jsr_push(0xC602);
    d = DistanceYToPlayer(slot);
    jsr_pop();
    if (d.distance >= 0x18) {
        (void)INC8(OBJ->work_i[slot]);
        if ((RD8(OBJ->work_i[slot]) & 0x03) == 0) {
            WR8(OBJ->substate[slot], 0x03);
            return;
        }
        WR8(OBJ->state[slot], 0x03);
        return;
    }
    value = (uint8_t)(RD8(OBJ->start_arg[slot]) << 4);
    WR8(ZP->temp00, value);
    index = (uint8_t)(RD8(OBJ->work_i[slot]) & 0x0F);
    index = (uint8_t)(index + RD8(ZP->temp00));
    value = rd8((uint16_t)(0xC638 + index));
    WR8(OBJ->substate[slot], value);
    (void)INC8(OBJ->work_i[slot]);
}

void abi_NextSubstateByHeight117D(void)
{
    NextSubstateByHeight117D(cpu.x);
}
