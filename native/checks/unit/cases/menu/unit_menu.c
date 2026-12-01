/*
 * unit_menu.c: the units of the front end's object routines (native/rondo/src/menu/object.c and scene_objects.c)
 * against the record's src/rondo/object (ClearObject, ApplyVelocity, StepObjectFrames) and src/rondo/menu/attract.c
 * (the scene object kinds that touch plain memory only). Record side only: the native adapters are in
 * unit_menu_native.c (the two state headers cannot be included together).
 *
 * Each unit stages the memory the routine reads and writes with junk first (a value in every field it should change or
 * clear), so a routine that forgets one is caught; compare_state compares every field of g either side wrote.
 * Registers other than a result's are not compared (the native routines take arguments and return values).
 * The routines that reach the video, the palette, the card or the sound are not here: cases/menu/NOT_RUN.md.
 *
 * To wire in (the harness's, not this session's): `menu_units` and `menu_unit_count` into harness.h and run.c next to
 * system_units (HAVE_MENU), and this file, unit_menu_native.c, native/rondo/src/menu/object.c,
 * menu/scene_objects.c and menu/menu_unconverted.c into build.py's group lists. cases/menu/menu.cases says what each case
 * must give.
 */
#include "access.h"
#include "harness.h"

void native_clear_object(const uint32_t *in, uint32_t *out);
void native_apply_velocity(const uint32_t *in, uint32_t *out);
void native_step_frames(const uint32_t *in, uint32_t *out);
void native_scene_object(const uint32_t *in, uint32_t *out);

void abi_ClearObject(void);
void abi_ApplyVelocity(void);
void abi_StepObjectFrames(void);
void abi_NudgeScrollIn(void);
void abi_BlinkScrollFlag(void);
void abi_FallAndClear(void);
void abi_DropAndShakeScreen(void);

#define SLOTS_OBJ 88
#define LIST_AT 0x3F00                  /* a place in work RAM that is no field of g: StepObjectFrames' list */

/* ---- the object table ---- */

/* Every column of every slot given a value of its own: a routine that clears or moves must leave what it should. */
static void junk_objects(uint8_t junk)
{
    for (unsigned column = 0; column < 58; column++)
        for (unsigned slot = 0; slot < SLOTS_OBJ; slot++)
            wr8((uint16_t)(0x2750 + column * 0x58 + slot), (uint8_t)(junk + column + slot));
}

static void stage_clear_object(const uint32_t *in)
{
    junk_objects((uint8_t)in[1]);
    cpu.x = (uint8_t)in[0];
}

static const Unit clear_object_unit = {
    "ClearObject", "ClearObject (0046:1ED)", "object_clear", 2,
    { { "slot", SLOTS_OBJ - 1 }, { "junk", 0xFF } }, 0, { 0 }, 1, 0, stage_clear_object, abi_ClearObject, 0,
    native_clear_object
};

/* in: the slot, X velocity, Y velocity, X position, Y position (each a 16 or 24-bit number) */
static void stage_velocity(const uint32_t *in)
{
    unsigned slot = in[0];

    WR8(OBJ->vx_lo[slot], (uint8_t)in[1]);
    WR8(OBJ->vx_hi[slot], (uint8_t)(in[1] >> 8));
    WR8(OBJ->vy_lo[slot], (uint8_t)in[2]);
    WR8(OBJ->vy_hi[slot], (uint8_t)(in[2] >> 8));
    WR8(OBJ->x_frac[slot], (uint8_t)in[3]);
    WR8(OBJ->x_lo[slot], (uint8_t)(in[3] >> 8));
    WR8(OBJ->x_hi[slot], (uint8_t)(in[3] >> 16));
    WR8(OBJ->y_frac[slot], (uint8_t)in[4]);
    WR8(OBJ->y_lo[slot], (uint8_t)(in[4] >> 8));
    WR8(OBJ->y_hi[slot], (uint8_t)(in[4] >> 16));
    cpu.x = (uint8_t)slot;
}

static const Unit velocity_unit = {
    "ApplyVelocity", "ApplyVelocity (0045:5D2)", "object_apply_velocity", 5,
    { { "slot", SLOTS_OBJ - 1 }, { "vx", 0xFFFF }, { "vy", 0xFFFF }, { "x", 0xFFFFFF }, { "y", 0xFFFFFF } },
    0, { 0 }, 1, 0, stage_velocity, abi_ApplyVelocity, 0, native_apply_velocity
};

/* StepObjectFrames: the list is three (hold, frame) pairs, then the end (a hold of 0), packed into two 24-bit inputs
   (the first three bytes and the next three). in: the slot, the step, the timer, the two halves */
