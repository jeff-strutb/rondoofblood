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

/* JSR LoadObjectRecord's vector. */
static void load_record(uint8_t slot, uint16_t ret)
{
    uint8_t nz;
    bool carry;

    jsr_push(ret);
    (void)LoadObjectRecord(slot, &nz, &carry);
    jsr_pop();
}

/* LDA #command and JSR SoundCommand's vector. */
static void sound(uint8_t command, uint8_t x, uint8_t y, uint16_t ret)
{
    jsr_push(ret);
    (void)SoundCommand(command, x, y);
    jsr_pop();
}

/* The frame list's address into zTemp11 then zTemp10 (or the other way round), and JSR StepObjectFrames. */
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

static void restart_animation(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
}

/* LDA #kind and JSR StartObjectAtPlace: the object at X's place, in slot Y. */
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

/* JSR FindFreeSlotFrom30's vector: true when a slot was found, in Y. */
static void move(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocity(slot);
    jsr_pop();
}
/* LDA #list, LDX #slot, JSR StartListChannelKind2. */
static void list_channel2(uint8_t number, uint8_t at_slot, uint16_t ret)
{
    jsr_push(ret);
    (void)StartListChannelKind2(number, at_slot);
    jsr_pop();
}

static void record_event(uint8_t slot, uint16_t ret)
{
    uint8_t stored, event, byte;

    jsr_push(ret);
    (void)RecordObjectEvent(slot, &stored, &event, &byte);
    jsr_pop();
}

static void velocity_from_angle(uint8_t angle, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)SetVelocityFromAngle(angle, slot);
    jsr_pop();
}

static void clear_slot(uint8_t object, uint16_t ret)
{
    jsr_push(ret);
    ClearObjectInY(object);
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

static RandomResult random_(uint16_t ret)
{
    RandomResult r;

    jsr_push(ret);
    r = NextRandom();
    jsr_pop();
    return r;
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

static uint8_t side_bit(uint8_t slot, uint16_t ret)
{
    SideResult side;

    jsr_push(ret);
    side = SideOfPlayer(slot);
    jsr_pop();
    return (uint8_t)(side.sides & 0x01);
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

static void script_at(uint8_t number, uint8_t at_slot, uint16_t ret)
{
    jsr_push(ret);
    (void)StartScriptSlotKind1(number, at_slot);
    jsr_pop();
}

/*
 * @routine 12DD:3E4 LoadWithArmsAndScript12DD
 * @run 71:C3E4
 * WHAT IT DOES: Loads with kind $32 and $33 objects in slots $11 and $12, list channel $83 and script $8F (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadWithArmsAndScript12DD(uint8_t slot)
{
    load_record(slot, 0xC3E7);
    WR8(OBJ->y_lo[slot], 0xA4);
    clear_slot(0x11, 0xC3F1);
    start_at_place(0x32, slot, 0x11, 0xC3F6);
    clear_slot(0x12, 0xC3FA);
    start_at_place(0x33, slot, 0x12, 0xC3FF);
    push8(slot);
    list_channel2(0x83, 0x05, 0xC407);
    script_at(0x8F, 0x04, 0xC40E);
    (void)pull8();
    WR8(OBJ->work_f[slot], 0x30);
}

void abi_LoadWithArmsAndScript12DD(void)
{
    LoadWithArmsAndScript12DD(cpu.x);
}

/*
 * @routine 0B4C:273 SpitThenLeapByFacing0B4C
 * @run 70:BA73
 * WHAT IT DOES: Spits ($BABD) playing the facing's list while OBJ_WORK_E counts, then leaps (secret stage 06's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpitThenLeapByFacing0B4C(uint8_t slot, uint8_t y)
{
    uint8_t index, value;

    cpu.x = slot;
    cpu.y = y;
    call_routine(0xBA76, 0xBABD);                /* the resident spawn with its sound */
    (void)step_list_at(slot, RD8(OBJ->facing_left[slot]), 0xBAA5, &index, 0xBA88);
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    index = RD8(OBJ->facing_left[slot]);
    value = rd8((uint16_t)(0xBABB + index));
    WR8(OBJ->vx_hi[slot], value);
    WR8(OBJ->vy_hi[slot], 0xF9);
    restart_animation(slot);
    (void)INC8(OBJ->substate[slot]);
}

void abi_SpitThenLeapByFacing0B4C(void)
{
    SpitThenLeapByFacing0B4C(cpu.x, cpu.y);
}

/*
 * @routine 101C:23E LoadSoundThenListClear101C
 * @run 70:BA3E
 * WHAT IT DOES: Appears with sound $13 rising; plays the list at $BA70 and is cleared when it ends (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadSoundThenListClear101C(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xBA46);
        sound(0x13, slot, 11, 0xBA4B);          /* Y as LoadObjectRecord left it */
        restart_animation(slot);
        WR8(OBJ->vy_hi[slot], 0xFD);
        WR8(OBJ->vy_lo[slot], 0x00);
        return;
    }
    move_y(slot, 0xBA5F);
    if (step_list(slot, 0xBA70, true, 0xBA6A) != FRAME_LIST_ENDED) {
        return;
    }
    ClearObject(slot);
}

