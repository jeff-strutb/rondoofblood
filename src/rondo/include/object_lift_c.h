/*
 * Framed calls and helpers for the stage 00-05 object files lifted to typed C, beside calls_lift_c.h: each framed
 * call is the JSR (ret the address after it, from the disc's bytes) with the callee's typed C between jsr_push and
 * jsr_pop.
 */
#ifndef RONDO_OBJECT_LIFT_C_H
#define RONDO_OBJECT_LIFT_C_H

#include "calls_lift_c.h"
#include "common_objects.h"

/* JSR SoundIfOnFirstScreen: the command, the object, and the Y it is entered with (pushed and pulled back). */
static inline void sound_on_screen(uint8_t command, uint8_t slot, uint8_t y, uint16_t ret)
{
    jsr_push(ret);
    (void)SoundIfOnFirstScreen(command, slot, y);
    jsr_pop();
}

/* The C ApplyVelocity, ApplyVelocityX or ApplyVelocityY leaves: the carry out of the axis's last add. */
static inline bool move_carry(AxisMove move)
{
    uint32_t added = (uint32_t)(int32_t)move.velocity & 0xFFFFFF;

    return move.before + added > 0xFFFFFF;
}

static inline AxisMove move_both(uint8_t slot, uint16_t ret)
{
    AxisMove m;

    jsr_push(ret);
    m = ApplyVelocity(slot);
    jsr_pop();
    return m;
}

static inline void clear_object(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    ClearObject(slot);
    jsr_pop();
}

static inline Probe probe_terrain(uint8_t request, uint8_t slot, uint8_t column, bool carry, uint16_t ret)
{
    Probe p;

    jsr_push(ret);
    p = ProbeTerrain(request, slot, column, carry);
    jsr_pop();
    return p;
}

static inline void velocity_from_angle(uint8_t angle, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)SetVelocityFromAngle(angle, slot);
    jsr_pop();
}

static inline void copy_place_back(uint8_t from, uint8_t to, uint16_t ret)
{
    jsr_push(ret);
    (void)CopyObjectPlaceBack(from, to);
    jsr_pop();
}

/* The Y LoadObjectRecord leaves (its record's length). */
enum { RECORD_EXIT_Y = 0x0B };

/* JSR MoveAndLand with a probe height of 4: the hits (bit 0 landed, bit 1 walled). */
static inline uint8_t move_and_land(uint8_t slot, uint8_t column, bool carry, uint16_t ret)
{
    Mover m;

    jsr_push(ret);
    m = MoveAndLand(0x04, slot, column, carry);
    jsr_pop();
    return m.hits;
}

/* JSR StopOnLanding with a probe height of 4: true when it landed (its C). */
static inline bool stop_on_landing(uint8_t slot, uint8_t column, bool carry, uint16_t ret)
{
    Mover m;

    jsr_push(ret);
    m = StopOnLanding(0x04, slot, column, carry);
    jsr_pop();
    return (m.hits & 0x01) != 0;
}

/* The C ApplyGravity or ApplyGravityUnlimited leaves: the add's carry, or set at the limit. */
static inline bool gravity_carry(GravityResult g)
{
    return g.gained ? g.carried : true;
}

static inline GravityResult gravity_unlimited(uint8_t slot, uint16_t ret)
{
    GravityResult g;

    jsr_push(ret);
    g = ApplyGravityUnlimited(slot);
    jsr_pop();
    return g;
}

static inline void record_event(uint8_t slot, uint16_t ret)
{
    uint8_t stored, event, byte;

    jsr_push(ret);
    (void)RecordObjectEvent(slot, &stored, &event, &byte);
    jsr_pop();
}

/*
 * JMP (ZeroPage) through a word table by an index the bytes double: the address into zTemp00-01, then the routine
 * there entered as the jump leaves the registers: X the object, Y the doubled index, A the address's high byte (N
 * and Z from it) and C the index's bit 7 (the ASL's).
 */
static inline void jump_by_table(uint16_t table, uint8_t index, uint8_t slot)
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

#endif
