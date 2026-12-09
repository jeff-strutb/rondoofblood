/*
 * Routines of the stages' programs that the code map does not reach: sweep.py's candidates, read and filed. Several
 * run in many places; those have one body, told its run address. Nothing is known to reach these routines unless a
 * table or a call named in a header does.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "common_objects.h"
#include "enemy_objects.h"
#include "stage_enemies_l7.h"
#include "stage_enemies_l8.h"
#include "richter.h"
#include "stage06_calls_c.h"
#include "stage_unreached_c.h"


/*
 * The indirect jump through zTemp00-01 by entry index of the word table at table, as the code makes it: the routine
 * there is entered with X the object, Y the doubled index, A the address's high byte (N and Z from it) and C the
 * index's bit 7.
 */
static void jump_through(uint16_t table, uint8_t index, uint8_t slot)
{
    uint8_t offset = (uint8_t)(index << 1);
    uint8_t lo, hi;

    lo = rd8((uint16_t)(table + offset));
    WR8(ZP->temp00, lo);
    hi = rd8((uint16_t)(table + 1 + offset));
    WR8(ZP->temp01, hi);
    cpu.x = slot;
    cpu.y = offset;
    cpu.a = hi;
    abi_nz(hi);
    abi_flag(P_C, (index & 0x80) != 0);
    run_routine(RD16_LH2(ZP->temp00, ZP->temp01));
}

static void apply_velocity(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocity(slot);
    jsr_pop();
}

static void apply_velocity_x(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocityX(slot);
    jsr_pop();
}

static void load_record(uint8_t slot, uint16_t ret)
{
    uint8_t nz;
    bool carry;

    jsr_push(ret);
    (void)LoadObjectRecord(slot, &nz, &carry);
    jsr_pop();
}

static void restart_animation_of(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
}

/* The frame list at list, stepped; Y left as the step leaves it. */
static void step_list(uint8_t slot, uint16_t list, uint16_t ret)
{
    uint8_t y = cpu.y;

    WR8(ZP->temp10, (uint8_t)list);
    WR8(ZP->temp11, (uint8_t)(list >> 8));
    jsr_push(ret);
    (void)StepObjectFrames(slot, &y);
    jsr_pop();
    cpu.y = y;
}

static void clear_in_y(uint8_t object, uint16_t ret)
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

static void set_velocity(uint8_t angle, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)SetVelocityFromAngle(angle, slot);
    jsr_pop();
}

static void apply_velocity_y(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocityY(slot);
    jsr_pop();
}

static void draw_script(uint8_t item, uint16_t ret)
{
    jsr_push(ret);
    (void)DrawTileScript(item, 0);
    jsr_pop();
}

static void script_slot(uint8_t script, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)StartScriptSlotKind1(script, slot);
    jsr_pop();
}

/* The loaded stage's contact test at $AA35 for the object, the box size in zTemp08-09: true (C set) on contact. */
static bool contact_with_player(uint8_t slot, uint8_t width, uint8_t height, uint16_t ret)
{
    WR8(ZP->temp08, width);
    WR8(ZP->temp09, height);
    cpu.x = slot;
    call_routine(ret, 0xAA35);
    return (cpu.p & P_C) != 0;
}

/* A signed word added to one speed pair: its low byte first, the carry into the high byte. */
static void add_to_speed(uint16_t low_column, uint16_t high_column, uint8_t slot, uint8_t low, uint8_t high)
{
    uint8_t speed;
    Sum sum;

    speed = RD8_IDX(low_column, slot);
    sum = add_bytes(speed, low, false);
    WR8_IDX(low_column, slot, sum.value);
    speed = RD8_IDX(high_column, slot);
    sum = add_bytes(speed, high, sum.carry);
    WR8_IDX(high_column, slot, sum.value);
}

/* The speed word halved in place, keeping its sign. */
static void halve_vx(uint8_t slot)
{
    bool carry;

    carry = (RD8(OBJ->vx_hi[slot]) & 0x80) != 0;
    carry = ROR8(OBJ->vx_hi[slot], carry);
    (void)ROR8(OBJ->vx_lo[slot], carry);
}

/* The tail of HomeAroundSlot16_13FC (calls_b42), which these states call at $BB74: with the object's angle and zTemp02
 * the angle wanted, within 4 of it adds the step at $2700 to the speed word OBJ_WORK_E:F, holding it at the limit at
 * $26FF; otherwise, while OBJ_WORK_E is not 0, takes the step at $2701 off it. */
static void home_tail(uint8_t slot, uint8_t angle)
{
    uint8_t away, speed;
    Sum sum;

    away = (uint8_t)(angle - RD8(ZP->temp02) + 0x04);
    if (away < 0x08) {
        speed = RD8(OBJ->work_e[slot]);
        if (speed >= RD8(LEVEL->stream_count.hi)) {
            WR8(OBJ->work_e[slot], RD8(LEVEL->stream_count.hi));
            WR8(OBJ->work_f[slot], 0);
            return;
        }
        speed = RD8(OBJ->work_f[slot]);
        sum = add_bytes(speed, RD8(LEVEL->stream_count.lo), false);
        WR8(OBJ->work_f[slot], sum.value);
        speed = RD8(OBJ->work_e[slot]);
        sum = add_bytes(speed, 0, sum.carry);
        WR8(OBJ->work_e[slot], sum.value);
        return;
    }
    if (RD8(OBJ->work_e[slot]) == 0) {
        return;
    }
    speed = RD8(OBJ->work_f[slot]);
    sum = sub_bytes(speed, RD8(LEVEL->stream_step.lo), true);
    WR8(OBJ->work_f[slot], sum.value);
    speed = RD8(OBJ->work_e[slot]);
    sum = sub_bytes(speed, 0, sum.carry);
    WR8(OBJ->work_e[slot], sum.value);
}

/* True when the object's coordinate is within 3 of slot $13's, the difference worked in zTemp00-01. */
static bool within_3_of_slot13(uint16_t low_column, uint16_t high_column, uint8_t slot)
{
    uint8_t byte;
    Sum sum;

    byte = RD8_IDX(low_column, slot);
    sum = sub_bytes(byte, RD8_IDX(low_column, 0x13), true);
    WR8(ZP->temp00, sum.value);
    byte = RD8_IDX(high_column, slot);
    sum = sub_bytes(byte, RD8_IDX(high_column, 0x13), sum.carry);
    WR8(ZP->temp01, sum.value);
    byte = RD8(ZP->temp00);
    sum = add_bytes(byte, 0x03, false);
    WR8(ZP->temp00, sum.value);
    byte = RD8(ZP->temp01);
    sum = add_bytes(byte, 0, sum.carry);
    if (sum.value != 0) {
        return false;
    }
    return RD8(ZP->temp00) < 0x07;
}

/* A point about the player, one coordinate: his word plus the table's word. */
static void point_word(uint16_t low_column, uint16_t high_column, uint16_t table, uint16_t low_to, uint16_t high_to)
{
    uint8_t byte;
    Sum sum;

    byte = RD8_IDX(low_column, 0);
    sum = add_bytes(byte, rd8(table), false);
    wr8(low_to, sum.value);
    byte = RD8_IDX(high_column, 0);
    sum = add_bytes(byte, rd8((uint16_t)(table + 1)), sum.carry);
    wr8(high_to, sum.value);
}

/* Slot $13's speed and angle, offset by the table's byte for the start argument, as this object's velocity. */
static void orbit_velocity(uint8_t slot, uint16_t offsets, uint16_t ret)
{
    uint8_t angle, arg;

    WR8(ZP->temp00, RD8(OBJ->work_h[0x13]));
    WR8(ZP->temp01, RD8(OBJ->work_g[0x13]));
    angle = RD8(OBJ->work_f[0x13]);
    arg = RD8(OBJ->start_arg[slot]);
    angle = (uint8_t)(angle + rd8((uint16_t)(offsets + arg)));
    set_velocity(angle, slot, ret);
}

static void follow_slot13(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)CopyObjectPlaceBack(0x13, slot);
    jsr_pop();
}

/* The frame by the start argument, loaded in state 0; true when the item the argument numbers has not been taken. */
static bool load_frame_if_not_taken(uint16_t at, uint16_t mask, uint16_t frames, uint8_t slot, uint8_t *taken)
{
    uint8_t arg;

    load_record(slot, (uint16_t)(at + 0x8));
    arg = RD8(OBJ->start_arg[slot]);
    WR8(OBJ->frame[slot], rd8((uint16_t)(frames + arg)));
    cpu.y = arg;
    cpu.x = slot;
    call_routine((uint16_t)(at + 0x14), mask);        /* the loaded program's BitMaskFromIndex, the mask in A */
    WR8(ZP->temp00, cpu.a);
    *taken = (uint8_t)(cpu.a & RD8(ZP->field91));
    return *taken == 0;
}

/*
 * @routine 025A:39C DrawScriptBThenClear025A
 * @run 70:AB9C
 * WHAT IT DOES: Draws tile script 0, item $0B, and clears the object (Stage 00's overlay).
 * HOW: DrawTileScript and ClearObject. The pointer table before it ends here.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void DrawScriptBThenClear025A(uint8_t slot)
{
    draw_script(0x0B, 0xABA2);
    jsr_push(0xABA5);
    ClearObject(slot);
    jsr_pop();
}

void abi_DrawScriptBThenClear025A(void)
{
    DrawScriptBThenClear025A(cpu.x);
}

/* StartNextUnlessTakenAt: the body of the places below, at: the place's run address,
 * mask: where its program's BitMaskFromIndex lies. */
enum {
    StartNextUnlessTakenFrames = 0x24,   /* the frame for each OBJ_START_ARG */
};