static void stage_frames(const uint32_t *in)
{
    unsigned slot = in[0];
    uint8_t bytes[6];

    bytes[0] = (uint8_t)(in[3] >> 16); bytes[1] = (uint8_t)(in[3] >> 8); bytes[2] = (uint8_t)in[3];
    bytes[3] = (uint8_t)(in[4] >> 16); bytes[4] = (uint8_t)(in[4] >> 8); bytes[5] = (uint8_t)in[4];
    for (unsigned i = 0; i < 6; i++)
        wr8((uint16_t)(LIST_AT + i), bytes[i]);
    wr8((uint16_t)(LIST_AT + 6), 0);
    WR8(ZP->temp10, LIST_AT & 0xFF);
    WR8(ZP->temp11, LIST_AT >> 8);
    WR8(OBJ->anim_step[slot], (uint8_t)in[1]);
    WR8(OBJ->anim_timer[slot], (uint8_t)in[2]);
    WR8(OBJ->frame[slot], 0xEE);
    cpu.x = (uint8_t)slot;
}

/* what happened: 0 held, 1 the frame changed, 2 the list ended (A 0) */
static void read_frames(uint32_t *out)
{
    out[0] = cpu.a == 0 ? 2 : ((cpu.p & P_C) != 0 ? 1 : 0);
}

static const Unit frames_unit = {
    "StepObjectFrames", "StepObjectFrames (0047:18A)", "object_step_frames", 5,
    { { "slot", SLOTS_OBJ - 1 }, { "step", 4 }, { "timer", 4 }, { "list_a", 0xFFFFFF }, { "list_b", 0xFFFFFF } },
    1, { "result" }, 1, 0, stage_frames, abi_StepObjectFrames, read_frames, native_step_frames
};

/* ---- the scene objects that touch plain memory only ---- */

/* in: the slot, state, count, scroll X low, scroll Y high, scroll Y low, random (32 bits); the kind is the unit's */
static void stage_scene_common(const uint32_t *in, uint8_t kind)
{
    unsigned slot = in[0];

    WR8(OBJ->kind[slot], kind);
    WR8(OBJ->state[slot], (uint8_t)in[1]);
    WR8(OBJ->work_d[slot], (uint8_t)in[2]);
    WR8(SCROLL->x_lo[0], (uint8_t)in[3]);
    WR8(SCROLL->y_hi[0], (uint8_t)in[4]);
    WR8(SCROLL->y_lo[0], (uint8_t)in[5]);
    WR8(ZP->random0, (uint8_t)in[6]);
    WR8(ZP->random1, (uint8_t)(in[6] >> 8));
    WR8(ZP->random2, (uint8_t)(in[6] >> 16));
    WR8(ZP->random3, (uint8_t)(in[6] >> 24));
    WR8(OBJ->vy_hi[slot], (uint8_t)(in[2] * 3));
    WR8(OBJ->vy_lo[slot], (uint8_t)(in[3] * 5));
    WR8(OBJ->y_frac[slot], (uint8_t)(in[4] * 7));
    WR8(OBJ->y_hi[slot], (uint8_t)(in[5] >> 1));
    WR8(OBJ->y_lo[slot], (uint8_t)(in[5] * 3));
    cpu.x = (uint8_t)slot;
}

static void stage_nudge(const uint32_t *in) { stage_scene_common(in, 5); }
static void stage_blink(const uint32_t *in) { stage_scene_common(in, 19); }
static void stage_fall(const uint32_t *in) { stage_scene_common(in, 8); }
static void stage_shake(const uint32_t *in) { stage_scene_common(in, 6); }

#define SCENE_IN \
    { { "slot", SLOTS_OBJ - 1 }, { "state", 5 }, { "count", 0xFF }, { "scroll_x_lo", 0xFF }, { "scroll_y_hi", 0xFF }, \
      { "scroll_y_lo", 0xFF }, { "random", 0xFFFFFFFFu } }

static const Unit nudge_unit = {
    "NudgeScrollIn", "NudgeScrollIn (00C2:2F0)", "scene object kind 5", 7, SCENE_IN, 0, { 0 }, 1, 0, stage_nudge,
    abi_NudgeScrollIn, 0, native_scene_object
};
static const Unit blink_unit = {
    "BlinkScrollFlag", "BlinkScrollFlag (00C2:26E)", "scene object kind 19", 7, SCENE_IN, 0, { 0 }, 1, 0, stage_blink,
    abi_BlinkScrollFlag, 0, native_scene_object
};
static const Unit fall_unit = {
    "FallAndClear", "FallAndClear (00C2:46A)", "scene object kind 8", 7, SCENE_IN, 0, { 0 }, 1, 0, stage_fall,
    abi_FallAndClear, 0, native_scene_object
};
static const Unit shake_unit = {
    "DropAndShakeScreen", "DropAndShakeScreen (00C2:319)", "scene object kind 6", 7, SCENE_IN, 0, { 0 }, 1, 0, stage_shake,
    abi_DropAndShakeScreen, 0, native_scene_object
};

const Unit *const menu_units[] = {
    &clear_object_unit, &velocity_unit, &frames_unit, &nudge_unit, &blink_unit, &fall_unit, &shake_unit
};
const unsigned menu_unit_count = sizeof menu_units / sizeof menu_units[0];
