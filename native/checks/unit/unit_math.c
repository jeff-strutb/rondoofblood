/*
 * unit_math.c: the units of stage 3's math (native/rondo/src/math/math.c) against the record's src/rondo/math/trig.c.
 *
 * Each unit is one routine of the record and its native form. The record's side is staged and read by the record's own
 * names (ZP->temp00, OBJ->x_lo[slot]: access.h), exactly as the routine's header gives its entry and exit; the native
 * side is given the same values as arguments and returns its result. What is compared is what the routine is for: the
 * product or velocity it leaves, the angle it returns in A, and for NextRandom the generator's state in `g` through
 * state_fields.csv. What is not compared, and why: the registers the record leaves other than A (flags, X, Y: the native
 * routine returns a value, not a machine state) and the scratch bytes it clobbers (zTemp10-12, zMultiplierLo-Hi,
 * zTemp00-03 after the shifts: none of them is a field of `g`, so nothing native reads them).
 *
 * Both sides read the sine and arctangent from the same disc bytes (sectors 45 and 46 on track 02): the record through
 * its bank 69, the native through data/ and the shim's kernel blocks (npce_shim.c).
 */
#include <string.h>

#include "access.h"
#include "harness.h"
#include "math/math.h"
#include "system/state.h"

void abi_MultiplyBySineWord(void);
void abi_ScaleBySine(void);
void abi_ScaleByCosine(void);
void abi_SetVelocityFromAngle(void);
void abi_AngleOfFirstQuadrant(void);
void abi_AngleFromDelta(void);
void abi_AngleToPlayer(void);
void abi_AngleToPoint(void);
void abi_AngleToPlayerOffset(void);
void abi_TurnAngleToward(void);
void abi_NextRandom(void);

#define LOW8(v) ((uint8_t)(v))
#define HIGH8(v) ((uint8_t)((v) >> 8))

static void put16(uint16_t lo_addr, uint16_t value)
{
    wr8(lo_addr, LOW8(value));
    wr8((uint16_t)(lo_addr + 1), HIGH8(value));
}

static uint32_t product(void)
{
    return (uint32_t)RD8(ZP->product.lo) | ((uint32_t)RD8(ZP->product.mid) << 8) | ((uint32_t)RD8(ZP->product.hi) << 16);
}

/* ---- MultiplyBySineWord: in 0 the value, 1 the word ---- */

static void stage_multiply(const uint32_t *in)
{
    WR8(ZP->temp00, LOW8(in[0]));
    WR8(ZP->temp01, HIGH8(in[0]));
    WR8(ZP->multiplier.lo, LOW8(in[1]));
    WR8(ZP->multiplier.hi, HIGH8(in[1]));
}

static void read_product(uint32_t *out)
{
    out[0] = product();
}

static void native_multiply(const uint32_t *in, uint32_t *out)
{
    out[0] = multiply_by_sine_word((uint16_t)in[0], (uint16_t)in[1]);
}

static const Unit multiply_unit = {
    "MultiplyBySineWord", "MultiplyBySineWord (0045:69A)", "multiply_by_sine_word", 2,
    { { "value", 0xFFFF }, { "word", 0xFFFF } }, 1, { "product" }, 0, 0,
    stage_multiply, abi_MultiplyBySineWord, read_product, native_multiply
};

/* ---- ScaleBySine and ScaleByCosine: in 0 the angle, 1 the value ---- */

static void stage_scale(const uint32_t *in)
{
    cpu.a = (uint8_t)in[0];
    WR8(ZP->temp00, LOW8(in[1]));
    WR8(ZP->temp01, HIGH8(in[1]));
}

static void native_sine(const uint32_t *in, uint32_t *out)
{
    out[0] = scale_by_sine((uint8_t)in[0], (uint16_t)in[1]);
}

static void native_cosine(const uint32_t *in, uint32_t *out)
{
    out[0] = scale_by_cosine((uint8_t)in[0], (uint16_t)in[1]);
}

static const Unit sine_unit = {
    "ScaleBySine", "ScaleBySine (0045:660)", "scale_by_sine", 2,
    { { "angle", 0xFF }, { "value", 0xFFFF } }, 1, { "product" }, 0, 0,
    stage_scale, abi_ScaleBySine, read_product, native_sine
};

static const Unit cosine_unit = {
    "ScaleByCosine", "ScaleByCosine (0045:65D)", "scale_by_cosine", 2,
    { { "angle", 0xFF }, { "value", 0xFFFF } }, 1, { "product" }, 0, 0,
    stage_scale, abi_ScaleByCosine, read_product, native_cosine
};

/* ---- SetVelocityFromAngle: in 0 the angle, 1 the speed, 2 the object less one (slots 1 to 87) ---- */

