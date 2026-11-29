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

#endif
