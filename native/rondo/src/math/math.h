/*
 * math.h: the game's multiply, sine, angle and random-number routines as plain C (src/rondo/math/trig.c). Angles are
 * 256 to the turn, as the original's. Each function is the routine's result for its inputs, with the values passed and
 * returned and nothing held in memory between calls.
 */
#ifndef RONDO_MATH_H
#define RONDO_MATH_H

#include <stdbool.h>
#include <stdint.h>

/* MultiplyBySineWord: `value` times the low nine bits of `word` (a sine as 8.8), as the 24-bit product the original
   keeps (the part past 24 bits is lost). */
uint32_t multiply_by_sine_word(uint16_t value, uint16_t word);

/* ScaleBySine and ScaleByCosine: `value` scaled by the sine (cosine) of `angle`: the top two bytes of the original's 24-bit
   two's-complement product, as the signed 8.8 result (its whole part is the product's top byte: step_whole). The angle's bit 7
   makes it negative. */
int16_t scale_by_sine(uint8_t angle, uint16_t value);
int16_t scale_by_cosine(uint8_t angle, uint16_t value);

/* SetVelocityFromAngle: the 8.8 velocity (x: speed times cosine, y: speed times sine) of `speed` along `angle`. */
typedef struct AngleVelocity {
    uint16_t x, y;
} AngleVelocity;
AngleVelocity velocity_from_angle(uint8_t angle, uint16_t speed);

/* AngleOfFirstQuadrant: the angle (0 to 63) of a vector whose axes are both positive. */
uint8_t angle_of_first_quadrant(uint16_t across, uint16_t up);
/* AngleFromDelta: the angle of a vector from its signed axes. */
uint8_t angle_from_delta(int16_t across, int16_t up);
/* AngleToPlayer and AngleToPoint: the angle from one place to another (16-bit coordinates). */
uint8_t angle_between(uint16_t from_x, uint16_t from_y, uint16_t to_x, uint16_t to_y);
/* AngleToPlayerOffset: the angle from (from_x, from_y) to the point offset from (to_x, to_y). */
uint8_t angle_between_offset(uint16_t from_x, uint16_t from_y, uint16_t to_x, uint16_t to_y, int16_t offset_x,
                             int16_t offset_y);

/* TurnAngleToward: `now` turned one `step` toward `target` the short way round. A step can overshoot: nothing clamps it. */
uint8_t turn_angle_toward(uint8_t now, uint8_t target, uint8_t step);

/* NextRandom: steps the generator (a 32-bit number, the original's four bytes low first) and returns the next byte (the top byte after the step).
   Called as next_random(&g.random). */
uint8_t next_random(uint32_t *state);
/* The carry NextRandom leaves (the carry out of its last add) for the generator in `state`, as it is before the step: true when that add
   passes $FF. */
bool next_random_carries(uint32_t state);
/* The generator's second and third bytes (the original's zRandom1 and zRandom2) as the last step left them; next_random returns the
   fourth. */
uint8_t random_second_byte(uint32_t state);
uint8_t random_third_byte(uint32_t state);

#endif
