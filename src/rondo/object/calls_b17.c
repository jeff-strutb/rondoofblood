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

static void gravity(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyGravity(slot);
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

static void resident_a(uint8_t slot, uint8_t a, uint16_t ret, uint16_t run)
{
    cpu.a = a;
    abi_nz(a);
    resident(slot, ret, run);
}

static void resident_y(uint8_t slot, uint8_t y, uint16_t ret, uint16_t run)
{
    cpu.y = y;
    resident(slot, ret, run);
}

/*
 * @routine 12DC:50A FaceIfThenAttack12DC
 * @run 70:BD0A
 * WHAT IT DOES: Entered with Z set faces the player first; runs $BCDB; with carry clear and the player at least $70 across, state 2; the rest is FaceByBitThenNear12DC's code.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FaceIfThenAttack12DC(uint8_t slot, bool face)
{
    uint8_t side;

    if (face) {
        side = side_bit(slot, 0xBD0F);
        WR8(OBJ->facing_left[slot], side);
    }
    resident(slot, 0xBD17, 0xBCDB);              /* the count: C done */
    if ((cpu.p & P_C) != 0) {
        return;
    }
    if (near_x(slot, 0xBD1C).distance < 0x70) {
        return;
    }
    WR8(OBJ->state[slot], 0x02);
}

void abi_FaceIfThenAttack12DC(void)
{
    FaceIfThenAttack12DC(cpu.x, (cpu.p & P_Z) != 0);
}

/*
 * @routine 101F:007 StartMarkerLeft101F
 * @run 71:D007
 * WHAT IT DOES: Entered with Z clear: starts kind $BB two slots below, $50 to the left.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StartMarkerLeft101F(uint8_t slot, bool there)
{
    uint8_t to, value;
    Sum sum;

    if (there) {
        return;
    }
    to = (uint8_t)(slot - 2);
    clear_slot(to, 0xD010);
    start_at_place(0xBB, slot, to, 0xD015);
    value = RD8(OBJ->x_lo[to]);
    sum = sub_bytes(value, 0x50, true);
    WR8(OBJ->x_lo[to], sum.value);
    value = RD8(OBJ->x_hi[to]);
    sum = sub_bytes(value, 0x00, sum.carry);
    WR8(OBJ->x_hi[to], sum.value);
}

void abi_StartMarkerLeft101F(void)
{
    StartMarkerLeft101F(cpu.x, (cpu.p & P_Z) != 0);
}

/*
 * @routine 161E:6B8 PushWithin161E
 * @run 71:CEB8
 * WHAT IT DOES: Within $14 across and touching: pushes the player along, X by the start argument, Y by the object's speed.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PushWithin161E(uint8_t slot)
{
    uint8_t distance, value, index;

    distance = near_x(slot, 0xCEBB).distance;
    if (distance >= 0x14) {
        return;
    }
    value = rd8((uint16_t)(0xCEEC + distance));
    WR8(ZP->temp09, (uint8_t)(value + 0x12));
    WR8(ZP->temp08, 0x17);
    cpu.y = distance;
    resident_a(slot, 0x17, 0xCECF, 0xAA35);      /* the contact test: C touched */
    if ((cpu.p & P_C) == 0) {
        return;
    }
    value = rd8(zPlayerPush);
    wr8(zPlayerPush, (uint8_t)(value | 0x30));
    index = RD8(OBJ->start_arg[slot]);
    value = rd8((uint16_t)(0xCEEA + index));
    wr8(zPushXHi, value);
    value = RD8(OBJ->vy_hi[slot]);
    wr8(zPushYHi, value);
    value = RD8(OBJ->vy_lo[slot]);
    wr8(zPushYLo, value);
}

void abi_PushWithin161E(void)
{
    PushWithin161E(cpu.x);
}