void StartNextUnlessTakenAt(uint16_t at, uint16_t mask, uint8_t slot)
{
    uint8_t taken, next;

    if (RD8(OBJ->state[slot]) == 0) {
        if (load_frame_if_not_taken(at, mask, (uint16_t)(at + StartNextUnlessTakenFrames), slot, &taken)) {
            next = (uint8_t)(slot + 1);
            clear_in_y(next, (uint16_t)(at + 0x20));
            start_at_place(slot, slot, next, (uint16_t)(at + 0x23));      /* the kind is A, which TXA made the slot */
        }
    }
}

/*
 * @routine 025A:540 StartNextUnlessTaken025A
 * @run 70:AD40
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with A
 * the object's own slot (TXA before the TAY and INY that name the next slot). In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartNextUnlessTaken025A(uint8_t slot)
{
    StartNextUnlessTakenAt(0xAD40, 0xA855, slot);
}

void abi_StartNextUnlessTaken025A(void)
{
    StartNextUnlessTaken025A(cpu.x);
}

/*
 * @routine 032A:612 StartNextUnlessTaken032A
 * @run 74:AE12
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with A
 * the object's own slot (TXA before the TAY and INY that name the next slot). In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartNextUnlessTaken032A(uint8_t slot)
{
    StartNextUnlessTakenAt(0xAE12, 0xA959, slot);
}

void abi_StartNextUnlessTaken032A(void)
{
    StartNextUnlessTaken032A(cpu.x);
}

/*
 * @routine 044A:646 StartNextUnlessTaken044A
 * @run 74:AE46
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with A
 * the object's own slot (TXA before the TAY and INY that name the next slot). In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartNextUnlessTaken044A(uint8_t slot)
{
    StartNextUnlessTakenAt(0xAE46, 0xA959, slot);
}

void abi_StartNextUnlessTaken044A(void)
{
    StartNextUnlessTaken044A(cpu.x);
}

/*
 * @routine 051A:673 StartNextUnlessTaken051A
 * @run 70:AE73
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with A
 * the object's own slot (TXA before the TAY and INY that name the next slot). In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartNextUnlessTaken051A(uint8_t slot)
{
    StartNextUnlessTakenAt(0xAE73, 0xA855, slot);
}

void abi_StartNextUnlessTaken051A(void)
{
    StartNextUnlessTaken051A(cpu.x);
}

/*
 * @routine 05CA:50E StartNextUnlessTaken05CA
 * @run 70:AD0E
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with A
 * the object's own slot (TXA before the TAY and INY that name the next slot). In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartNextUnlessTaken05CA(uint8_t slot)
{
    StartNextUnlessTakenAt(0xAD0E, 0xA855, slot);
}

void abi_StartNextUnlessTaken05CA(void)
{
    StartNextUnlessTaken05CA(cpu.x);
}

/*
 * @routine 072A:542 StartNextUnlessTaken072A
 * @run 70:AD42
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with A
 * the object's own slot (TXA before the TAY and INY that name the next slot). In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartNextUnlessTaken072A(uint8_t slot)
{
    StartNextUnlessTakenAt(0xAD42, 0xA855, slot);
}

void abi_StartNextUnlessTaken072A(void)
{
    StartNextUnlessTaken072A(cpu.x);
}

/*
 * @routine 07DF:579 SetUpSlotChain07DF
 * @run 71:D579
 * WHAT IT DOES: State 1 of ByState07DFD52D. Clears the door-ready byte, steps the state on and starts kind $39
 * objects: nine in the slots above its own, each $10 pixels higher than the one before and a pixel right, each
 * naming the slot before it in OBJ_WORK_G (the ninth takes frame 2); one in slot $2C naming the ninth; then
 * eighteen in slots $2D to $3E, naming the slots a table gives. Then sets OBJ_WORK_E $0A in slots $36 and $2D and
 * clears the object's frame (Stage 04's overlay).
 * HOW: Two loops of ClearObjectInY, StartObjectAtPlace and LoadRecordInSlotY07DF counted in zTemp04, with the
 * height carried in zTemp02-03.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    SetUpSlotChain07DFSlotValues = 0xD68D,   /* OBJ_WORK_G by slot number: the first byte read is at $D6BA, for slot $2D */
};

void SetUpSlotChain07DF(uint8_t slot)
{
    uint8_t other, byte;
    Sum sum;

    wr8((uint16_t)(HitAttackFlags), 0);
    INC8(OBJ->state[slot]);
    WR8(OBJ->work_e[slot], 0);
    WR8(OBJ->work_i[slot], 0);
    WR8(OBJ->work_f[slot], 0xC0);
    WR8(OBJ->work_h[slot], 0xA0);
    WR8(OBJ->work_g[slot], slot);
    other = (uint8_t)(slot + 1);
    WR8(ZP->temp04, 0x09);
    WR8(ZP->temp02, RD8(OBJ->y_lo[slot]));
    WR8(ZP->temp03, RD8(OBJ->y_hi[slot]));
    do {                                              /* nine links up from this one */
        clear_in_y(other, 0xD5A6);
        start_at_place(0x39, slot, other, 0xD5AB);
        jsr_push(0xD5AE);
        LoadRecordInSlotY07DF(slot, other);
        jsr_pop();
        WR8(OBJ->work_g[other], (uint8_t)(other - 1));
        WR8(OBJ->work_e[other], 0x10);
        WR8(OBJ->work_f[other], 0xC0);
        WR8(OBJ->work_h[other], 0xA0);
        WR8(OBJ->state[other], RD8(OBJ->state[slot]));
        byte = RD8(ZP->temp02);
        sum = sub_bytes(byte, 0x10, true);
        WR8(ZP->temp02, sum.value);
        WR8(OBJ->y_lo[other], sum.value);
        byte = RD8(ZP->temp03);
        sum = sub_bytes(byte, 0, sum.carry);
        WR8(ZP->temp03, sum.value);
        WR8(OBJ->y_hi[other], sum.value);
        WR8(OBJ->x_lo[other], (uint8_t)(RD8(OBJ->x_lo[other]) + 1));
        WR8(OBJ->frame[other], 0x01);
        other++;
    } while (DEC8(ZP->temp04) != 0);
    other--;
    WR8(OBJ->frame[other], 0x02);
    WR8(OBJ->work_j[slot], other);
    other = 0x2C;
    clear_in_y(other, 0xD5FB);
    WR8(OBJ->work_g[other], RD8(OBJ->work_j[slot]));
    start_at_place(0x39, slot, other, 0xD606);
    jsr_push(0xD609);
    LoadRecordInSlotY07DF(slot, other);
    jsr_pop();
    WR8(OBJ->work_e[other], 0x0A);
    WR8(OBJ->work_h[other], 0xA0);
    WR8(OBJ->state[other], RD8(OBJ->state[slot]));
    WR8(OBJ->frame[other], 0x14);
    WR8(OBJ->work_i[other], 0x02);
    other++;
    WR8(ZP->temp04, 0x12);
    do {                                              /* eighteen more from slot $2D */
        clear_in_y(other, 0xD62B);
        start_at_place(0x39, slot, other, 0xD630);
        jsr_push(0xD633);
        LoadRecordInSlotY07DF(slot, other);
        jsr_pop();
        WR8(OBJ->work_g[other], rd8((uint16_t)(SetUpSlotChain07DFSlotValues + other)));
        WR8(OBJ->work_e[other], 0x14);
        WR8(OBJ->work_f[other], 0x00);
        WR8(OBJ->work_h[other], 0xA0);
        WR8(OBJ->state[other], RD8(OBJ->state[slot]));
        WR8(OBJ->work_k[other], other < 0x36 ? 0x09 : 0x05);
        WR8(OBJ->work_i[other], 0x03);
        other++;
    } while (DEC8(ZP->temp04) != 0);
    WR8(OBJ->work_e[0x36], 0x0A);
    WR8(OBJ->work_e[0x2D], 0x0A);
    WR8(OBJ->frame[slot], 0);
}

void abi_SetUpSlotChain07DF(void)
{
    SetUpSlotChain07DF(cpu.x);
}

/*
 * @routine 07DF:671 ShakeAnchorOrSag07DF
 * @run 71:D671
 * WHAT IT DOES: State 3 of ByState07DFD52D. With OBJ_WORK_I 3 puts the Y low byte at the Y speed high byte less the
 * byte at $3E23. Otherwise, only in the slot OBJ_WORK_G names and while OBJ_WORK_H is not 0, counts OBJ_WORK_H down
 * and sets $3E23 to a random 0 to 7 (to 1 on the last count), then sets the Y low bytes of slots $51, 0 and $4C by
 * that amount (half of it for $4C) (Stage 04's overlay).
 * HOW: Compares, DEC, NextRandom, subtracts through zTemp00.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ShakeAnchorOrSag07DF(uint8_t slot)
{
    uint8_t sag, shake, byte;

    if (RD8(OBJ->work_i[slot]) == 0x03) {
        sag = RD8(OBJ->vy_hi[slot]);
        WR8(OBJ->y_lo[slot], (uint8_t)(sag - RD8(SCROLL->y_lo[0x03])));
        return;
    }
    if (slot != RD8(OBJ->work_g[slot])) {
        return;
    }
    shake = RD8(OBJ->work_h[slot]);
    if (shake == 0) {
        return;
    }
    if (DEC8(OBJ->work_h[slot]) != 0) {
        jsr_push(0xD696);
        shake = (uint8_t)(NextRandom().value & 0x07);
        jsr_pop();
    }
    WR8(SCROLL->y_lo[0x03], shake);
    WR8(ZP->temp00, shake);
    byte = RD8(OBJ->vy_hi[0x51]);
    WR8(OBJ->y_lo[0x51], (uint8_t)(byte - RD8(ZP->temp00)));
    WR8(OBJ->y_lo[0x00], (uint8_t)(0xAA - RD8(ZP->temp00)));
    (void)LSR8(ZP->temp00);
    byte = RD8(OBJ->vy_hi[0x4C]);
    WR8(OBJ->y_lo[0x4C], (uint8_t)(byte - RD8(ZP->temp00)));
}

void abi_ShakeAnchorOrSag07DF(void)
{
    ShakeAnchorOrSag07DF(cpu.x);
}

/*
 * @routine 07DF:6CC LoadRecordInSlotY07DF
 * @run 71:D6CC
 * WHAT IT DOES: Loads the object record of the slot in Y, keeping X and Y (Stage 04's overlay).
 * HOW: PHX, TYA, TAX, PHY around LoadObjectRecord.
 * WAITS: no.
 * Entry: X the object, Y the slot to load. Exit: X and Y kept (pulled).
 */