static uint8_t velocity_slot;                   /* the staged object, kept here: X is not read back */

static void stage_velocity(const uint32_t *in)
{
    velocity_slot = (uint8_t)(in[2] + 1);
    cpu.a = (uint8_t)in[0];
    cpu.x = velocity_slot;
    WR8(ZP->temp00, LOW8(in[1]));
    WR8(ZP->temp01, HIGH8(in[1]));
}

static void read_velocity(uint32_t *out)
{
    uint8_t slot = velocity_slot;

    out[0] = (uint32_t)RD8(OBJ->vx_lo[slot]) | ((uint32_t)RD8(OBJ->vx_hi[slot]) << 8);
    out[1] = (uint32_t)RD8(OBJ->vy_lo[slot]) | ((uint32_t)RD8(OBJ->vy_hi[slot]) << 8);
}

static void native_velocity(const uint32_t *in, uint32_t *out)
{
    AngleVelocity v = velocity_from_angle((uint8_t)in[0], (uint16_t)in[1]);

    out[0] = v.x;
    out[1] = v.y;
}

static const Unit velocity_unit = {
    "SetVelocityFromAngle", "SetVelocityFromAngle (0045:640)", "velocity_from_angle", 3,
    { { "angle", 0xFF }, { "speed", 0xFFFF }, { "slot", 86 } }, 2, { "vx", "vy" }, 0, 0,
    stage_velocity, abi_SetVelocityFromAngle, read_velocity, native_velocity
};

/* ---- the angle routines: the result is A ---- */

static void read_angle(uint32_t *out)
{
    out[0] = cpu.a;
}

/* AngleOfFirstQuadrant and AngleFromDelta: in 0 across, 1 up (zTemp00-01 and zTemp02-03) */
static void stage_axes(const uint32_t *in)
{
    WR8(ZP->temp00, LOW8(in[0]));
    WR8(ZP->temp01, HIGH8(in[0]));
    WR8(ZP->temp02, LOW8(in[1]));
    WR8(ZP->temp03, HIGH8(in[1]));
}

static void native_first_quadrant(const uint32_t *in, uint32_t *out)
{
    out[0] = angle_of_first_quadrant((uint16_t)in[0], (uint16_t)in[1]);
}

static void native_from_delta(const uint32_t *in, uint32_t *out)
{
    out[0] = angle_from_delta((int16_t)(uint16_t)in[0], (int16_t)(uint16_t)in[1]);
}

static const Unit first_quadrant_unit = {
    "AngleOfFirstQuadrant", "AngleOfFirstQuadrant (0046:0B8)", "angle_of_first_quadrant", 2,
    { { "across", 0xFFFF }, { "up", 0xFFFF } }, 1, { "angle" }, 0, 0,
    stage_axes, abi_AngleOfFirstQuadrant, read_angle, native_first_quadrant
};

static const Unit from_delta_unit = {
    "AngleFromDelta", "AngleFromDelta (0046:04F)", "angle_from_delta", 2,
    { { "across", 0xFFFF }, { "up", 0xFFFF } }, 1, { "angle" }, 0, 0,
    stage_axes, abi_AngleFromDelta, read_angle, native_from_delta
};

/* AngleToPlayer, AngleToPoint, AngleToPlayerOffset: object slot 0 is the player, the object is slots 1 to 87
   (the unit's input `slot` is the object less one: slot 0 would be the player twice). In: 0 the object's x, 1 its y,
   2 and 3 the player's (or the point's) x and y, 4 the slot; AngleToPlayerOffset also 5 and 6 the offset's x and y. */
static void put_object(const uint32_t *in)
{
    uint8_t slot = (uint8_t)(in[4] + 1);

    WR8(OBJ->x_lo[slot], LOW8(in[0]));
    WR8(OBJ->x_hi[slot], HIGH8(in[0]));
    WR8(OBJ->y_lo[slot], LOW8(in[1]));
    WR8(OBJ->y_hi[slot], HIGH8(in[1]));
    cpu.x = slot;
}

static void stage_to_player(const uint32_t *in)
{
    put_object(in);
    WR8(OBJ->x_lo[0], LOW8(in[2]));
    WR8(OBJ->x_hi[0], HIGH8(in[2]));
    WR8(OBJ->y_lo[0], LOW8(in[3]));
    WR8(OBJ->y_hi[0], HIGH8(in[3]));
}

static void stage_to_point(const uint32_t *in)
{
    put_object(in);
    WR8(ZP->temp08, LOW8(in[2]));
    WR8(ZP->temp09, HIGH8(in[2]));
    WR8(ZP->temp0_a, LOW8(in[3]));
    WR8(ZP->temp0_b, HIGH8(in[3]));
}