/*
 * @routine 18DD:1AD TakeFromPool18DD
 * @run 71:C1AD
 * WHAT IT DOES: Takes one marked entry (bit 7) of the 112 at $3F90, 16 random tries and then a search; with none left a count of $40 in OBJ_WORK_E, the raster effect off, state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void TakeFromPool18DD(uint8_t slot)
{
    RandomResult r;
    uint8_t index;

    WR8(ZP->temp00, 0x10);
    do {
        do {
            r = random_(0xC1B4);
            index = (uint8_t)(r.value & 0x7F);
        } while (index >= 0x70);
        if ((rd8((uint16_t)(0x3F90 + index)) & 0x80) != 0) {
            goto take;
        }
    } while (DEC8(ZP->temp00) != 0);
    index = 0;
    do {
        if ((rd8((uint16_t)(0x3F90 + index)) & 0x80) != 0) {
            goto take;
        }
        index++;
    } while (index != 0x70);
    WR8(OBJ->work_e[slot], 0x40);
    wr8(zRasterEffect, 0);
    (void)INC8(OBJ->state[slot]);
    return;
take:
    wr8((uint16_t)(0x3F90 + index), 0);
}

void abi_TakeFromPool18DD(void)
{
    TakeFromPool18DD(cpu.x);
}

/*
 * @routine 101F:166 WakeOnRoute101F
 * @run 71:D166
 * WHAT IT DOES: State 1 waits for the route to be set: then list channel $83, script $87; the wave's phase is cleared otherwise and after.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WakeOnRoute101F(uint8_t slot)
{
    uint8_t state, kind;

    state = RD8(OBJ->state[slot]);
    if (state == 0) {
        load_record_tail_(slot);
        return;
    }
    if (state == 1) {
        if (rd8(zField8C) == 0) {
            return;
        }
        if (rd8(CameraWavePhase) != 0) {
            return;
        }
        kind = RD8(OBJ->kind[slot]);
        WR8(OBJ->kind[slot], (uint8_t)(kind | 0x80));
        (void)INC8(OBJ->state[slot]);
        push8(slot);
        list_channel2(0x83, 0x06, 0xD18D);
        script_at(0x87, 0x05, 0xD194);
        (void)pull8();
    }
    wr8(CameraWavePhase, 0);
}

void abi_WakeOnRoute101F(void)
{
    WakeOnRoute101F(cpu.x);
}

/*
 * @routine 0E0C:4FA ListThenScatter0E0C
 * @run 70:BCFA
 * WHAT IT DOES: At the end of the list at $BD2F starts the pieces, sound $25, and goes on, still and not hit-tested.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenScatter0E0C(uint8_t slot, uint8_t y)
{
    uint8_t attr;

    if (step_list_both(slot, 0xBD2F, true, &y, 0xBD05) != FRAME_LIST_ENDED) {
        return;
    }
    resident(slot, 0xBD0A, 0xBD6E);              /* seven pieces: it leaves the Y the sound keeps */
    sound(0x25, slot, cpu.y, 0xBD0F);
    WR8(OBJ->hitbox_on[slot], 0);
    restart_animation(slot);
    attr = RD8(OBJ->sprite_attr[slot]);
    WR8(OBJ->sprite_attr[slot], (uint8_t)(attr | 0x10));
    WR8(OBJ->work_e[slot], 0x60);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    (void)INC8(OBJ->state[slot]);
}

void abi_ListThenScatter0E0C(void)
{
    ListThenScatter0E0C(cpu.x, cpu.y);
}

/*
 * @routine 12DD:073 OrbitByTrail12DD
 * @run 71:C073
 * WHAT IT DOES: Runs $C0B3, then out at the angle the trail holds at this piece's lag, runs $C0FF; slot $10's OBJ_WORK_M counts the state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void OrbitByTrail12DD(uint8_t slot)
{
    uint8_t index, value;

    resident(slot, 0xC076, 0xC0B3);              /* follow slot $10 */
    index = RD8(OBJ->work_d[slot]);
    index = rd8((uint16_t)(0xC0A9 + index));
    WR8(ZP->temp00, 0);
    value = RD8(OBJ->work_i[slot]);
    WR8(ZP->temp01, value);
    value = rd8((uint16_t)(0xBA41 + index));
    WR8(OBJ->work_e[slot], value);
    velocity_from_angle(value, slot, 0xC08D);
    move(slot, 0xC090);
    WR8(ZP->temp00, 0x08);
    WR8(ZP->temp01, 0xFF);
    resident(slot, 0xC09B, 0xC0FF);
    if (RD8(OBJ->work_m[0x10]) == 0) {
        return;
    }
    WR8(OBJ->work_h[slot], 0x18);
    (void)INC8(OBJ->state[slot]);
}

