/*
 * math.c: the game's multiply, sine, angle and random-number routines, from src/rondo/math/trig.c.
 */
#include "math/math.h"
#include "data/data.h"

#define PRODUCT_MASK 0xFFFFFFu
#define SINE_WORD_MASK 0x1FFu           /* the nine bits the multiply takes of a sine word */
#define ANGLE_NEGATIVE 0x80u
#define QUARTER_TURN 0x40u
#define HALF_TURN 0x80u

/*
 * @routine 0045:69A MultiplyBySineWord
 * WHAT IT DOES: the 16-bit value times the 9-bit word, as a 24-bit product. Nine rounds of shift and add into a
 * 24-bit sum: each set bit of the word adds the value shifted left by its place, and the sum is kept to 24 bits.
 */
uint32_t multiply_by_sine_word(uint16_t value, uint16_t word)
{
    return ((uint32_t)value * (word & SINE_WORD_MASK)) & PRODUCT_MASK;
}

/*
 * @routine 0045:660 ScaleBySine
 * WHAT IT DOES: scales the value by the sine of the angle: the angle doubled (bit 7 out) indexes the half wave's word;
 * the product is negated, in 24 bits, when bit 7 was set. The result is the product's top two bytes (the 8.8 value; the
 * product's low byte, which no caller reads, is dropped).
 */
int16_t scale_by_sine(uint8_t angle, uint16_t value)
{
    uint32_t product = multiply_by_sine_word(value, sine_word(angle & 0x7Fu));

    if (angle & ANGLE_NEGATIVE)
        product = (0u - product) & PRODUCT_MASK;
    return (int16_t)(uint16_t)(product >> 8);
}

/*
 * @routine 0045:65D ScaleByCosine
 * WHAT IT DOES: the sine of the angle a quarter turn on.
 */
int16_t scale_by_cosine(uint8_t angle, uint16_t value)
{
    return scale_by_sine((uint8_t)(angle + QUARTER_TURN), value);
}

/*
 * @routine 0045:640 SetVelocityFromAngle
 * WHAT IT DOES: the X velocity is the speed times the cosine and the Y velocity the speed times the sine, each the
 * top two bytes of the 24-bit product (8.8).
 */
AngleVelocity velocity_from_angle(uint8_t angle, uint16_t speed)
{
    AngleVelocity v;

    v.x = (uint16_t)scale_by_cosine(angle, speed);
    v.y = (uint16_t)scale_by_sine(angle, speed);
    return v;
}

/*
 * @routine 0046:0B8 AngleOfFirstQuadrant
 * WHAT IT DOES: the angle of a vector with both axes positive. Both axes shift down together until the larger fits a
 * byte (at least one shift when either high byte is set), then until both fit four bits; the two four-bit values
 * index the arctangent table.
 */
uint8_t angle_of_first_quadrant(uint16_t across, uint16_t up)
{
    uint8_t high_bits = (uint8_t)((across >> 8) | (up >> 8));
    uint8_t low_bits;
    uint8_t x, y;

    if (high_bits != 0) {
        do {
            across >>= 1;
            up >>= 1;
            high_bits >>= 1;
        } while (high_bits != 0);
    }
    x = (uint8_t)across;
    y = (uint8_t)up;
    low_bits = (uint8_t)(x | y);
    while ((low_bits & 0xF0u) != 0) {
        x >>= 1;
        y >>= 1;
        low_bits >>= 1;
    }
    return arctangent(y, x);
}

/*
 * @routine 0046:04F AngleFromDelta
 * WHAT IT DOES: the angle of a vector from its signed 16-bit axes: the negative axes are negated, the first quarter's
 * angle found, and the signs fold it into its quarter (across negative, up positive: $81 less the angle; both
 * negative: the angle plus $80; across positive, up negative: 1 less the angle, in bytes).
 */
