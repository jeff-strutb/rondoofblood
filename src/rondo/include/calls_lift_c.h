/*
 * The framed calls object/calls_b26.c to calls_b49.c make: each is the JSR (ret the address after it, from the disc's
 * bytes) with the call to the callee's typed C between jsr_push and jsr_pop.
 */
#ifndef RONDO_CALLS_LIFT_C_H
#define RONDO_CALLS_LIFT_C_H

#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "throw_end.h"

enum { CONTACT_WITH_PLAYER = 0xAA35 };        /* ContactWithPlayer's copy loaded with the overlay */

static inline uint8_t table_byte(uint16_t table, uint8_t index)
{
    return rd8((uint16_t)(table + index));
}

/* JSR to the contact test loaded with the overlay: true when the player stands on the object. y: Y at the call,
 * left as the test leaves it. */
static inline bool contact_shim(uint8_t slot, uint8_t *y, uint16_t ret)
{
    cpu.x = slot;
    cpu.y = *y;
    call_routine(ret, CONTACT_WITH_PLAYER);
    *y = cpu.y;
    return (cpu.p & P_C) != 0;
}

void abi_ProbeTileSideBit1(void);                          /* object/enemies_l8_st25_more.c */

/* ProbeTileSideBit1 (its typed result is private to its file): true at a tile with bit 1. *slot: X, which the tile
 * read may change. */
static inline bool side_bit1_shim(uint8_t *slot, uint16_t ret)
{
    cpu.x = *slot;
    jsr_push(ret);
    abi_ProbeTileSideBit1();
    jsr_pop();
    *slot = cpu.x;
    return (cpu.p & P_C) != 0;
}

/* The contact test where Y is neither passed on nor read after. */
static inline bool contact_x_shim(uint8_t slot, uint16_t ret)
{
    cpu.x = slot;
    call_routine(ret, CONTACT_WITH_PLAYER);
    return (cpu.p & P_C) != 0;
}

static inline void sound(uint8_t command, uint8_t slot, uint8_t y, uint16_t ret)
{
    jsr_push(ret);
    (void)SoundCommand(command, slot, y);
    jsr_pop();
}

/* The frame list's address into zTemp10 and zTemp11 (low byte first), and the step; y: Y at the call, left as the
 * step leaves it. */
static inline FrameStep step_list(uint8_t slot, uint16_t list, uint8_t *y, uint16_t ret)
{
    FrameStep step;

    WR8(ZP->temp10, (uint8_t)list);
    WR8(ZP->temp11, (uint8_t)(list >> 8));
    jsr_push(ret);
    step = StepObjectFrames(slot, y);
    jsr_pop();
    return step;
}

/* The same, the high byte stored first. */
static inline FrameStep step_list_high_first(uint8_t slot, uint16_t list, uint8_t *y, uint16_t ret)
{
    FrameStep step;

    WR8(ZP->temp11, (uint8_t)(list >> 8));
    WR8(ZP->temp10, (uint8_t)list);
    jsr_push(ret);
    step = StepObjectFrames(slot, y);
    jsr_pop();
    return step;
}

/* JSR FindFreeSlotFrom20, 30 or 50: true when a slot was found; *to is the slot it ends on, found or not. */
static inline bool find_slot(uint8_t (*find)(uint8_t *, bool *), uint8_t *to, uint16_t ret)
{
    uint8_t last_type;
    bool found;

    jsr_push(ret);
    *to = find(&last_type, &found);
    jsr_pop();
    return found;
}

static inline void start_at_place(uint8_t kind, uint8_t from, uint8_t to, uint16_t ret)
{
    jsr_push(ret);
    (void)StartObjectAtPlace(kind, from, to);
    jsr_pop();
}

static inline void clear_slot(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    ClearObjectInY(slot);
    jsr_pop();
}

static inline void load_record(uint8_t slot, uint16_t ret)
{
    uint8_t nz;
    bool carry;

    jsr_push(ret);
    (void)LoadObjectRecord(slot, &nz, &carry);
    jsr_pop();
}

static inline uint8_t side_of_player(uint8_t slot, uint16_t ret)
{
    SideResult side;

    jsr_push(ret);
    side = SideOfPlayer(slot);
    jsr_pop();
    return side.sides;
}

static inline uint8_t random_byte(uint16_t ret)
{
    RandomResult random;

    jsr_push(ret);
    random = NextRandom();
    jsr_pop();
    return random.value;
}

static inline PlayerDistance distance_x(uint8_t slot, uint16_t ret)
{
    PlayerDistance distance;

    jsr_push(ret);
    distance = DistanceXToPlayer(slot);
    jsr_pop();
    return distance;
}