void LoadRecordInSlotY07DF(uint8_t slot, uint8_t other)
{
    uint8_t nz;
    bool carry;

    push8(slot);
    push8(other);
    jsr_push(0xD6D3);
    (void)LoadObjectRecord(other, &nz, &carry);
    jsr_pop();
    cpu.y = pull8();
    cpu.x = pull8();
}

void abi_LoadRecordInSlotY07DF(void)
{
    LoadRecordInSlotY07DF(cpu.x, cpu.y);
}

/*
 * @routine 07DF:6D6 StartAheadOfSlot07DF
 * @run 71:D6D6
 * WHAT IT DOES: With A the object's slot, starts a kind $39 object in the slot before it, sets that one's X low
 * byte $18 less than the object's, takes 1 off its X high byte, sets its Y low byte $30 less than the object's,
 * loads its record, and gives it OBJ_WORK_H 0, the object's state, frame $15 and OBJ_WORK_I 4 (Stage 04's overlay).
 * HOW: DEC A, TAY, ClearObjectInY, StartObjectAtPlace, byte subtracts without borrow into the high bytes,
 * LoadRecordInSlotY07DF.
 * WAITS: no.
 * Entry: X the object, A its slot number. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartAheadOfSlot07DF(uint8_t slot, uint8_t a)
{
    uint8_t other;

    other = (uint8_t)(a - 1);
    clear_in_y(other, 0xD6DB);
    start_at_place(0x39, slot, other, 0xD6E0);
    WR8(OBJ->x_lo[other], (uint8_t)(RD8(OBJ->x_lo[slot]) - 0x18));
    WR8(OBJ->x_hi[other], (uint8_t)(RD8(OBJ->x_hi[other]) - 1));
    WR8(OBJ->y_lo[other], (uint8_t)(RD8(OBJ->y_lo[slot]) - 0x30));
    jsr_push(0xD6FB);
    LoadRecordInSlotY07DF(slot, other);
    jsr_pop();
    WR8(OBJ->work_h[other], 0x00);
    WR8(OBJ->state[other], RD8(OBJ->state[slot]));
    WR8(OBJ->frame[other], 0x15);
    WR8(OBJ->work_i[other], 0x04);
}

void abi_StartAheadOfSlot07DF(void)
{
    StartAheadOfSlot07DF(cpu.x, cpu.a);
}

/*
 * @routine 07DF:711 SwingSlotChain07DF
 * @run 71:D711
 * WHAT IT DOES: State 2 of ByState07DFD52D, by OBJ_WORK_I. 1 does nothing. With OBJ_WORK_H not 0, counts it down
 * and at 0, in the slot OBJ_WORK_G names, runs StartAheadOfSlot07DF. Otherwise 4 adds 4 to the angle OBJ_WORK_F and
 * moves $40/256 along it, then moves again with an X speed of $0090 only. Any other swings about the slot
 * OBJ_WORK_G names: with OBJ_WORK_I 2 it first sets the angle $E0; it puts itself at that slot's place and moves by
 * OBJ_WORK_E whole pixels at the angle, stores its Y low byte in the Y speed high byte and counts the angle down;
 * on reaching $7F it steps the state on, and with OBJ_WORK_I 0 clears the frame and, in the slot OBJ_WORK_G names,
 * clears the frames of slots $2C to $30 and $36 to $39, sets OBJ_WORK_H $18, keeps the Y low bytes of slots $4C and
 * $51 and writes two strips of 16 tile map words. With OBJ_WORK_I 3 it moves at half the angle; at the angle $C0 or
 * $40 it steps the state on and, in slot $36, starts the object in slot $50, and at another angle that is a
 * multiple of 16, not 0, raises OBJ_WORK_K; its frame is OBJ_WORK_K on the first screen, else 0 (Stage 04's
 * overlay).
 * HOW: Branches on Y, SetVelocityFromAngle, ApplyVelocity, CopyObjectPlace through PHX/PLY, two VRAM loops of 16
 * bytes from a table with ST2 $73 as the high byte.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    SwingSlotChain07DFTiles = 0xD845,   /* the low tile bytes of the two strips */
};

void SwingSlotChain07DF(uint8_t slot)
{
    uint8_t mode, angle, byte, nz;
    bool carry;
    int8_t tile;

    mode = RD8(OBJ->work_i[slot]);
    if (mode == 0x01) {
        return;
    }
    if (RD8(OBJ->work_h[slot]) != 0) {
        if (DEC8(OBJ->work_h[slot]) != 0) {
            return;
        }
        if (slot == RD8(OBJ->work_g[slot])) {
            StartAheadOfSlot07DF(slot, slot);
        }
        return;
    }
    if (mode == 0x04) {
        WR8(ZP->temp00, 0x40);
        WR8(ZP->temp01, 0);
        angle = (uint8_t)(RD8(OBJ->work_f[slot]) + 0x04);
        WR8(OBJ->work_f[slot], angle);
        set_velocity(angle, slot, 0xD73F);
        apply_velocity(slot, 0xD742);
        WR8(OBJ->vx_lo[slot], 0x90);
        WR8(OBJ->vx_hi[slot], 0);
        WR8(OBJ->vy_lo[slot], 0);
        WR8(OBJ->vy_hi[slot], 0);
        (void)ApplyVelocity(slot);                    /* a tail jump */
        return;
    }
    if (mode == 0x02) {
        WR8(OBJ->work_f[slot], 0xE0);
    }
    WR8(ZP->temp00, 0);
    WR8(ZP->temp01, RD8(OBJ->work_e[slot]));
    angle = RD8(OBJ->work_f[slot]);
    if (mode == 0x03) {
        if (angle == 0xC0 || angle == 0x40) {
            INC8(OBJ->state[slot]);
            if (slot == 0x36) {
                push8(slot);
                clear_in_y(0x50, 0xD77F);
                start_at_place(0x39, 0x2C, 0x50, 0xD786);
                jsr_push(0xD78B);
                (void)LoadObjectRecord(0x50, &nz, &carry);
                jsr_pop();
                slot = pull8();
                WR8(OBJ->state[0x50], RD8(OBJ->state[slot]));
                WR8(OBJ->frame[0x50], 0x17);
                WR8(OBJ->work_i[0x50], 0x03);
                WR8(OBJ->vy_hi[0x50], RD8(OBJ->y_lo[0x50]));
            }
        } else if (angle != 0 && (angle & 0x0F) == 0) {
            INC8(OBJ->work_k[slot]);
        }
        WR8(OBJ->frame[slot], 0);
        if (RD8(OBJ->x_hi[slot]) == 0) {
            WR8(OBJ->frame[slot], RD8(OBJ->work_k[slot]));
        }
        angle = RD8(OBJ->work_f[slot]);
        push8(angle);                                 /* PHA, ASL, PLA, ROR: the angle halved, sign kept */
        carry = (angle & 0x80) != 0;
        angle = pull8();
        angle = (uint8_t)((angle >> 1) | (carry ? 0x80 : 0));
    }
    set_velocity(angle, slot, 0xD7C6);
    push8(slot);                                      /* PHX, PLY */
    byte = pull8();
    jsr_push(0xD7CF);
    (void)CopyObjectPlace(RD8(OBJ->work_g[byte]), byte);
    jsr_pop();
    slot = byte;
    cpu.x = slot;
    apply_velocity(slot, 0xD7D4);
    WR8(OBJ->vy_hi[slot], RD8(OBJ->y_lo[slot]));
    DEC8(OBJ->work_f[slot]);
    if (RD8(OBJ->work_f[slot]) != 0x7F) {
        return;
    }
    INC8(OBJ->state[slot]);
    if (RD8(OBJ->work_i[slot]) != 0) {
        return;
    }
    WR8(OBJ->frame[slot], 0);
    if (slot != RD8(OBJ->work_g[slot])) {
        return;
    }
    for (tile = 3; tile >= 0; tile--) {
        WR8(OBJ->frame[0x2D + tile], 0);
        WR8(OBJ->frame[0x36 + tile], 0);
    }
    WR8(OBJ->frame[0x2C], 0);
    WR8(OBJ->work_h[slot], 0x18);
    WR8(OBJ->vy_hi[0x4C], RD8(OBJ->y_lo[0x4C]));
    WR8(OBJ->vy_hi[0x51], RD8(OBJ->y_lo[0x51]));
    jsr_push(0xD818);
    SelectVramWriteAddress();
    jsr_pop();
    st1(0x2C);
    st2(0x06);
    jsr_push(0xD81F);
    SelectVramData();
    jsr_pop();
    for (byte = 0; byte != 0x10; byte++) {
        WR8(VDC->data_lo, rd8((uint16_t)(SwingSlotChain07DFTiles + byte)));
        st2(0x73);
    }
    jsr_push(0xD830);
    SelectVramWriteAddress();
    jsr_pop();
    st1(0x6C);
    st2(0x06);
    jsr_push(0xD837);
    SelectVramData();
    jsr_pop();
    for (; byte != 0x20; byte++) {
        WR8(VDC->data_lo, rd8((uint16_t)(SwingSlotChain07DFTiles + byte)));
        st2(0x73);
    }
}