void abi_OrbitByTrail12DD(void)
{
    OrbitByTrail12DD(cpu.x);
}

/*
 * @routine 161E:07F BoxByPreviousFrame161E
 * @run 71:C87F
 * WHAT IT DOES: Takes the previous slot's place and facing, and its hit box by that slot's frame (from $57).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BoxByPreviousFrame161E(uint8_t slot)
{
    uint8_t value, entry;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record_tail_(slot);
        return;
    }
    copy_back((uint8_t)(slot - 1), slot, 0xC88D);
    value = RD8_IDX((uint16_t)(COL(OBJ->facing_left) - 1), slot);
    WR8(OBJ->facing_left[slot], value);
    value = RD8_IDX((uint16_t)(COL(OBJ->frame) - 1), slot);
    entry = (uint8_t)((uint8_t)(value - 0x57) << 2);
    value = rd8((uint16_t)(0xC8B5 + entry));
    WR8(OBJ->hitbox_dx[slot], value);
    value = rd8((uint16_t)(0xC8B6 + entry));
    WR8(OBJ->hitbox_dy[slot], value);
    value = rd8((uint16_t)(0xC8B7 + entry));
    WR8(OBJ->hitbox_half_w[slot], value);
    value = rd8((uint16_t)(0xC8B8 + entry));
    WR8(OBJ->hitbox_half_h[slot], value);
}

void abi_BoxByPreviousFrame161E(void)
{
    BoxByPreviousFrame161E(cpu.x);
}

/*
 * @routine 0EBB:74C TumbleThenGone0EBB
 * @run 70:B74C
 * WHAT IT DOES: First knocked up with its X speed halved; then $A92E each count until OBJ_WORK_L runs out, and cleared.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void TumbleThenGone0EBB(uint8_t slot)
{
    uint8_t value;
    Sum sum;
    bool carry;

    if (RD8(OBJ->state[slot]) == 0) {
        resident(slot, 0xB754, 0xA92E);
        WR8(OBJ->hitbox_on[slot], 0);
        value = RD8(OBJ->vy_lo[slot]);
        sum = add_bytes(value, 0x00, false);
        WR8(OBJ->vy_lo[slot], sum.value);
        value = RD8(OBJ->vy_hi[slot]);
        sum = add_bytes(value, 0x03, sum.carry);
        WR8(OBJ->vy_hi[slot], sum.value);
        carry = (RD8(OBJ->vx_hi[slot]) & 0x80) != 0;  /* halves the X speed, keeping its sign */
        carry = ROR8(OBJ->vx_hi[slot], carry);
        (void)ROR8(OBJ->vx_lo[slot], carry);
        WR8(OBJ->work_l[slot], 0x18);
        return;
    }
    if (DEC8(OBJ->work_l[slot]) == 0) {
        ClearObject(slot);
        return;
    }
    cpu.x = slot;
    run_routine(0xA92E);
}

void abi_TumbleThenGone0EBB(void)
{
    TumbleThenGone0EBB(cpu.x);
}