uint8_t angle_from_delta(int16_t across, int16_t up)
{
    uint16_t x = (uint16_t)across, y = (uint16_t)up;
    uint8_t angle;

    if ((y & 0x8000u) == 0) {
        if ((x & 0x8000u) == 0)
            return angle_of_first_quadrant(x, y);
        angle = angle_of_first_quadrant((uint16_t)(0u - x), y);
        return (uint8_t)(0x81u - angle);         /* $81 less the angle, in a byte (the original: complement of angle - $80, plus 2) */
    }
    if ((x & 0x8000u) == 0) {
        angle = angle_of_first_quadrant(x, (uint16_t)(0u - y));
        return (uint8_t)(1u - angle);            /* 1 less the angle, in a byte (the original: complement of the angle, plus 2) */
    }
    angle = angle_of_first_quadrant((uint16_t)(0u - x), (uint16_t)(0u - y));
    return (uint8_t)(angle + HALF_TURN);
}

/*
 * @routine 0046:02D AngleToPlayer
 * @routine 0045:7CF AngleToPoint
 * WHAT IT DOES: the angle from one place to another: the target's coordinates less the source's, each axis 16 bits,
 * then AngleFromDelta. (The two routines differ only in where the target is held.)
 */
uint8_t angle_between(uint16_t from_x, uint16_t from_y, uint16_t to_x, uint16_t to_y)
{
    return angle_from_delta((int16_t)(uint16_t)(to_x - from_x), (int16_t)(uint16_t)(to_y - from_y));
}

/*
 * @routine 0045:7EF AngleToPlayerOffset
 * WHAT IT DOES: as angle_between, with an offset added to the difference before the angle is taken.
 */
uint8_t angle_between_offset(uint16_t from_x, uint16_t from_y, uint16_t to_x, uint16_t to_y, int16_t offset_x,
                             int16_t offset_y)
{
    return angle_from_delta((int16_t)(uint16_t)(to_x - from_x + offset_x),
                            (int16_t)(uint16_t)(to_y - from_y + offset_y));
}

/*
 * @routine 0046:2D2 TurnAngleToward
 * WHAT IT DOES: turns an angle one step toward a target the short way round. Equal angles stay. Otherwise it compares
 * them in the half of the circle the angle lies in (a half turn decides which way is shorter) and subtracts or adds
 * the step; nothing clamps it.
 */
uint8_t turn_angle_toward(uint8_t now, uint8_t target, uint8_t step)
{
    int down;

    if (now == target)
        return now;
    if (now & HALF_TURN) {
        down = now < target ? 0 : (uint8_t)(now - HALF_TURN) < target;
    } else {
        down = now >= target ? 1 : (uint8_t)(now + HALF_TURN) < target;
    }
    return down ? (uint8_t)(now - step) : (uint8_t)(now + step);
}

/*
 * @routine 0046:29A NextRandom
 * WHAT IT DOES: steps the game's generator and returns its top byte. Each byte is added into those above it with the
 * carry running between some of the adds (in the order below), then the 32-bit state is incremented.
 */
uint8_t next_random(uint32_t *state)
{
    *state = *state * 0x01010101u + 1u;
    return (uint8_t)(*state >> 24);
}

/* The state is one 32-bit number, as the original's four bytes read low byte first. The reference (math/trig.c NextRandom, lines 592-641) steps
   it as state * $01010101 + 1 (its own HOW line) and leaves the carry of its last add (the top byte plus the low byte with the carry of the
   add before) as the routine's result. That carry is the original's observable, kept as the reference's chain of byte adds gives it: the
   adds of b+c, c+d and the third byte's carry run into the top byte's, which wraps first and then takes d and the third byte's carry.
   No whole-value form of that chain is given by the reference, so it is read through its bytes here. */
bool next_random_carries(uint32_t state)
{
    uint32_t a = state >> 24, b = (state >> 16) & 0xFFu, c = (state >> 8) & 0xFFu, d = state & 0xFFu;
    uint32_t carry_bc = (b + c) >> 8;
    uint32_t carry_cd = (c + d) >> 8;
    uint32_t carry_third = (((b + c) & 0xFFu) + d + carry_cd) >> 8;

    return (((a + b + c + carry_bc) & 0xFFu) + d + carry_third) > 0xFFu;
}

uint8_t random_second_byte(uint32_t state) { return (uint8_t)(state >> 8); }
uint8_t random_third_byte(uint32_t state) { return (uint8_t)(state >> 16); }