void abi_SwingSlotChain07DF(void)
{
    SwingSlotChain07DF(cpu.x);
}

/*
 * @routine 088C:67C ClearNextUnlessTaken088C
 * @run 70:BE7C
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot. In any other state does nothing. The StartNextUnlessTaken
 * of this program starts nothing.
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex at $A855, an AND with zField91, ClearObjectInY.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    ClearNextUnlessTaken088CFrames = 0xBE9D,   /* the frame for each OBJ_START_ARG */
};

void ClearNextUnlessTaken088C(uint8_t slot)
{
    uint8_t taken;

    if (RD8(OBJ->state[slot]) == 0) {
        if (load_frame_if_not_taken(0xBE7C, 0xA855, ClearNextUnlessTaken088CFrames, slot, &taken)) {
            clear_in_y((uint8_t)(slot + 1), 0xBE9C);
        }
    }
}

void abi_ClearNextUnlessTaken088C(void)
{
    ClearNextUnlessTaken088C(cpu.x);
}

/*
 * @routine 0A9C:210 StartListedKind0A9C
 * @run 70:BA10
 * WHAT IT DOES: Starts one of eight kinds a table lists, chosen at random, by StartKindInYGuarded0A9C (Stage 06's
 * overlay).
 * HOW: NextRandom AND 7 indexes the table with Y kept, then a branch.
 * WAITS: no.
 * Entry: X the object, Y the slot to start in. Exit: as StartKindInYGuarded0A9C.
 */
enum {
    StartListedKind0A9CKinds = 0xBA4C,   /* the eight kinds */
};

void StartListedKind0A9C(uint8_t slot, uint8_t y)
{
    uint8_t nth, kept;

    jsr_push(0xBA13);
    nth = (uint8_t)(NextRandom().value & 0x07);
    jsr_pop();
    push8(y);
    kept = rd8((uint16_t)(StartListedKind0A9CKinds + nth));
    cpu.y = pull8();
    cpu.x = slot;
    cpu.a = kept;
    run_routine(0xB9EC);                              /* StartKindInYGuarded0A9C */
}

void abi_StartListedKind0A9C(void)
{
    StartListedKind0A9C(cpu.x, cpu.y);
}

/*
 * @routine 0B4D:123 ReturnOnly0B4D123
 * @run 71:C123
 * WHAT IT DOES: Returns (Secret stage 06's overlay).
 * HOW: RTS.
 * WAITS: no.
 * Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void ReturnOnly0B4D123(void)
{

}

void abi_ReturnOnly0B4D123(void)
{
    ReturnOnly0B4D123();
}

/*
 * @routine 0B4D:124 FallToB4ThenOn0B4D
 * @run 71:C124
 * WHAT IT DOES: Falls without a limit and moves; once the Y low byte is $B4 or more, holds it at $B4, sets
 * OBJ_WORK_D $C0 and steps the state on (Secret stage 06's overlay).
 * HOW: ApplyGravityUnlimited, ApplyVelocity, a compare.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FallToB4ThenOn0B4D(uint8_t slot)
{
    jsr_push(0xC127);
    (void)ApplyGravityUnlimited(slot);
    jsr_pop();
    apply_velocity(slot, 0xC12A);
    if (RD8(OBJ->y_lo[slot]) >= 0xB4) {
        WR8(OBJ->y_lo[slot], 0xB4);
        WR8(OBJ->work_d[slot], 0xC0);
        INC8(OBJ->state[slot]);
    }
}

void abi_FallToB4ThenOn0B4D(void)
{
    FallToB4ThenOn0B4D(cpu.x);
}

/*
 * @routine 0BFA:6E4 StartNextUnlessTaken0BFA
 * @run 70:AEE4
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with A
 * the object's own slot (TXA before the TAY and INY that name the next slot). In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartNextUnlessTaken0BFA(uint8_t slot)
{
    StartNextUnlessTakenAt(0xAEE4, 0xA855, slot);
}

void abi_StartNextUnlessTaken0BFA(void)
{
    StartNextUnlessTaken0BFA(cpu.x);
}

/*
 * @routine 0CAA:54A StartNextUnlessTaken0CAA
 * @run 70:AD4A
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with A
 * the object's own slot (TXA before the TAY and INY that name the next slot). In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartNextUnlessTaken0CAA(uint8_t slot)
{
    StartNextUnlessTakenAt(0xAD4A, 0xA855, slot);
}

void abi_StartNextUnlessTaken0CAA(void)
{
    StartNextUnlessTaken0CAA(cpu.x);
}

/*
 * @routine 0D5C:646 TurnDownUntilHit0D5C
 * @run 70:BE46
 * WHAT IT DOES: Adds -$180 to the angle word OBJ_WORK_E:L; when hit, goes back a state and runs
 * SetInvulnThenSwing0D5C, else SwingAtAngle0D5C (Stage 08's overlay).
 * HOW: A 16-bit add and a test of OBJ_HIT_TAKEN. The table before StartAndAnimate0D5C and after it names these
 * states.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void TurnDownUntilHit0D5C(uint8_t slot)
{
    add_to_speed(COL(OBJ->work_l), COL(OBJ->work_e), slot, 0x80, 0xFE);
    if (RD8(OBJ->hit_taken[slot]) == 0) {
        SwingAtAngle0D5C(slot);
        return;
    }
    DEC8(OBJ->state[slot]);
    SetInvulnThenSwing0D5C(slot);
}

void abi_TurnDownUntilHit0D5C(void)
{
    TurnDownUntilHit0D5C(cpu.x);
}

/*
 * @routine 0D5C:661 TurnUpUntilHit0D5C
 * @run 70:BE61
 * WHAT IT DOES: Adds $180 to the angle word OBJ_WORK_E:L; when hit, steps the state on and runs
 * SetInvulnThenSwing0D5C, else SwingAtAngle0D5C (Stage 08's overlay).
 * HOW: A 16-bit add and a test of OBJ_HIT_TAKEN; falls into the piece.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void TurnUpUntilHit0D5C(uint8_t slot)
{
    add_to_speed(COL(OBJ->work_l), COL(OBJ->work_e), slot, 0x80, 0x01);
    if (RD8(OBJ->hit_taken[slot]) == 0) {
        SwingAtAngle0D5C(slot);
        return;
    }
    INC8(OBJ->state[slot]);
    SetInvulnThenSwing0D5C(slot);                     /* falls into it */
}

void abi_TurnUpUntilHit0D5C(void)
{
    TurnUpUntilHit0D5C(cpu.x);
}