void abi_LoadSoundThenListClear101C(void)
{
    LoadSoundThenListClear101C(cpu.x);
}

/*
 * @routine 13FB:4A7 FireTwiceAtStep13_13FB
 * @run 70:B4A7
 * WHAT IT DOES: At animation step $13: at timer $30 a kind $40 object in slot $12, at $10 a kind $3F in slot $11, each with sound $46 (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FireTwiceAtStep13_13FB(uint8_t slot, uint8_t y)
{
    uint8_t timer;

    if (RD8(OBJ->anim_step[slot]) != 0x13) {
        return;
    }
    timer = RD8(OBJ->anim_timer[slot]);
    if (timer == 0x10) {
        sound(0x46, slot, y, 0xB4CE);
        clear_slot(0x11, 0xB4D3);
        start_at_place(0x3F, slot, 0x11, 0xB4D8);
        return;
    }
    if (timer != 0x30) {
        return;
    }
    sound(0x46, slot, y, 0xB4BE);
    clear_slot(0x12, 0xB4C3);
    start_at_place(0x40, slot, 0x12, 0xB4C8);
}

void abi_FireTwiceAtStep13_13FB(void)
{
    FireTwiceAtStep13_13FB(cpu.x, cpu.y);
}

/*
 * @routine 161D:2A3 ListThenThreeShots161D
 * @run 71:C2A3
 * WHAT IT DOES: Plays the list at $C238; then kind $4C shots in slots $12 to $14 with sound $2E each, state 2 (Stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenThreeShots161D(uint8_t slot)
{
    uint8_t object = 0x12, facing;

    if (step_list(slot, 0xC238, true, 0xC2AE) != FRAME_LIST_ENDED) {
        return;
    }
    do {
        clear_slot(object, 0xC2B5);
        start_at_place(0x4C, slot, object, 0xC2BA);
        facing = RD8(OBJ->facing_left[slot]);
        WR8(OBJ->facing_left[object], facing);
        push8(object);
        sound(0x2E, slot, object, 0xC2C6);
        object = pull8();
        object++;
    } while (object < 0x15);
    WR8(OBJ->state[slot], 0x02);
    WR8(OBJ->substate[slot], 0);
}

void abi_ListThenThreeShots161D(void)
{
    ListThenThreeShots161D(cpu.x);
}

/*
 * @routine 16CB:1C2 SpitDebrisEvery8_16CB
 * @run 70:B1C2
 * WHAT IT DOES: Every eighth count of OBJ_WORK_J throws a kind $9C object at random speeds with sound $13 (secret stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpitDebrisEvery8_16CB(uint8_t slot)
{
    RandomResult r;
    uint8_t to;

    if ((RD8(OBJ->work_j[slot]) & 0x07) != 0) {
        return;
    }
    if (!find_free_30(&to, 0xB1CC)) {
        return;
    }
    start_at_place(0x9C, slot, to, 0xB1D3);
    r = random_(0xB1D7);                         /* SXY: the new object in X until the second one */
    WR8(OBJ->vx_hi[to], (uint8_t)((r.value & 0x1F) - 0x10));
    r = random_(0xB1E2);
    WR8(OBJ->vy_hi[to], (uint8_t)((r.value & 0x1F) - 0x20));
    move(to, 0xB1ED);
    sound(0x13, slot, to, 0xB1F3);
}

void abi_SpitDebrisEvery8_16CB(void)
{
    SpitDebrisEvery8_16CB(cpu.x);
}