/*
 * @routine 117F:584 ChargeList117F
 * @run 71:D584
 * WHAT IT DOES: Runs the list at $D5BD; on each new frame moves at the facing's speed (sounds at step 9); at its end substate 2.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChargeList117F(uint8_t slot, uint8_t y)
{
    uint8_t index, speed;
    FrameStep step = step_list_both(slot, 0xD5BD, true, &y, 0xD58F);

    if (step == FRAME_LIST_ENDED) {
        WR8(OBJ->work_d[slot], 0x40);
        WR8(OBJ->substate[slot], 0x02);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->anim_step[slot]) == 0x09) {
        sound(0xE0, slot, y, 0xD59F);
        sound(0x07, slot, y, 0xD5A4);
    }
    index = RD8(OBJ->facing_left[slot]);
    speed = rd8((uint16_t)(0xD5BB + index));
    WR8(OBJ->vx_hi[slot], speed);
    cpu.x = slot;                               /* the resident probe takes the registers */
    cpu.y = index;
    cpu.a = speed;
    abi_nz(speed);
    run_routine(0xD46F);
}

void abi_ChargeList117F(void)
{
    ChargeList117F(cpu.x, cpu.y);
}

/*
 * @routine 12DE:458 StrikeList12DE
 * @run 71:CC58
 * WHAT IT DOES: Runs the list at $CC8F, sound $1A at step 4; at its end, or at frame $75 with slot $11 free to, state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StrikeList12DE(uint8_t slot, uint8_t y)
{
    FrameStep step = step_list_both(slot, 0xCC8F, true, &y, 0xCC63);

    if (step != FRAME_LIST_ENDED) {
        if (step != FRAME_CHANGED) {
            return;
        }
        if (RD8(OBJ->anim_step[slot]) == 0x04) {
            sound(0x1A, slot, y, 0xCC73);
            return;
        }
        if (RD8(OBJ->frame[slot]) != 0x75) {
            return;
        }
        if (RD8(OBJ->work_d[0x11]) != 0) {
            return;
        }
    }
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x03);
    WR8(OBJ->substate[slot], 0);
}

void abi_StrikeList12DE(void)
{
    StrikeList12DE(cpu.x, cpu.y);
}

/*
 * @routine 16CC:0CA RiseListSlowing16CC
 * @run 70:B8CA
 * WHAT IT DOES: Moves along Y taking $10 off the speed; when it turns negative: sound $8F, a wait of $40, state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RiseListSlowing16CC(uint8_t slot, uint8_t y)
{
    uint8_t value;
    Sum sum;

    resident_y(slot, y, 0xB8CD, 0xB912);
    y = cpu.y;
    step_list_y(slot, 0xB901, true, &y, 0xB8D8);
    move_y(slot, 0xB8DB);
    if (RD8(OBJ->y_hi[slot]) != 0) {
        return;
    }
    value = RD8(OBJ->vy_lo[slot]);
    sum = sub_bytes(value, 0x10, true);
    WR8(OBJ->vy_lo[slot], sum.value);
    value = RD8(OBJ->vy_hi[slot]);
    sum = sub_bytes(value, 0x00, sum.carry);
    WR8(OBJ->vy_hi[slot], sum.value);
    if (sum.carry) {
        return;
    }
    sound(0x8F, slot, y, 0xB8F8);
    WR8(OBJ->work_d[slot], 0x40);
    (void)INC8(OBJ->state[slot]);
}

void abi_RiseListSlowing16CC(void)
{
    RiseListSlowing16CC(cpu.x, cpu.y);
}

/*
 * @routine 18DB:3B1 SpitByStep18DB
 * @run 70:B3B1
 * WHAT IT DOES: At animation step 7 starts kind $27 in slot $33; at step 8 sound $26 and kind $28 in slots $30-$32.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpitByStep18DB(uint8_t slot, uint8_t y)
{
    uint8_t step, object, facing;

    step = RD8(OBJ->anim_step[slot]);
    if (step == 0x07) {
        clear_slot(0x33, 0xB3DC);
        start_at_place(0x27, slot, 0x33, 0xB3E1);
        facing = RD8(OBJ->facing_left[slot]);
        WR8(OBJ->facing_left[0x33], facing);
        return;
    }
    if (step != 0x08) {
        return;
    }
    sound(0x26, slot, y, 0xB3C1);
    object = 0x30;
    do {
        clear_slot(object, 0xB3C6);
        start_at_place(0x28, slot, object, 0xB3CB);
        facing = RD8(OBJ->facing_left[slot]);
        WR8(OBJ->facing_left[object], facing);
        object++;
    } while (object < 0x33);
}

void abi_SpitByStep18DB(void)
{
    SpitByStep18DB(cpu.x, cpu.y);
}

/*
 * @routine 088C:070 LoadSpeedThenFall088C
 * @run 70:B870
 * WHAT IT DOES: First loads with the speeds OBJ_WORK_D picks; then animates, falling without limit.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadSpeedThenFall088C(uint8_t slot)
{
    uint8_t entry, speed;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xB878);
        entry = (uint8_t)(RD8(OBJ->work_d[slot]) << 2);
        speed = rd8((uint16_t)(0xB8A9 + entry));
        WR8(OBJ->vx_hi[slot], speed);
        speed = rd8((uint16_t)(0xB8A8 + entry));
        WR8(OBJ->vx_lo[slot], speed);
        speed = rd8((uint16_t)(0xB8AB + entry));
        WR8(OBJ->vy_hi[slot], speed);
        speed = rd8((uint16_t)(0xB8AA + entry));
        WR8(OBJ->vy_lo[slot], speed);
        return;
    }
    (void)step_list(slot, 0xB8E8, false, 0xB8A2);
    jsr_push(0xB8A5);
    (void)ApplyGravityUnlimited(slot);
    jsr_pop();
    (void)ApplyVelocity(slot);
}

void abi_LoadSpeedThenFall088C(void)
{
    LoadSpeedThenFall088C(cpu.x);
}

/*
 * @routine 0E0C:689 BounceOnFloor0E0C
 * @run 70:BE89
 * WHAT IT DOES: Every other frame falls; on the floor at Y $B9 bounces three times, then the state goes on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BounceOnFloor0E0C(uint8_t slot)
{
    uint8_t entry, speed, bounces;

    resident(slot, 0xBE8C, 0xBEC1);              /* the spawn at random */
    if ((rd8(zWaveCounter) & 0x01) != 0) {
        return;
    }
    gravity(slot, 0xBE95);
    move(slot, 0xBE98);
    if (RD8(OBJ->y_lo[slot]) < 0xB9) {
        return;
    }
    WR8(OBJ->y_lo[slot], 0xB9);
    bounces = RD8(OBJ->work_d[slot]);
    if (bounces >= 0x03) {
        (void)INC8(OBJ->state[slot]);
        return;
    }
    entry = (uint8_t)(bounces << 1);
    speed = rd8((uint16_t)(0xBEE7 + entry));
    WR8(OBJ->vy_hi[slot], speed);
    speed = rd8((uint16_t)(0xBEE6 + entry));
    WR8(OBJ->vy_lo[slot], speed);
    (void)INC8(OBJ->work_d[slot]);
}