/*
 * @routine 0D5C:67A SetInvulnThenSwing0D5C
 * @run 70:BE7A
 * WHAT IT DOES: Sets the invulnerability timer $10 and runs SwingAtAngle0D5C (Stage 08's overlay).
 * HOW: A store and a jump.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SetInvulnThenSwing0D5C(uint8_t slot)
{
    WR8(OBJ->invuln_timer[slot], 0x10);
    SwingAtAngle0D5C(slot);
}

void abi_SetInvulnThenSwing0D5C(void)
{
    SetInvulnThenSwing0D5C(cpu.x);
}

/*
 * @routine 0D5C:682 CountAngleDown0D5C
 * @run 70:BE82
 * WHAT IT DOES: Counts the angle OBJ_WORK_E down, twice in slot $24 and up; at 0 goes back a state; then
 * SwingAtAngle0D5C (Stage 08's overlay).
 * HOW: DEC and CPX.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CountAngleDown0D5C(uint8_t slot)
{
    DEC8(OBJ->work_e[slot]);
    if (slot >= 0x24) {
        DEC8(OBJ->work_e[slot]);
    }
    if (RD8(OBJ->work_e[slot]) == 0) {
        DEC8(OBJ->state[slot]);
    }
    SwingAtAngle0D5C(slot);
}

void abi_CountAngleDown0D5C(void)
{
    CountAngleDown0D5C(cpu.x);
}

/*
 * @routine 0D5C:696 CountAngleUp0D5C
 * @run 70:BE96
 * WHAT IT DOES: Counts the angle OBJ_WORK_E up. Below slot $24, at 0 steps the state on; from slot $24 counts twice
 * and does not test. Then SwingAtAngle0D5C (Stage 08's overlay).
 * HOW: INC and CPX.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CountAngleUp0D5C(uint8_t slot)
{
    INC8(OBJ->work_e[slot]);
    if (slot >= 0x24) {
        INC8(OBJ->work_e[slot]);
    } else if (RD8(OBJ->work_e[slot]) == 0) {
        INC8(OBJ->state[slot]);
    }
    SwingAtAngle0D5C(slot);
}

void abi_CountAngleUp0D5C(void)
{
    CountAngleUp0D5C(cpu.x);
}

/*
 * @routine 0D5C:6AC CountAngleDownTo72_0D5C
 * @run 70:BEAC
 * WHAT IT DOES: Counts the angle OBJ_WORK_E down; on reaching $71 puts it back to $72 and goes back a state; then
 * SwingAtAngle0D5C (Stage 08's overlay).
 * HOW: DEC, a compare, INC.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CountAngleDownTo72_0D5C(uint8_t slot)
{
    DEC8(OBJ->work_e[slot]);
    if (RD8(OBJ->work_e[slot]) == 0x71) {
        INC8(OBJ->work_e[slot]);
        DEC8(OBJ->state[slot]);
    }
    SwingAtAngle0D5C(slot);
}

void abi_CountAngleDownTo72_0D5C(void)
{
    CountAngleDownTo72_0D5C(cpu.x);
}

/*
 * @routine 0D5C:6BF CountAngleUpTo0E_0D5C
 * @run 70:BEBF
 * WHAT IT DOES: Counts the angle OBJ_WORK_E up; on reaching $0F puts it back to $0E and steps the state on; falls
 * into SwingAtAngle0D5C (Stage 08's overlay).
 * HOW: INC, a compare, DEC.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CountAngleUpTo0E_0D5C(uint8_t slot)
{
    INC8(OBJ->work_e[slot]);
    if (RD8(OBJ->work_e[slot]) == 0x0F) {
        DEC8(OBJ->work_e[slot]);
        INC8(OBJ->state[slot]);
    }
    SwingAtAngle0D5C(slot);
}

void abi_CountAngleUpTo0E_0D5C(void)
{
    CountAngleUpTo0E_0D5C(cpu.x);
}

/*
 * @routine 0D5C:6CF SwingAtAngle0D5C
 * @run 70:BECF
 * WHAT IT DOES: Does nothing while OBJ_WORK_D is 0. Raises OBJ_WORK_K by one to at most $0F and takes the vector of
 * that length times 256 at the angle OBJ_WORK_E (with OBJ_START_ARG 0 its X part cut to three quarters), moves from
 * the place of slot OBJ_WORK_F by it, and leaves its own movement as its speed; with OBJ_WORK_D 2, when the player
 * touches a box $18 by $1E, marks a push with that X speed (Stage 08's overlay).
 * HOW: SetVelocityFromAngle, shifts, the old place kept in OBJ_WORK_G-J, CopyObjectPlace and SXY, ApplyVelocity,
 * 16-bit subtracts, ContactWithPlayer.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SwingAtAngle0D5C(uint8_t slot)
{
    uint8_t speed, angle, from, byte;
    Sum sum;

    if (RD8(OBJ->work_d[slot]) == 0) {
        return;
    }
    speed = RD8(OBJ->work_k[slot]);
    if (speed != 0x0F) {
        INC8(OBJ->work_k[slot]);
    }
    WR8(ZP->temp01, speed);                           /* the speed from before the count */
    WR8(ZP->temp00, 0);
    angle = RD8(OBJ->work_e[slot]);
    set_velocity(angle, slot, 0xBEE8);
    if (RD8(OBJ->start_arg[slot]) == 0) {             /* three quarters of the X speed */
        halve_vx(slot);
        WR8(ZP->temp01, RD8(OBJ->vx_hi[slot]));
        WR8(ZP->temp00, RD8(OBJ->vx_lo[slot]));
        halve_vx(slot);
        byte = RD8(OBJ->vx_lo[slot]);
        sum = add_bytes(byte, RD8(ZP->temp00), false);
        WR8(OBJ->vx_lo[slot], sum.value);
        byte = RD8(OBJ->vx_hi[slot]);
        sum = add_bytes(byte, RD8(ZP->temp01), sum.carry);
        WR8(OBJ->vx_hi[slot], sum.value);
    }
    WR8(OBJ->work_j[slot], RD8(OBJ->y_lo[slot]));
    WR8(OBJ->work_i[slot], RD8(OBJ->y_frac[slot]));
    WR8(OBJ->work_h[slot], RD8(OBJ->x_lo[slot]));
    WR8(OBJ->work_g[slot], RD8(OBJ->x_frac[slot]));
    from = RD8(OBJ->work_f[slot]);
    jsr_push(0xBF3D);
    (void)CopyObjectPlace(from, slot);
    jsr_pop();
    apply_velocity(slot, 0xBF41);                     /* the move from the other's place gives the speed */
    byte = RD8(OBJ->x_frac[slot]);
    sum = sub_bytes(byte, RD8(OBJ->work_g[slot]), true);
    WR8(OBJ->vx_lo[slot], sum.value);
    byte = RD8(OBJ->x_lo[slot]);
    sum = sub_bytes(byte, RD8(OBJ->work_h[slot]), sum.carry);
    WR8(OBJ->vx_hi[slot], sum.value);
    byte = RD8(OBJ->y_frac[slot]);
    sum = sub_bytes(byte, RD8(OBJ->work_i[slot]), true);
    WR8(OBJ->vy_lo[slot], sum.value);
    byte = RD8(OBJ->y_lo[slot]);
    sum = sub_bytes(byte, RD8(OBJ->work_j[slot]), sum.carry);
    WR8(OBJ->vy_hi[slot], sum.value);
    if (RD8(OBJ->work_d[slot]) == 0x02 && contact_with_player(slot, 0x18, 0x1E, 0xBF79)) {
        RMW8(ZP->player_push, push, push | 0x10);
        WR8(ZP->push_x.hi, RD8(OBJ->vx_hi[slot]));
        WR8(ZP->push_x.lo, RD8(OBJ->vx_lo[slot]));
    }
}

void abi_SwingAtAngle0D5C(void)
{
    SwingAtAngle0D5C(cpu.x);
}

/*
 * @routine 0EBE:60E ApplyVelocityOnly0EBE
 * @run 71:CE0E
 * WHAT IT DOES: Moves the object. It follows a jump to the same place (Stage 09's overlay).
 * HOW: JMP ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ApplyVelocityOnly0EBE(uint8_t slot)
{
    (void)ApplyVelocity(slot);                        /* a tail jump */
}

void abi_ApplyVelocityOnly0EBE(void)
{
    ApplyVelocityOnly0EBE(cpu.x);
}

/*
 * @routine 0F6A:46A StartNextUnlessTaken0F6A
 * @run 70:AC6A
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with A
 * the object's own slot (TXA before the TAY and INY that name the next slot). In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartNextUnlessTaken0F6A(uint8_t slot)
{
    StartNextUnlessTakenAt(0xAC6A, 0xA855, slot);
}

void abi_StartNextUnlessTaken0F6A(void)
{
    StartNextUnlessTaken0F6A(cpu.x);
}

/*
 * @routine 101A:6C4 StartNextUnlessTaken101A
 * @run 70:AEC4
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with A
 * the object's own slot (TXA before the TAY and INY that name the next slot). In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartNextUnlessTaken101A(uint8_t slot)
{
    StartNextUnlessTakenAt(0xAEC4, 0xA855, slot);
}

void abi_StartNextUnlessTaken101A(void)
{
    StartNextUnlessTaken101A(cpu.x);
}

/*
 * @routine 101E:6D0 CircleNearPlayer101E
 * @run 71:CED0
 * WHAT IT DOES: Faces by the side of the player and animates; every $30 to $6F frames picks one of eight points
 * about the player (OBJ_WORK_I), moves at angle OBJ_WORK_F with speed OBJ_WORK_G-H, turns the angle two steps
 * toward the point, and speeds up by $18/256 to $1C0 while within 4 of the point's angle, else slows by $10/256 to
 * $E0 (Stage 0A's overlay).
 * HOW: StepObjectFrames with the list at $CFC8, NextRandom, SetVelocityFromAngle, ApplyVelocity, AngleToPoint,
 * TurnAngleToward, 16-bit adds and subtracts.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    CircleNearPlayer101EPoints = 0xCFA8,   /* eight points about the player: an X word and a Y word each */
};

void CircleNearPlayer101E(uint8_t slot)
{
    uint8_t value, point, angle;
    uint16_t entry;
    AngleExit aim;
    TurnAngleResult turn;
    Sum sum;

    jsr_push(0xCED3);
    value = (uint8_t)(SideOfPlayer(slot).sides & 0x01);
    jsr_pop();
    WR8(OBJ->facing_left[slot], value);
    step_list(slot, 0xCFC8, 0xCEE3);
    if (RD8(OBJ->work_j[slot]) == 0) {
        jsr_push(0xCEEB);
        value = NextRandom().value;
        jsr_pop();
        WR8(OBJ->work_j[slot], (uint8_t)((value & 0x3F) + 0x30));
        jsr_push(0xCEF6);
        value = NextRandom().value;
        jsr_pop();
        WR8(OBJ->work_i[slot], (uint8_t)(value & 0x07));
    }
    DEC8(OBJ->work_j[slot]);
    WR8(ZP->temp00, RD8(OBJ->work_h[slot]));
    WR8(ZP->temp01, RD8(OBJ->work_g[slot]));
    angle = RD8(OBJ->work_f[slot]);
    set_velocity(angle, slot, 0xCF0E);
    apply_velocity(slot, 0xCF11);
    point = (uint8_t)(RD8(OBJ->work_i[slot]) << 2);
    entry = (uint16_t)(CircleNearPlayer101EPoints + point);
    point_word(COL(OBJ->x_lo), COL(OBJ->x_hi), entry, ADDR_OF8(ZP->temp08), ADDR_OF8(ZP->temp09));
    point_word(COL(OBJ->y_lo), COL(OBJ->y_hi), (uint16_t)(entry + 2), ADDR_OF8(ZP->temp0a), ADDR_OF8(ZP->temp0b));
    jsr_push(0xCF3C);
    aim = AngleToPoint(slot);
    jsr_pop();
    WR8(ZP->temp02, aim.a);
    WR8(ZP->temp00, 0x02);
    WR8(ZP->temp01, RD8(OBJ->work_f[slot]));
    jsr_push(0xCF4A);
    turn = TurnAngleToward();
    jsr_pop();
    angle = (uint8_t)((turn.equal ? turn.angle : turn.last.value) & 0xFE);
    WR8(OBJ->work_f[slot], angle);
    if ((uint8_t)(angle - RD8(ZP->temp02) + 0x04) < 0x08) {      /* on course: speed up */
        if (RD8(OBJ->work_g[slot]) >= 0x01 && RD8(OBJ->work_h[slot]) >= 0xC0) {
            WR8(OBJ->work_g[slot], 0x01);
            WR8(OBJ->work_h[slot], 0xC0);
            return;
        }
        value = RD8(OBJ->work_h[slot]);
        sum = add_bytes(value, 0x18, false);
        WR8(OBJ->work_h[slot], sum.value);
        value = RD8(OBJ->work_g[slot]);
        sum = add_bytes(value, 0, sum.carry);
        WR8(OBJ->work_g[slot], sum.value);
        return;
    }
    if (RD8(OBJ->work_g[slot]) == 0 && RD8(OBJ->work_h[slot]) < 0xE0) {
        WR8(OBJ->work_h[slot], 0xE0);
        return;
    }
    value = RD8(OBJ->work_h[slot]);
    sum = sub_bytes(value, 0x10, true);
    WR8(OBJ->work_h[slot], sum.value);
    value = RD8(OBJ->work_g[slot]);
    sum = sub_bytes(value, 0, sum.carry);
    WR8(OBJ->work_g[slot], sum.value);
}