static void stage_to_player_offset(const uint32_t *in)
{
    stage_to_player(in);
    WR8(ZP->temp08, LOW8(in[5]));
    WR8(ZP->temp09, HIGH8(in[5]));
    WR8(ZP->temp0_a, LOW8(in[6]));
    WR8(ZP->temp0_b, HIGH8(in[6]));
}

static void native_between(const uint32_t *in, uint32_t *out)
{
    out[0] = angle_between((uint16_t)in[0], (uint16_t)in[1], (uint16_t)in[2], (uint16_t)in[3]);
}

static void native_between_offset(const uint32_t *in, uint32_t *out)
{
    out[0] = angle_between_offset((uint16_t)in[0], (uint16_t)in[1], (uint16_t)in[2], (uint16_t)in[3], (uint16_t)in[5],
                                  (uint16_t)in[6]);
}

static const Unit to_player_unit = {
    "AngleToPlayer", "AngleToPlayer (0046:02D)", "angle_between", 5,
    { { "x", 0xFFFF }, { "y", 0xFFFF }, { "player_x", 0xFFFF }, { "player_y", 0xFFFF }, { "slot", 86 } }, 1, { "angle" },
    0, 0, stage_to_player, abi_AngleToPlayer, read_angle, native_between
};

static const Unit to_point_unit = {
    "AngleToPoint", "AngleToPoint (0045:7CF)", "angle_between", 5,
    { { "x", 0xFFFF }, { "y", 0xFFFF }, { "point_x", 0xFFFF }, { "point_y", 0xFFFF }, { "slot", 86 } }, 1, { "angle" },
    0, 0, stage_to_point, abi_AngleToPoint, read_angle, native_between
};

static const Unit to_player_offset_unit = {
    "AngleToPlayerOffset", "AngleToPlayerOffset (0045:7EF)", "angle_between_offset", 7,
    { { "x", 0xFFFF }, { "y", 0xFFFF }, { "player_x", 0xFFFF }, { "player_y", 0xFFFF }, { "slot", 86 },
      { "offset_x", 0xFFFF }, { "offset_y", 0xFFFF } }, 1, { "angle" },
    0, 0, stage_to_player_offset, abi_AngleToPlayerOffset, read_angle, native_between_offset
};

/* ---- TurnAngleToward: in 0 the current angle (zTemp01), 1 the target (zTemp02), 2 the step (zTemp00) ---- */

static void stage_turn(const uint32_t *in)
{
    WR8(ZP->temp01, (uint8_t)in[0]);
    WR8(ZP->temp02, (uint8_t)in[1]);
    WR8(ZP->temp00, (uint8_t)in[2]);
}

static void native_turn(const uint32_t *in, uint32_t *out)
{
    out[0] = turn_angle_toward((uint8_t)in[0], (uint8_t)in[1], (uint8_t)in[2]);
}

static const Unit turn_unit = {
    "TurnAngleToward", "TurnAngleToward (0046:2D2)", "turn_angle_toward", 3,
    { { "now", 0xFF }, { "target", 0xFF }, { "step", 0xFF } }, 1, { "angle" }, 0, 0,
    stage_turn, abi_TurnAngleToward, read_angle, native_turn
};

/* ---- NextRandom: in 0 to 3 the generator's four bytes, low first. Compared through `g` and state_fields.csv: the
   record's memory is mapped into g, next_random steps g.random, and g is mapped back; every field of the map is then
   compared with the record's. The byte returned is A. ---- */

static void stage_random(const uint32_t *in)
{
    WR8(ZP->random0, (uint8_t)in[0]);
    WR8(ZP->random1, (uint8_t)in[1]);
    WR8(ZP->random2, (uint8_t)in[2]);
    WR8(ZP->random3, (uint8_t)in[3]);
}

static void native_random(const uint32_t *in, uint32_t *out)
{
    (void)in;
    out[0] = next_random(g.random);
}

static const Unit random_unit = {
    "NextRandom", "NextRandom (0046:29A)", "next_random", 4,
    { { "r0", 0xFF }, { "r1", 0xFF }, { "r2", 0xFF }, { "r3", 0xFF } }, 1, { "byte" }, 1, 0,
    stage_random, abi_NextRandom, read_angle, native_random
};

const Unit *const math_units[] = {
    &multiply_unit, &sine_unit, &cosine_unit, &velocity_unit, &first_quadrant_unit, &from_delta_unit,
    &to_player_unit, &to_point_unit, &to_player_offset_unit, &turn_unit, &random_unit
};
const unsigned math_unit_count = sizeof math_units / sizeof math_units[0];