void abi_BounceOnFloor0E0C(void)
{
    BounceOnFloor0E0C(cpu.x);
}

/*
 * @routine 0F6C:53E ChooseNextAct0F6C
 * @run 70:BD3E
 * WHAT IT DOES: Runs the overlay's checks and list; at the list's end goes to $BC84; on marked animation steps runs $C377.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChooseNextAct0F6C(uint8_t slot)
{
    uint8_t step;

    resident(slot, 0xBD41, 0xBEF7);              /* C: taken */
    if ((cpu.p & P_C) != 0) {
        return;
    }
    resident(slot, 0xBD47, 0xBD80);
    if ((cpu.p & P_C) != 0) {
        return;
    }
    resident(slot, 0xBD4D, 0xC365);              /* the list: Z ended, C a new frame */
    if ((cpu.p & P_Z) != 0) {
        cpu.x = slot;
        run_routine(0xBC84);
        return;
    }
    if ((cpu.p & P_C) == 0) {
        return;
    }
    step = RD8(OBJ->anim_step[slot]);
    if (rd8((uint16_t)(0xBD60 + step)) == 0) {
        return;
    }
    resident_y(slot, step, 0xBD5C, 0xC377);
}

void abi_ChooseNextAct0F6C(void)
{
    ChooseNextAct0F6C(cpu.x);
}