void abi_CircleNearPlayer101E(void)
{
    CircleNearPlayer101E(cpu.x);
}

/*
 * @routine 101E:7D3 FallDroppingKind9D101E
 * @run 71:CFD3
 * WHAT IT DOES: Falls; clears itself once a screen below (Y high byte 1), else, while OBJ_WORK_E is a multiple of
 * 8, starts a kind $9D object at its place in a free slot from $30 (Stage 0A's overlay).
 * HOW: ApplyGravity, ApplyVelocityY, FindFreeSlotFrom30, StartObjectAtPlace.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FallDroppingKind9D101E(uint8_t slot)
{
    uint8_t a, other;
    bool found;

    jsr_push(0xCFD6);
    (void)ApplyGravity(slot);
    jsr_pop();
    apply_velocity_y(slot, 0xCFD9);
    if (RD8(OBJ->y_hi[slot]) == 0x01) {
        ClearObject(slot);                            /* a tail jump */
        return;
    }
    if ((RD8(OBJ->work_e[slot]) & 0x07) == 0) {
        jsr_push(0xCFED);
        other = FindFreeSlotFrom30(&a, &found);
        jsr_pop();
        if (found) {
            start_at_place(0x9D, slot, other, 0xCFF4);
        }
    }
}

void abi_FallDroppingKind9D101E(void)
{
    FallDroppingKind9D101E(cpu.x);
}

/*
 * @routine 10CA:5A1 StartNextUnlessTaken10CA
 * @run 70:ADA1
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with A
 * the object's own slot (TXA before the TAY and INY that name the next slot). In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartNextUnlessTaken10CA(uint8_t slot)
{
    StartNextUnlessTakenAt(0xADA1, 0xA855, slot);
}

void abi_StartNextUnlessTaken10CA(void)
{
    StartNextUnlessTaken10CA(cpu.x);
}

/*
 * @routine 117A:720 StartNextUnlessTaken117A
 * @run 70:AF20
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with A
 * the object's own slot (TXA before the TAY and INY that name the next slot). In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartNextUnlessTaken117A(uint8_t slot)
{
    StartNextUnlessTakenAt(0xAF20, 0xA855, slot);
}

void abi_StartNextUnlessTaken117A(void)
{
    StartNextUnlessTaken117A(cpu.x);
}

/*
 * @routine 117F:75F ReturnOnly117F75F
 * @run 71:D75F
 * WHAT IT DOES: Returns (Stage 0B's overlay).
 * HOW: RTS.
 * WAITS: no.
 * Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void ReturnOnly117F75F(void)
{

}

void abi_ReturnOnly117F75F(void)
{
    ReturnOnly117F75F();
}

/*
 * @routine 117F:760 ClearObjectOnly117F760
 * @run 71:D760
 * WHAT IT DOES: Clears the object (Stage 0B's overlay).
 * HOW: JMP ClearObject.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ClearObjectOnly117F760(uint8_t slot)
{
    ClearObject(slot);                                /* a tail jump */
}

void abi_ClearObjectOnly117F760(void)
{
    ClearObjectOnly117F760(cpu.x);
}

/*
 * @routine 117F:763 ReturnOnly117F763
 * @run 71:D763
 * WHAT IT DOES: Returns (Stage 0B's overlay).
 * HOW: RTS.
 * WAITS: no.
 * Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void ReturnOnly117F763(void)
{

}

void abi_ReturnOnly117F763(void)
{
    ReturnOnly117F763();
}

/*
 * @routine 123B:044 StartNextUnlessTaken123B
 * @run 74:B044
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with A
 * the object's own slot (TXA before the TAY and INY that name the next slot). In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartNextUnlessTaken123B(uint8_t slot)
{
    StartNextUnlessTakenAt(0xB044, 0xA959, slot);
}

void abi_StartNextUnlessTaken123B(void)
{
    StartNextUnlessTaken123B(cpu.x);
}

/*
 * @routine 12EA:507 StartNextUnlessTaken12EA
 * @run 74:AD07
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with A
 * the object's own slot (TXA before the TAY and INY that name the next slot). In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartNextUnlessTaken12EA(uint8_t slot)
{
    StartNextUnlessTakenAt(0xAD07, 0xA959, slot);
}

void abi_StartNextUnlessTaken12EA(void)
{
    StartNextUnlessTaken12EA(cpu.x);
}

/*
 * @routine 13FB:155 DrawScript5At13FB155
 * @run 70:B155
 * WHAT IT DOES: Loads the record and draws tile script 0, item 5: state 0 of JumpByStateTable13FB13D (Secret stage
 * 0C's overlay).
 * HOW: LoadObjectRecord, DrawTileScript.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void DrawScript5At13FB155(uint8_t slot)
{
    load_record(slot, 0xB158);
    draw_script(0x05, 0xB15E);
}

void abi_DrawScript5At13FB155(void)
{
    DrawScript5At13FB155(cpu.x);
}

/*
 * @routine 13FB:15F StartWhenThreeThenDraw13FB
 * @run 70:B15F
 * WHAT IT DOES: State 1 of JumpByStateTable13FB13D. Once the scroll is on screen 3 or later (ScrollXHiScreen), sets
 * slot 0's OBJ_WORK_E 3, PlayerStartPose 2 and slot 0's OBJ_WORK_F 0, and tests the player against a box $10 by
 * $26; once the state of slot $50 is 3 or more, draws tile script 0, item 6, records the object's event and steps
 * the state on (Secret stage 0C's overlay).
 * HOW: Compares, ContactWithPlayer at $AA35, DrawTileScript, RecordObjectEvent.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartWhenThreeThenDraw13FB(uint8_t slot)
{
    uint8_t stored, event, byte;

    if (RD8(SCROLLE->x_hi_screen[0]) < 0x03) {
        return;
    }
    WR8(OBJ->work_e[0], 0x03);
    WR8(PVARS2->start_pose, 0x02);
    WR8(OBJ->work_f[0], 0);
    (void)contact_with_player(slot, 0x10, 0x26, 0xB17E);
    if (RD8(OBJ->state[0x50]) < 0x03) {
        return;
    }
    draw_script(0x06, 0xB18B);
    jsr_push(0xB18E);
    (void)RecordObjectEvent(slot, &stored, &event, &byte);
    jsr_pop();
    INC8(OBJ->state[slot]);
}

void abi_StartWhenThreeThenDraw13FB(void)
{
    StartWhenThreeThenDraw13FB(cpu.x);
}

/*
 * @routine 13FB:192 PushThenFall13FB
 * @run 70:B192
 * WHAT IT DOES: State 2 of JumpByStateTable13FB13D: tests the player against a box $10 by $26, adds $10/256 to the
 * Y speed and moves down by it (Secret stage 0C's overlay).
 * HOW: ContactWithPlayer at $AA35, a 16-bit add, ApplyVelocityY.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void PushThenFall13FB(uint8_t slot)
{
    (void)contact_with_player(slot, 0x10, 0x26, 0xB19D);
    add_to_speed(COL(OBJ->vy_lo), COL(OBJ->vy_hi), slot, 0x10, 0x00);
    apply_velocity_y(slot, 0xB1B1);
}

void abi_PushThenFall13FB(void)
{
    PushThenFall13FB(cpu.x);
}

/*
 * @routine 13FB:1B2 ByState13FB1B2
 * @run 70:B1B2
 * WHAT IT DOES: Runs the routine the table after it gives for the state: StartWithTimerA0_13FB,
 * CountThenScript87_13FB, CountThenScript88_13FB, FillSaveBytesThenWait13FB, CountThenScript86_13FB (Secret stage
 * 0C's overlay).
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as the routine it goes to.
 */
enum {
    ByState13FB1B2States = 0xB1C4,   /* the routine for each state 0 to 4, a word each */
};

void ByState13FB1B2(uint8_t slot)
{
    jump_through(ByState13FB1B2States, RD8(OBJ->state[slot]), slot);
}

void abi_ByState13FB1B2(void)
{
    ByState13FB1B2(cpu.x);
}