/*
 * @routine 117B:199 PaceBackAndForth117B
 * @run 70:B199
 * WHAT IT DOES: Moves along X counting the word OBJ_WORK_H-G; at zero turns (OBJ_WORK_F) and reloads the count by start argument (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PaceBackAndForth117B(uint8_t slot)
{
    uint8_t value, entry;
    Sum sum;

    move_x(slot, 0xB19C);
    value = RD8(OBJ->work_h[slot]);
    sum = sub_bytes(value, 0x01, true);
    WR8(OBJ->work_h[slot], sum.value);
    value = RD8(OBJ->work_g[slot]);
    sum = sub_bytes(value, 0x00, sum.carry);
    WR8(OBJ->work_g[slot], sum.value);
    if ((uint8_t)(sum.value | RD8(OBJ->work_h[slot])) != 0) {
        return;
    }
    value = RD8(OBJ->work_f[slot]);
    WR8(OBJ->work_f[slot], (uint8_t)(value ^ 0x01));
    entry = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
    value = rd8((uint16_t)(0xB122 + entry));
    WR8(OBJ->work_h[slot], value);
    value = rd8((uint16_t)(0xB123 + entry));
    WR8(OBJ->work_g[slot], value);
}

void abi_PaceBackAndForth117B(void)
{
    PaceBackAndForth117B(cpu.x);
}

/*
 * @routine 12DA:740 ArenaStartOnScreen3_12DA
 * @run 70:AF40
 * WHAT IT DOES: From screen 3, holds the player until slot $50 reaches state 3; then tile script 6, the event recorded, state on (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ArenaStartOnScreen3_12DA(uint8_t slot)
{
    if (rd8(ScrollXHiScreen) < 0x03) {
        return;
    }
    WR8(OBJ->work_e[0], 0x03);
    wr8(PlayerStartPose, 0x02);
    WR8(OBJ->work_f[0], 0);
    WR8(ZP->temp08, 0x10);
    WR8(ZP->temp09, 0x26);
    cpu.x = slot;                               /* the resident contact test takes the registers */
    cpu.a = 0x26;
    abi_nz(cpu.a);
    call_routine(0xAF5F, 0xAA35);
    if (RD8(OBJ->state[0x50]) < 0x03) {
        return;
    }
    jsr_push(0xAF6C);
    (void)DrawTileScript(0x06, 0);
    jsr_pop();
    record_event(slot, 0xAF6F);
    (void)INC8(OBJ->state[slot]);
}

void abi_ArenaStartOnScreen3_12DA(void)
{
    ArenaStartOnScreen3_12DA(cpu.x);
}

/*
 * @routine 12DE:127 TurnQuarter12DE
 * @run 71:C927
 * WHAT IT DOES: Moves at angle OBJ_WORK_D turning toward the half-turn OBJ_WORK_I names; there, the state on (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void TurnQuarter12DE(uint8_t slot)
{
    TurnAngleResult turned;
    uint8_t value, quarter, angle;

    value = RD8(OBJ->work_f[slot]);
    WR8(ZP->temp01, value);
    value = RD8(OBJ->work_d[slot]);
    velocity_from_angle(value, slot, 0xC932);
    move(slot, 0xC935);
    quarter = (uint8_t)((RD8(OBJ->work_i[slot]) ^ 0x01) << 7);   /* two RORs and AND #$80: bit 0 */
    push8(quarter);
    WR8(ZP->temp02, quarter);
    WR8(ZP->temp00, 0x01);
    value = RD8(OBJ->work_d[slot]);
    WR8(ZP->temp01, value);
    jsr_push(0xC94D);
    turned = TurnAngleToward();
    jsr_pop();
    angle = turned.equal ? turned.angle : turned.last.value;
    WR8(OBJ->work_d[slot], angle);
    quarter = pull8();
    if (quarter != RD8(OBJ->work_d[slot])) {
        return;
    }
    (void)INC8(OBJ->state[slot]);
}

void abi_TurnQuarter12DE(void)
{
    TurnQuarter12DE(cpu.x);
}