static inline void restart_animation(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
}

static inline void move_x(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocityX(slot);
    jsr_pop();
}

static inline void move_y(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocityY(slot);
    jsr_pop();
}

static inline void move(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocity(slot);
    jsr_pop();
}

static inline void negate_x(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)NegateVelocityX(slot);
    jsr_pop();
}

static inline void gravity(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyGravity(slot);
    jsr_pop();
}

static inline void velocity_from(uint8_t angle, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)SetVelocityFromAngle(angle, slot);
    jsr_pop();
}

static inline uint8_t angle_to_player(uint8_t slot, uint16_t ret)
{
    AngleExit aim;

    jsr_push(ret);
    aim = AngleToPlayer(slot);
    jsr_pop();
    return aim.a;
}

/* TurnAngleToward with its operands already in zTemp00-02: the angle it leaves in A. */
static inline uint8_t turn_toward(uint16_t ret)
{
    TurnAngleResult turned;

    jsr_push(ret);
    turned = TurnAngleToward();
    jsr_pop();
    return turned.equal ? turned.angle : turned.last.value;
}

/* An object's velocity from a sine or cosine of the angle, scaled by zTemp00 and zTemp01: both leave Y 0. */
static inline void scale_by(ScaleResult (*scale)(uint8_t), uint8_t angle, uint16_t ret)
{
    jsr_push(ret);
    (void)scale(angle);
    jsr_pop();
}

/* The C a move leaves. */
static inline bool move_carry_shim(AxisMove moved)
{
    axis_move_exit_shim(moved);
    return (cpu.p & P_C) != 0;
}

/* JSR HomeAroundSlot16_13FC+$51, its tail from the compare of the angles: heading is within 4 of zTemp02 - speed up
 * to WorkByteA; else slow down by StreamStepLo. */
static inline void home_tail(uint8_t heading, uint8_t slot)
{
    uint8_t aim, speed, top;
    Sum low, high;

    aim = RD8(ZP->temp02);
    if ((uint8_t)(heading - aim + 0x04) < 0x08) {
        speed = RD8(OBJ->work_e[slot]);
        top = rd8(WorkByteA);
        if (speed >= top) {
            top = rd8(WorkByteA);
            WR8(OBJ->work_e[slot], top);
            WR8(OBJ->work_f[slot], 0);
            return;
        }
        speed = RD8(OBJ->work_f[slot]);
        low = add_bytes(speed, rd8(WorkByteB), false);
        WR8(OBJ->work_f[slot], low.value);
        speed = RD8(OBJ->work_e[slot]);
        high = add_bytes(speed, 0x00, low.carry);
        WR8(OBJ->work_e[slot], high.value);
        return;
    }
    if (RD8(OBJ->work_e[slot]) == 0) {
        return;
    }
    speed = RD8(OBJ->work_f[slot]);
    low = sub_bytes(speed, rd8(StreamStepLo), true);
    WR8(OBJ->work_f[slot], low.value);
    speed = RD8(OBJ->work_e[slot]);
    high = sub_bytes(speed, 0x00, low.carry);
    WR8(OBJ->work_e[slot], high.value);
}

/* The piece thrown on a matched count: a free slot by find, the kind at this place, a sound when ret_sound is given,
 * the speeds of the entry, and a first move. X indexes the speeds and then the piece, the object's slot kept in
 * zRichterObject. */
static inline ThrowEnd throw_piece(uint8_t (*find)(uint8_t *, bool *), uint8_t slot, uint8_t entry, uint8_t kind,
                                   uint16_t speeds, uint8_t command, uint16_t ret_find, uint16_t ret_start,
                                   uint16_t ret_sound, uint16_t ret_move)
{
    uint8_t to, index, value;
    AxisMove moved;
    ThrowEnd end = { 0 };

    wr8(zRichterObject, slot);
    wr8(zHitSlot, entry);
    if (!find_slot(find, &to, ret_find)) {
        end.slot = slot;
        end.y = to;
        return end;
    }
    start_at_place(kind, slot, to, ret_start);
    if (ret_sound != 0) {
        sound(command, slot, to, ret_sound);
    }
    index = (uint8_t)(rd8(zHitSlot) << 1);
    value = table_byte(speeds, index);
    WR8(OBJ->vx_hi[to], value);
    value = table_byte((uint16_t)(speeds + 1), index);
    WR8(OBJ->vy_hi[to], value);
    jsr_push(ret_move);
    moved = ApplyVelocity(to);
    jsr_pop();
    end.carry = move_carry_shim(moved);
    end.y = to;
    end.slot = rd8(zRichterObject);
    return end;
}

#endif