/*
 * @routine 13FB:1CE StartWithTimerA0_13FB
 * @run 70:B1CE
 * WHAT IT DOES: Loads the record and sets OBJ_WORK_D $A0 (Secret stage 0C's overlay).
 * HOW: LoadObjectRecord.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartWithTimerA0_13FB(uint8_t slot)
{
    load_record(slot, 0xB1D1);
    WR8(OBJ->work_d[slot], 0xA0);
}

void abi_StartWithTimerA0_13FB(void)
{
    StartWithTimerA0_13FB(cpu.x);
}

/*
 * @routine 13FB:1D7 CountThenScript87_13FB
 * @run 70:B1D7
 * WHAT IT DOES: Counts OBJ_WORK_D down; at 0 starts script $87 in slot 5, sets OBJ_WORK_D $B4 and steps the state
 * on (Secret stage 0C's overlay).
 * HOW: DEC, StartScriptSlotKind1 with X kept.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CountThenScript87_13FB(uint8_t slot)
{
    if (DEC8(OBJ->work_d[slot]) == 0) {
        push8(slot);
        script_slot(0x87, 0x05, 0xB1E4);
        slot = pull8();
        cpu.x = slot;
        WR8(OBJ->work_d[slot], 0xB4);
        INC8(OBJ->state[slot]);
    }
}

void abi_CountThenScript87_13FB(void)
{
    CountThenScript87_13FB(cpu.x);
}

/*
 * @routine 13FB:1EE CountThenScript88_13FB
 * @run 70:B1EE
 * WHAT IT DOES: Counts OBJ_WORK_D down; at 0 starts script $88 in slot 5 and the sole script 0 in slot 3, clears
 * slot $10 and starts there the kind a table gives for zField92, and steps the state on (Secret stage 0C's
 * overlay).
 * HOW: DEC, StartScriptSlotKind1, StartSoleScriptSlot, ClearObjectInY, a table read, StartObjectAtPlace.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    CountThenScript88_13FBKinds = 0xB215,   /* the kind for each zField92 */
};

void CountThenScript88_13FB(uint8_t slot)
{
    uint8_t nth, kind;

    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    push8(slot);
    script_slot(0x88, 0x05, 0xB1FB);
    jsr_push(0xB201);
    (void)StartSoleScriptSlot(0, 0x03);
    jsr_pop();
    slot = pull8();
    clear_in_y(0x10, 0xB207);
    push8(slot);
    nth = RD8(ZP->field92);
    kind = rd8((uint16_t)(CountThenScript88_13FBKinds + nth));
    slot = pull8();
    cpu.x = slot;
    start_at_place(kind, slot, 0x10, 0xB211);
    INC8(OBJ->state[slot]);
}

void abi_CountThenScript88_13FB(void)
{
    CountThenScript88_13FB(cpu.x);
}

/*
 * @routine 13FB:21B FillSaveBytesThenWait13FB
 * @run 70:B21B
 * WHAT IT DOES: Writes 1 to SaveBuffer+$2C to +$33 (bytes of the backup file in RAM with no names of their own);
 * once slot $10 is empty sets OBJ_WORK_D $50 and steps the state on (Secret stage 0C's overlay).
 * HOW: A loop, a test of the kind.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FillSaveBytesThenWait13FB(uint8_t slot)
{
    uint8_t byte;

    for (byte = 0x2C; byte < 0x34; byte++) {
        wr8((uint16_t)(SaveBuffer + byte), 0x01);
    }
    if (RD8(OBJ->kind[0x10]) == 0) {
        WR8(OBJ->work_d[slot], 0x50);
        INC8(OBJ->state[slot]);
    }
}

void abi_FillSaveBytesThenWait13FB(void)
{
    FillSaveBytesThenWait13FB(cpu.x);
}

/*
 * @routine 13FB:235 CountThenScript86_13FB
 * @run 70:B235
 * WHAT IT DOES: Counts OBJ_WORK_D down; at 0 starts script $86 in slot 5, sets OBJ_WORK_D $60 and state 1 (Secret
 * stage 0C's overlay).
 * HOW: DEC, StartScriptSlotKind1 with X kept.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CountThenScript86_13FB(uint8_t slot)
{
    if (DEC8(OBJ->work_d[slot]) == 0) {
        push8(slot);
        script_slot(0x86, 0x05, 0xB242);
        slot = pull8();
        cpu.x = slot;
        WR8(OBJ->work_d[slot], 0x60);
        WR8(OBJ->state[slot], 0x01);
    }
}

void abi_CountThenScript86_13FB(void)
{
    CountThenScript86_13FB(cpu.x);
}

/*
 * @routine 13FB:24E StartThrownByArg13FB
 * @run 70:B24E
 * @stop B27A
 * WHAT IT DOES: In state 0 loads the record, takes frame $17 and the speeds a table gives for OBJ_WORK_D; later
 * runs FallOrClearBelow13FB (Secret stage 0C's overlay).
 * HOW: LoadObjectRecord, a four-byte table read, a branch past the table.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    StartThrownByArg13FBSpeeds = 0xB27A,   /* an X speed word and a Y speed word for each OBJ_WORK_D */
};

void StartThrownByArg13FB(uint8_t slot)
{
    uint8_t entry;

    if (RD8(OBJ->state[slot]) != 0) {
        FallOrClearBelow13FB(slot);
        return;
    }
    load_record(slot, 0xB256);
    WR8(OBJ->frame[slot], 0x17);
    entry = (uint8_t)(RD8(OBJ->work_d[slot]) << 2);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(StartThrownByArg13FBSpeeds + 1 + entry)));
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(StartThrownByArg13FBSpeeds + entry)));
    WR8(OBJ->vy_hi[slot], rd8((uint16_t)(StartThrownByArg13FBSpeeds + 3 + entry)));
    WR8(OBJ->vy_lo[slot], rd8((uint16_t)(StartThrownByArg13FBSpeeds + 2 + entry)));
}

void abi_StartThrownByArg13FB(void)
{
    StartThrownByArg13FB(cpu.x);
}

/*
 * @routine 13FB:2BA FallOrClearBelow13FB
 * @run 70:B2BA
 * WHAT IT DOES: Clears the object once its Y high byte is positive and not 0; otherwise falls without a limit and
 * moves (Secret stage 0C's overlay).
 * HOW: BEQ and BMI, ApplyGravityUnlimited, ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FallOrClearBelow13FB(uint8_t slot)
{
    uint8_t high;

    high = RD8(OBJ->y_hi[slot]);
    if (high != 0 && (high & 0x80) == 0) {
        ClearObject(slot);                            /* a tail jump */
        return;
    }
    jsr_push(0xB2C7);
    (void)ApplyGravityUnlimited(slot);
    jsr_pop();
    (void)ApplyVelocity(slot);                        /* a tail jump */
}

void abi_FallOrClearBelow13FB(void)
{
    FallOrClearBelow13FB(cpu.x);
}

/* ChaseSlot13At: the body of the places below, at: the place's run address. */
void ChaseSlot13At(uint16_t at, uint8_t slot)
{
    uint8_t angle;
    AngleExit aim;
    TurnAngleResult turn;

    step_list(slot, 0xBAF7, (uint16_t)(at + 0xB));
    WR8(ZP->temp00, RD8(OBJ->work_f[slot]));
    WR8(ZP->temp01, RD8(OBJ->work_e[slot]));
    angle = RD8(OBJ->work_d[slot]);
    set_velocity(angle, slot, (uint16_t)(at + 0x1B));
    apply_velocity(slot, (uint16_t)(at + 0x1E));
    WR8(LEVEL->stream_count.hi, 0x02);                /* the homing's limit and steps */
    WR8(LEVEL->stream_count.lo, 0x08);
    WR8(LEVEL->stream_step.lo, 0x08);
    WR8(ZP->temp08, RD8(OBJ->x_lo[0x13]));
    WR8(ZP->temp09, RD8(OBJ->x_hi[0x13]));
    WR8(ZP->temp0a, RD8(OBJ->y_lo[0x13]));
    WR8(ZP->temp0b, RD8(OBJ->y_hi[0x13]));
    jsr_push((uint16_t)(at + 0x44));
    aim = AngleToPoint(slot);
    jsr_pop();
    WR8(ZP->temp02, aim.a);
    WR8(ZP->temp00, 0x08);
    WR8(ZP->temp01, RD8(OBJ->work_d[slot]));
    jsr_push((uint16_t)(at + 0x52));
    turn = TurnAngleToward();
    jsr_pop();
    angle = (uint8_t)((turn.equal ? turn.angle : turn.last.value) & 0xF8);
    WR8(OBJ->work_d[slot], angle);
    jsr_push((uint16_t)(at + 0x5A));
    home_tail(slot, angle);
    jsr_pop();
    if (DEC8(OBJ->work_i[slot]) != 0) {
        if (!within_3_of_slot13(COL(OBJ->x_lo), COL(OBJ->x_hi), slot)) {
            return;
        }
        if (!within_3_of_slot13(COL(OBJ->y_lo), COL(OBJ->y_hi), slot)) {
            return;
        }
    }
    WR8(OBJ->hitbox_on[slot], 0x02);
    restart_animation_of(slot);
    INC8(OBJ->substate[slot]);
}