/*
 * @routine 117E:3E6 ListStrikeThenState4_117E
 * @run 71:CBE6
 * WHAT IT DOES: Plays the list at $CC1C, lunging at frame 7 with sound $1F; when it ends, state 4 (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListStrikeThenState4_117E(uint8_t slot, uint8_t y)
{
    uint8_t index, speed;
    FrameStep step = step_list_both(slot, 0xCC1C, false, &y, 0xCBF1);

    if (step == FRAME_LIST_ENDED) {
        restart_animation(slot);
        WR8(OBJ->state[slot], 0x04);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->frame[slot]) != 0x07) {
        return;
    }
    sound(0x1F, slot, y, 0xCC01);
    index = RD8(OBJ->facing_left[slot]);
    speed = rd8((uint16_t)(0xCC1A + index));
    WR8(OBJ->vx_hi[slot], speed);
    cpu.x = slot;
    cpu.y = index;                               /* the resident probe sees it */
    call_routine(0xCC0D, 0xCAE7);
}

void abi_ListStrikeThenState4_117E(void)
{
    ListStrikeThenState4_117E(cpu.x, cpu.y);
}

/*
 * @routine 0B4C:522 ListSoundThenTurnLeap0B4C
 * @run 70:BD22
 * WHAT IT DOES: Plays the list at $BD57 with sound $19 at frame $3E; then faces the player and starts walking (secret stage 06's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListSoundThenTurnLeap0B4C(uint8_t slot, uint8_t y)
{
    uint8_t side, speed;
    FrameStep step;

    cpu.x = slot;
    cpu.y = y;
    call_routine(0xBD25, 0xB77C);                /* the resident test */
    y = cpu.y;
    step = step_list_both(slot, 0xBD57, false, &y, 0xBD30);
    if (step != FRAME_LIST_ENDED) {
        if (step != FRAME_CHANGED) {
            return;
        }
        if (RD8(OBJ->frame[slot]) != 0x3E) {
            return;
        }
        sound(0x19, slot, y, 0xBD40);
        return;
    }
    side = side_bit(slot, 0xBD44);
    WR8(OBJ->facing_left[slot], side);
    speed = rd8((uint16_t)(0xBDB7 + side));
    WR8(OBJ->vx_hi[slot], speed);
    WR8(OBJ->vx_lo[slot], 0);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListSoundThenTurnLeap0B4C(void)
{
    ListSoundThenTurnLeap0B4C(cpu.x, cpu.y);
}

