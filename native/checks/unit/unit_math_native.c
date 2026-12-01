/*
 * unit_math_native.c: the native side of unit_math.c's units: each takes the case's inputs and gives the native routine's
 * results (native/rondo/src/math/math.c). Only the native headers are included here, never the record's: the two sets
 * of state types share names.
 */
#include <stdint.h>

#include "math/math.h"
#include "system/state.h"

void native_multiply(const uint32_t *in, uint32_t *out)
{
    out[0] = multiply_by_sine_word((uint16_t)in[0], (uint16_t)in[1]);
}

void native_sine(const uint32_t *in, uint32_t *out)
{
    out[0] = scale_by_sine((uint8_t)in[0], (uint16_t)in[1]);
}

void native_cosine(const uint32_t *in, uint32_t *out)
{
    out[0] = scale_by_cosine((uint8_t)in[0], (uint16_t)in[1]);
}

void native_velocity(const uint32_t *in, uint32_t *out)
{
    AngleVelocity v = velocity_from_angle((uint8_t)in[0], (uint16_t)in[1]);

    out[0] = v.x;
    out[1] = v.y;
}

void native_first_quadrant(const uint32_t *in, uint32_t *out)
{
    out[0] = angle_of_first_quadrant((uint16_t)in[0], (uint16_t)in[1]);
}

void native_from_delta(const uint32_t *in, uint32_t *out)
{
    out[0] = angle_from_delta((int16_t)(uint16_t)in[0], (int16_t)(uint16_t)in[1]);
}

void native_between(const uint32_t *in, uint32_t *out)
{
    out[0] = angle_between((uint16_t)in[0], (uint16_t)in[1], (uint16_t)in[2], (uint16_t)in[3]);
}

void native_between_offset(const uint32_t *in, uint32_t *out)
{
    out[0] = angle_between_offset((uint16_t)in[0], (uint16_t)in[1], (uint16_t)in[2], (uint16_t)in[3], (uint16_t)in[5],
                                  (uint16_t)in[6]);
}

void native_turn(const uint32_t *in, uint32_t *out)
{
    out[0] = turn_angle_toward((uint8_t)in[0], (uint8_t)in[1], (uint8_t)in[2]);
}

void native_random(const uint32_t *in, uint32_t *out)
{
    (void)in;
    out[0] = next_random(g.random);
}