/*
 * @routine 13FC:66C ChaseSlot13_13FC
 * @run 70:BE6C
 * WHAT IT DOES: Animates, moves at angle OBJ_WORK_D with speed OBJ_WORK_E-F, turns toward slot $13 by up to 8 steps
 * and speeds up (SpeedUpOnTarget13FC, limit 2, steps 8). Counts OBJ_WORK_I down; when that reaches 0, or when the
 * object is within 3 pixels of slot $13 both ways, turns its hit box on at 2, restarts the animation and steps the
 * substate on (Secret stage 0C's overlay). It runs in two places.
 * HOW: StepObjectFrames with the list at $BAF7, SetVelocityFromAngle, ApplyVelocity, AngleToPoint, TurnAngleToward,
 * a call, 16-bit window tests. A phase table names both copies.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ChaseSlot13_13FC(uint8_t slot)
{
    ChaseSlot13At(0xBE6C, slot);
}

void abi_ChaseSlot13_13FC(void)
{
    ChaseSlot13_13FC(cpu.x);
}

/*
 * @routine 13FC:722 OrbitSlot13_13FC
 * @run 70:BF22
 * WHAT IT DOES: Animates; while slot $13 holds an object, puts itself at that slot's place and moves out from it by
 * that slot's speed OBJ_WORK_H-G (X halved) at its OBJ_WORK_F angle turned by a table's offset for OBJ_START_ARG;
 * once the slot is empty turns its hit box off, restarts the animation and goes to state 2, substate 0 (Secret
 * stage 0C's overlay).
 * HOW: StepObjectFrames with the list at $BF70, CopyObjectPlaceBack, SetVelocityFromAngle, ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    OrbitSlot13_13FCOffsets = 0xBF6E,   /* the angle offset for each OBJ_START_ARG */
};

void OrbitSlot13_13FC(uint8_t slot)
{
    step_list(slot, 0xBF70, 0xBF2D);
    if (RD8(OBJ->kind[0x13]) != 0) {
        follow_slot13(slot, 0xBF37);
        orbit_velocity(slot, OrbitSlot13_13FCOffsets, 0xBF4E);
        halve_vx(slot);
        apply_velocity(slot, 0xBF5B);
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0);
    restart_animation_of(slot);
    WR8(OBJ->state[slot], 0x02);
    WR8(OBJ->substate[slot], 0);
}

void abi_OrbitSlot13_13FC(void)
{
    OrbitSlot13_13FC(cpu.x);
}

/*
 * @routine 13FC:7A5 ChaseSlot13Again13FC
 * @run 70:BFA5
 * WHAT IT DOES: The second copy of ChaseSlot13_13FC, the same bytes; it crosses into sector $13FD (Secret stage
 * 0C's overlay).
 * HOW: As ChaseSlot13_13FC.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ChaseSlot13Again13FC(uint8_t slot)
{
    ChaseSlot13At(0xBFA5, slot);
}

void abi_ChaseSlot13Again13FC(void)
{
    ChaseSlot13Again13FC(cpu.x);
}

/*
 * @routine 13FD:05B OrbitSlot13X13FD
 * @run 71:C05B
 * WHAT IT DOES: Animates the list OBJ_START_ARG picks; while slot $13 holds an object, puts itself at its place and
 * moves out across by that slot's speed at its angle turned by a table's offset; once the slot is empty turns its
 * hit box off, sets Y low $BC, restarts the animation, sets bit 4 of the sprite attribute and OBJ_WORK_I $60 and
 * steps the substate on (Secret stage 0C's overlay).
 * HOW: A word table of lists, StepObjectFrames, CopyObjectPlaceBack, SetVelocityFromAngle, ApplyVelocityX, the
 * offset table of OrbitSlot13_13FC.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    OrbitSlot13X13FDOffsets = 0xBF6E,   /* the angle offset for each OBJ_START_ARG */
    OrbitSlot13X13FDLists = 0xC0B1,   /* the frame list for each OBJ_START_ARG, a word each */
};

void OrbitSlot13X13FD(uint8_t slot)
{
    uint8_t entry, y;

    entry = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
    WR8(ZP->temp10, rd8((uint16_t)(OrbitSlot13X13FDLists + entry)));
    WR8(ZP->temp11, rd8((uint16_t)(OrbitSlot13X13FDLists + 1 + entry)));
    y = entry;
    jsr_push(0xC06D);
    (void)StepObjectFrames(slot, &y);
    jsr_pop();
    if (RD8(OBJ->kind[0x13]) != 0) {
        follow_slot13(slot, 0xC077);
        orbit_velocity(slot, OrbitSlot13X13FDOffsets, 0xC08E);
        apply_velocity_x(slot, 0xC091);
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->y_lo[slot], 0xBC);
    restart_animation_of(slot);
    RMW8(OBJ->sprite_attr[slot], attr, attr | 0x10);
    WR8(OBJ->work_i[slot], 0x60);
    INC8(OBJ->substate[slot]);
}

void abi_OrbitSlot13X13FD(void)
{
    OrbitSlot13X13FD(cpu.x);
}

/*
 * @routine 13FD:0E9 PuffsThenClear13FD
 * @run 71:C0E9
 * WHAT IT DOES: Animates, runs MaybeStartKind9C13FD, counts OBJ_WORK_I down and clears the object at 0 (Secret
 * stage 0C's overlay).
 * HOW: StepObjectFrames with the list at $BAF7, a call, DEC.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void PuffsThenClear13FD(uint8_t slot)
{
    step_list(slot, 0xBAF7, 0xC0F4);
    jsr_push(0xC0F7);
    MaybeStartKind9C13FD(slot);
    jsr_pop();
    if (DEC8(OBJ->work_i[slot]) == 0) {
        ClearObject(slot);                            /* a tail jump */
    }
}

void abi_PuffsThenClear13FD(void)
{
    PuffsThenClear13FD(cpu.x);
}

/*
 * @routine 13FD:100 MaybeStartKind9C13FD
 * @run 71:C100
 * WHAT IT DOES: One time in eight, with a free slot from $20, plays sound $13 and starts a kind $9C object there at
 * the object's place with Y low $B0 (Secret stage 0C's overlay).
 * HOW: NextRandom, FindFreeSlotFrom20, SoundCommand, StartObjectAtPlace.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
void MaybeStartKind9C13FD(uint8_t slot)
{
    uint8_t value, a, other;
    bool found;

    jsr_push(0xC103);
    value = NextRandom().value;
    jsr_pop();
    if ((value & 0x07) != 0) {
        return;
    }
    jsr_push(0xC10A);
    other = FindFreeSlotFrom20(&a, &found);
    jsr_pop();
    if (!found) {
        return;
    }
    jsr_push(0xC111);
    (void)SoundCommand(0x13, slot, other);
    jsr_pop();
    start_at_place(0x9C, slot, other, 0xC116);
    WR8(OBJ->y_lo[other], 0xB0);
}

void abi_MaybeStartKind9C13FD(void)
{
    MaybeStartKind9C13FD(cpu.x);
}

/*
 * @routine 143A:537 StartNextUnlessTaken143A
 * @run 74:AD37
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with A
 * the object's own slot (TXA before the TAY and INY that name the next slot). In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartNextUnlessTaken143A(uint8_t slot)
{
    StartNextUnlessTakenAt(0xAD37, 0xA959, slot);
}

void abi_StartNextUnlessTaken143A(void)
{
    StartNextUnlessTaken143A(cpu.x);
}

/*
 * @routine 161A:750 StartNextUnlessTaken161A
 * @run 70:AF50
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with A
 * the object's own slot (TXA before the TAY and INY that name the next slot). In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartNextUnlessTaken161A(uint8_t slot)
{
    StartNextUnlessTakenAt(0xAF50, 0xA855, slot);
}

void abi_StartNextUnlessTaken161A(void)
{
    StartNextUnlessTaken161A(cpu.x);
}

/*
 * @routine 161B:738 CountWorkHThenClear161B
 * @run 70:B738
 * WHAT IT DOES: Counts OBJ_WORK_H down and clears the object at 0 (Stage 0E's overlay).
 * HOW: DEC, a jump.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CountWorkHThenClear161B(uint8_t slot)
{
    if (DEC8(OBJ->work_h[slot]) == 0) {
        ClearObject(slot);                            /* a tail jump */
    }
}

void abi_CountWorkHThenClear161B(void)
{
    CountWorkHThenClear161B(cpu.x);
}

/*
 * @routine 16CA:52A StartNextUnlessTaken16CA
 * @run 70:AD2A
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with A
 * the object's own slot (TXA before the TAY and INY that name the next slot). In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartNextUnlessTaken16CA(uint8_t slot)
{
    StartNextUnlessTakenAt(0xAD2A, 0xA855, slot);
}

void abi_StartNextUnlessTaken16CA(void)
{
    StartNextUnlessTaken16CA(cpu.x);
}

/*
 * @routine 18DA:532 StartNextUnlessTaken18DA
 * @run 70:AD32
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with A
 * the object's own slot (TXA before the TAY and INY that name the next slot). In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartNextUnlessTaken18DA(uint8_t slot)
{
    StartNextUnlessTakenAt(0xAD32, 0xA855, slot);
}

void abi_StartNextUnlessTaken18DA(void)
{
    StartNextUnlessTaken18DA(cpu.x);
}

/*
 * @routine 1A3B:72C StartNextUnlessTaken1A3B
 * @run 74:B72C
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with A
 * the object's own slot (TXA before the TAY and INY that name the next slot). In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartNextUnlessTaken1A3B(uint8_t slot)
{
    StartNextUnlessTakenAt(0xB72C, 0xA959, slot);
}

void abi_StartNextUnlessTaken1A3B(void)
{
    StartNextUnlessTaken1A3B(cpu.x);
}

/*
 * @routine 1CFA:7FC StartNextUnlessTaken1CFA
 * @run 74:AFFC
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with A
 * the object's own slot (TXA before the TAY and INY that name the next slot). In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartNextUnlessTaken1CFA(uint8_t slot)
{
    StartNextUnlessTakenAt(0xAFFC, 0xA959, slot);
}

void abi_StartNextUnlessTaken1CFA(void)
{
    StartNextUnlessTaken1CFA(cpu.x);
}
