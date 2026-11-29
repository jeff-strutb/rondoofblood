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

#endif