/*
 * @routine 0B4C:5E5 FallListThenRest0B4C
 * @run 70:BDE5
 * WHAT IT DOES: Every fourth count falls playing the list at $BE1A; once falling again, stops with no hit box (secret stage 06's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallListThenRest0B4C(uint8_t slot)
{
    if ((RD8(OBJ->work_h[slot]) & 0x03) != 0) {
        return;
    }
    (void)step_list(slot, 0xBE1A, false, 0xBDF7);
    jsr_push(0xBDFA);
    (void)ApplyGravityUnlimited(slot);
    jsr_pop();
    move_y(slot, 0xBDFD);
    if ((RD8(OBJ->vy_hi[slot]) & 0x80) != 0) {
        return;
    }
    WR8(OBJ->work_d[slot], 0x40);
    restart_animation(slot);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->hitbox_on[slot], 0);
    (void)INC8(OBJ->substate[slot]);
}

void abi_FallListThenRest0B4C(void)
{
    FallListThenRest0B4C(cpu.x);
}

/*
 * @routine 0EC0:226 LoadHopThenWalk0EC0
 * @run 71:DA26
 * WHAT IT DOES: Appears hopping with sound $25 and its facing's speed; later walks playing the list at $DA5F (Stage 09's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadHopThenWalk0EC0(uint8_t slot, uint8_t y)
{
    uint8_t entry, speed;

    if (RD8(OBJ->state[slot]) == 0) {
        sound(0x25, slot, y, 0xDA30);
        load_record(slot, 0xDA33);
        WR8(OBJ->vy_hi[slot], 0xF5);
        move_y(slot, 0xDA3B);
        entry = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
        speed = rd8((uint16_t)(0xDA5C + entry));
        WR8(OBJ->vx_hi[slot], speed);
        speed = rd8((uint16_t)(0xDA5B + entry));
        WR8(OBJ->vx_lo[slot], speed);
        return;
    }
    (void)step_list(slot, 0xDA5F, true, 0xDA58);
    (void)ApplyVelocityX(slot);
}

void abi_LoadHopThenWalk0EC0(void)
{
    LoadHopThenWalk0EC0(cpu.x, cpu.y);
}

/*
 * @routine 161C:5B9 StartRowByWorkK161C
 * @run 70:BDB9
 * WHAT IT DOES: Starts kind $51 objects numbered over the range OBJ_WORK_K names, then clears itself (Stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StartRowByWorkK161C(uint8_t slot)
{
    uint8_t next, entry, value, to;

    next = (uint8_t)(slot + 1);
    clear_slot(next, 0xBDBF);
    entry = (uint8_t)(RD8(OBJ->work_k[slot]) << 1);
    value = rd8((uint16_t)(0xBDEE + entry));
    WR8(ZP->temp00, value);
    value = rd8((uint16_t)(0xBDEF + entry));
    WR8(ZP->temp01, value);
    do {
        if (!find_free_30(&to, 0xBDD1)) {
            break;
        }
        start_at_place(0x51, slot, to, 0xBDD8);
        value = RD8(OBJ->facing_left[slot]);
        WR8(OBJ->facing_left[to], value);
        value = RD8(ZP->temp00);
        WR8(OBJ->start_arg[to], value);
        (void)INC8(ZP->temp00);
        value = RD8(ZP->temp00);
    } while (value < RD8(ZP->temp01));
    ClearObject(slot);
}

void abi_StartRowByWorkK161C(void)
{
    StartRowByWorkK161C(cpu.x);
}

/*
 * @routine 161E:035 ListThenBurstSix161E
 * @run 71:C835
 * WHAT IT DOES: Plays the list at $C86A; then sound $88, six numbered kind $4F objects, and cleared (Stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenBurstSix161E(uint8_t slot, uint8_t y)
{
    uint8_t to, value;

    if (step_list_both(slot, 0xC86A, true, &y, 0xC840) != FRAME_LIST_ENDED) {
        return;
    }
    sound(0x88, slot, y, 0xC847);
    WR8(ZP->temp00, 0);
    do {
        if (!find_free_30(&to, 0xC84C)) {
            break;
        }
        start_at_place(0x4F, slot, to, 0xC853);
        value = RD8(OBJ->facing_left[slot]);
        WR8(OBJ->facing_left[to], value);
        value = RD8(ZP->temp00);
        WR8(OBJ->start_arg[to], value);
        (void)INC8(ZP->temp00);
    } while (RD8(ZP->temp00) < 0x06);
    ClearObject(slot);
}

void abi_ListThenBurstSix161E(void)
{
    ListThenBurstSix161E(cpu.x, cpu.y);
}

/*
 * @routine 12DE:0AD LoadByArg12DE
 * @run 71:C8AD
 * WHAT IT DOES: Loads 16 dots up with angle and speed from tables by the start argument (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadByArg12DE(uint8_t slot)
{
    uint8_t index, value;

    load_record(slot, 0xC8B0);
    WR8(OBJ->vy_hi[slot], 0xF0);
    move_y(slot, 0xC8B8);
    index = RD8(OBJ->start_arg[slot]);
    value = rd8((uint16_t)(0xC912 + index));
    WR8(OBJ->work_e[slot], value);
    value = rd8((uint16_t)(0xC8E0 + index));
    index = RD8(OBJ->work_i[slot]);
    value = (uint8_t)(value + rd8((uint16_t)(0xC8F0 + index)));
    WR8(OBJ->work_d[slot], value);
    index = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
    value = rd8((uint16_t)(0xC8F3 + index));
    WR8(OBJ->work_f[slot], value);
    value = rd8((uint16_t)(0xC8F2 + index));
    WR8(OBJ->work_g[slot], value);
}

void abi_LoadByArg12DE(void)
{
    LoadByArg12DE(cpu.x);
}

/*
 * @routine 12DC:4A8 WaveAccumulate12DC
 * @run 70:BCA8
 * WHAT IT DOES: Adds the cosine of OBJ_WORK_G scaled by $C0 into OBJ_WORK_E-F, the angle stepped; a full turn clears the sum (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
bool WaveAccumulate12DC(uint8_t slot)
{
    uint8_t value;
    Sum sum;

    WR8(ZP->temp00, 0xC0);
    WR8(ZP->temp01, 0x00);
    value = RD8(OBJ->work_g[slot]);
    jsr_push(0xBCB6);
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
    if (sum.carry) {
        WR8(OBJ->work_e[slot], 0);
        WR8(OBJ->work_f[slot], 0);
    }
    return sum.carry;
}

void abi_WaveAccumulate12DC(void)
{
    abi_flag(P_C, WaveAccumulate12DC(cpu.x));   /* the angle step's carry, which a following fall takes */
}
