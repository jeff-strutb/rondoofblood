/*
 * unit_object.c: the units of the object core's small routines (native/rondo/src/object/object.c) against the record's
 * src/rondo/object lifecycle.c, motion.c and spawn.c. Record side only: the native adapters are in unit_object_native.c.
 *
 * Each unit stages junk in every column of the slot (and of its neighbours), so a routine that forgets a field, or touches
 * another slot, is caught; compare_state compares every field of g either side wrote. Registers other than a result's
 * are not compared. The record's routines run through their abi_ wrappers (X is the slot, as the original's callers hold it).
 *
 * To wire in (the harness's, not this session's): `object_units` and `object_unit_count` into harness.h and run.c next to
 * system_units, and this file, unit_object_native.c and native/rondo/src/object/object.c into build.py's lists;
 * object.c includes data/object_tables.h, so build.py also needs data/object_tables.c with a bank binding (the units
 * here never call object_load_record). cases/object/object.cases says what each case must give.
 */
#include "access.h"
#include "harness.h"

void native_object_clear(const uint32_t *in, uint32_t *out);
void native_object_clear_except_place(const uint32_t *in, uint32_t *out);
void native_object_apply_velocity_x(const uint32_t *in, uint32_t *out);
void native_object_apply_velocity_y(const uint32_t *in, uint32_t *out);
void native_object_apply_velocity(const uint32_t *in, uint32_t *out);
void native_object_negate_velocity_x(const uint32_t *in, uint32_t *out);
void native_object_negate_velocity_y(const uint32_t *in, uint32_t *out);
void native_object_copy_place(const uint32_t *in, uint32_t *out);
void native_object_start_at_place(const uint32_t *in, uint32_t *out);
void native_object_find_free_30(const uint32_t *in, uint32_t *out);
void native_object_find_free_20(const uint32_t *in, uint32_t *out);
void native_object_find_free_50(const uint32_t *in, uint32_t *out);

void abi_ClearObject(void);
void abi_ClearObjectExceptPlace(void);
void abi_ApplyVelocityX(void);
void abi_ApplyVelocityY(void);
void abi_ApplyVelocity(void);
void abi_NegateVelocityX(void);
void abi_NegateVelocityY(void);
void abi_CopyObjectPlace(void);
void abi_StartObjectAtPlace(void);
void abi_FindFreeSlotFrom30(void);
void abi_FindFreeSlotFrom20(void);
void abi_FindFreeSlotFrom50(void);

#define SLOTS_MAX 0x57u         /* the table's last slot */

/* Junk in every column of slots slot-1, slot and slot+1 (a non-zero byte that differs by column), so a field a routine
   leaves, and a neighbour it touches, show. */
static void junk_slot(unsigned slot, uint8_t junk)
{
    for (unsigned s = slot > 0 ? slot - 1 : 0; s <= slot + 1 && s <= SLOTS_MAX; s++) {
        uint8_t j = (uint8_t)(junk + 7 * s);

#define COLUMN(field, k) WR8(OBJ->field[s], (uint8_t)(j + (k)))
        COLUMN(kind, 1); COLUMN(state, 2); COLUMN(substate, 3); COLUMN(sprite_set, 4); COLUMN(frame, 5);
        COLUMN(facing_left, 6); COLUMN(sprite_attr, 7); COLUMN(x_hi, 8); COLUMN(x_lo, 9); COLUMN(x_frac, 10);
        COLUMN(y_hi, 11); COLUMN(y_lo, 12); COLUMN(y_frac, 13); COLUMN(vx_hi, 14); COLUMN(vx_lo, 15);
        COLUMN(vy_hi, 16); COLUMN(vy_lo, 17); COLUMN(work_a, 18); COLUMN(scroll_band, 19); COLUMN(hurt_timer, 20);
        COLUMN(sprite_flip, 21); COLUMN(start_arg, 22); COLUMN(event_id, 23); COLUMN(loop_flags, 24); COLUMN(pace, 25);
        COLUMN(hit_status, 26); COLUMN(hit_reaction, 27); COLUMN(hitbox_on, 28); COLUMN(health, 29); COLUMN(work_b, 30);
        COLUMN(work_c, 31); COLUMN(hit_taken, 32); COLUMN(anim_step, 33); COLUMN(anim_timer, 34); COLUMN(work_d, 35);
        COLUMN(work_e, 36); COLUMN(work_f, 37); COLUMN(work_g, 38); COLUMN(work_h, 39); COLUMN(work_i, 40);
        COLUMN(work_j, 41); COLUMN(work_k, 42); COLUMN(work_l, 43); COLUMN(work_m, 44); COLUMN(work_n, 45);
        COLUMN(work_o, 46); COLUMN(work_p, 47); COLUMN(hitbox_dx, 48); COLUMN(hitbox_half_w, 49);
        COLUMN(hitbox_dy, 50); COLUMN(hitbox_half_h, 51); COLUMN(invuln_timer, 52);
#undef COLUMN
        wr8((uint16_t)(OBJ_SAVED_ATTR + s), (uint8_t)(j + 53));    /* the column the typed table does not name */
    }
}

/* ---- emptying ---- */

/* in: the slot, the junk */
static void stage_clear(const uint32_t *in)
{
    junk_slot(in[0], (uint8_t)in[1]);
    cpu.x = (uint8_t)in[0];
}

static const Unit clear_unit = {
    "ClearObject", "ClearObject (0046:1ED), ClearObjectInY (0046:1E7)", "object_clear", 2,
    { { "slot", SLOTS_MAX }, { "junk", 0xFF } }, 0, { 0 }, 1, 0, stage_clear, abi_ClearObject, 0, native_object_clear
};

static const Unit clear_except_place_unit = {
    "ClearObjectExceptPlace", "ClearObjectExceptPlace (0046:20B)", "object_clear_except_place", 2,
    { { "slot", SLOTS_MAX }, { "junk", 0xFF } }, 0, { 0 }, 1, 0, stage_clear, abi_ClearObjectExceptPlace, 0,
    native_object_clear_except_place
};

/* ---- moving ---- */

/* in: the slot, the junk, then one axis's position (high, low, fraction) and velocity (high, low) */
static void stage_move_x(const uint32_t *in)
{
    unsigned slot = in[0];

    junk_slot(slot, (uint8_t)in[1]);
    WR8(OBJ->x_hi[slot], (uint8_t)in[2]);
    WR8(OBJ->x_lo[slot], (uint8_t)in[3]);
    WR8(OBJ->x_frac[slot], (uint8_t)in[4]);
    WR8(OBJ->vx_hi[slot], (uint8_t)in[5]);
    WR8(OBJ->vx_lo[slot], (uint8_t)in[6]);
    cpu.x = (uint8_t)in[0];
}

static void stage_move_y(const uint32_t *in)
{
    unsigned slot = in[0];

    junk_slot(slot, (uint8_t)in[1]);
    WR8(OBJ->y_hi[slot], (uint8_t)in[2]);
    WR8(OBJ->y_lo[slot], (uint8_t)in[3]);
    WR8(OBJ->y_frac[slot], (uint8_t)in[4]);
    WR8(OBJ->vy_hi[slot], (uint8_t)in[5]);
    WR8(OBJ->vy_lo[slot], (uint8_t)in[6]);
    cpu.x = (uint8_t)in[0];
}

/* in: the slot, X's high and low bytes and velocity, Y's low byte and velocity (the other bytes are the staged junk, which
   the single-axis units cover with every byte named) */
static void stage_move_both(const uint32_t *in)
{
    unsigned slot = in[0];

    junk_slot(slot, (uint8_t)(in[0] * 13u));
    WR8(OBJ->x_hi[slot], (uint8_t)in[1]);
    WR8(OBJ->x_lo[slot], (uint8_t)in[2]);
    WR8(OBJ->vx_hi[slot], (uint8_t)in[3]);
    WR8(OBJ->vx_lo[slot], (uint8_t)in[4]);
    WR8(OBJ->y_lo[slot], (uint8_t)in[5]);
    WR8(OBJ->vy_hi[slot], (uint8_t)in[6]);
    WR8(OBJ->vy_lo[slot], (uint8_t)in[7]);
    cpu.x = (uint8_t)in[0];
}

#define MOVE_X_IN \
    { { "slot", SLOTS_MAX }, { "junk", 0xFF }, { "x_hi", 0xFF }, { "x_lo", 0xFF }, { "x_frac", 0xFF }, { "vx_hi", 0xFF }, \
      { "vx_lo", 0xFF } }
#define MOVE_Y_IN \
    { { "slot", SLOTS_MAX }, { "junk", 0xFF }, { "y_hi", 0xFF }, { "y_lo", 0xFF }, { "y_frac", 0xFF }, { "vy_hi", 0xFF }, \
      { "vy_lo", 0xFF } }
#define MOVE_BOTH_IN \
    { { "slot", SLOTS_MAX }, { "x_hi", 0xFF }, { "x_lo", 0xFF }, { "vx_hi", 0xFF }, { "vx_lo", 0xFF }, { "y_lo", 0xFF }, \
      { "vy_hi", 0xFF }, { "vy_lo", 0xFF } }

static const Unit move_x_unit = {
    "ApplyVelocityX", "ApplyVelocityX (0045:61B)", "object_apply_velocity_x", 7, MOVE_X_IN, 0, { 0 }, 1, 0,
    stage_move_x, abi_ApplyVelocityX, 0, native_object_apply_velocity_x
};
static const Unit move_y_unit = {
    "ApplyVelocityY", "ApplyVelocityY (0045:5F6)", "object_apply_velocity_y", 7, MOVE_Y_IN, 0, { 0 }, 1, 0,
    stage_move_y, abi_ApplyVelocityY, 0, native_object_apply_velocity_y
};
static const Unit move_unit = {
    "ApplyVelocity", "ApplyVelocity (0045:5D2)", "object_apply_velocity", 8, MOVE_BOTH_IN, 0, { 0 }, 1, 0,
    stage_move_both, abi_ApplyVelocity, 0, native_object_apply_velocity
};


/* in: the slot, the junk, the velocity's two bytes of each axis */
static void stage_negate(const uint32_t *in)
{
    unsigned slot = in[0];

    junk_slot(slot, (uint8_t)in[1]);
    WR8(OBJ->vx_hi[slot], (uint8_t)in[2]);
    WR8(OBJ->vx_lo[slot], (uint8_t)in[3]);
    WR8(OBJ->vy_hi[slot], (uint8_t)in[4]);
    WR8(OBJ->vy_lo[slot], (uint8_t)in[5]);
    cpu.x = (uint8_t)in[0];
}

#define NEGATE_IN { { "slot", SLOTS_MAX }, { "junk", 0xFF }, { "vx_hi", 0xFF }, { "vx_lo", 0xFF }, { "vy_hi", 0xFF }, { "vy_lo", 0xFF } }

static const Unit negate_x_unit = {
    "NegateVelocityX", "NegateVelocityX (0046:32D)", "object_negate_velocity_x", 6, NEGATE_IN, 0, { 0 }, 1, 0,
    stage_negate, abi_NegateVelocityX, 0, native_object_negate_velocity_x
};
static const Unit negate_y_unit = {
    "NegateVelocityY", "NegateVelocityY (0046:343)", "object_negate_velocity_y", 6, NEGATE_IN, 0, { 0 }, 1, 0,
    stage_negate, abi_NegateVelocityY, 0, native_object_negate_velocity_y
};

/* ---- copying a place ---- */

/* in: the source slot, the destination slot, the junk, the kind */
static void stage_copy_place(const uint32_t *in)
{
    junk_slot(in[0], (uint8_t)in[2]);
    junk_slot(in[1], (uint8_t)(in[2] + 99));
    cpu.x = (uint8_t)in[0];
    cpu.y = (uint8_t)in[1];
    cpu.a = (uint8_t)in[3];
}

#define COPY_IN { { "from", SLOTS_MAX }, { "to", SLOTS_MAX }, { "junk", 0xFF }, { "kind", 0xFF } }

static const Unit copy_place_unit = {
    "CopyObjectPlace", "CopyObjectPlace (0047:15F)", "object_copy_place", 4, COPY_IN, 0, { 0 }, 1, 0,
    stage_copy_place, abi_CopyObjectPlace, 0, native_object_copy_place
};
static const Unit start_at_place_unit = {
    "StartObjectAtPlace", "StartObjectAtPlace (0047:15C)", "object_start_at_place", 4, COPY_IN, 0, { 0 }, 1, 0,
    stage_copy_place, abi_StartObjectAtPlace, 0, native_object_start_at_place
};

/* ---- the free slot ---- */

/* in: the first free slot (every other slot of the range holds a kind), the junk */
static void stage_find_free(const uint32_t *in)
{
    junk_slot(0x20, (uint8_t)in[1]);
    for (unsigned s = 0x10; s < 0x58; s++) {
        WR8(OBJ->kind[s], (uint8_t)(1 + (in[1] + s) % 200));
        WR8(OBJ->state[s], (uint8_t)(in[1] + s));
    }
    if (in[0] < 0x58) {
        for (unsigned s = in[0]; s < 0x58 && s < in[0] + 3; s += 2)
            WR8(OBJ->kind[s], 0);                 /* the first free slot and one after it */
    }
}

/* The slot found, or $FF when there is none (the original leaves the end of the range in Y and C clear). */
static void read_find_free(uint32_t *out)
{
    out[0] = (cpu.p & P_C) != 0 ? cpu.y : 0xFF;
}

#define FIND_IN { { "free", 0x58 }, { "junk", 0xFF } }

static const Unit find_30_unit = {
    "FindFreeSlotFrom30", "FindFreeSlotFrom30 (0047:3C8)", "object_find_free", 2, FIND_IN, 1, { "slot" }, 1, 0,
    stage_find_free, abi_FindFreeSlotFrom30, read_find_free, native_object_find_free_30
};
static const Unit find_20_unit = {
    "FindFreeSlotFrom20", "FindFreeSlotFrom20 (0047:3DB)", "object_find_free", 2, FIND_IN, 1, { "slot" }, 1, 0,
    stage_find_free, abi_FindFreeSlotFrom20, read_find_free, native_object_find_free_20
};
static const Unit find_50_unit = {
    "FindFreeSlotFrom50", "FindFreeSlotFrom50 (0047:3DF)", "object_find_free", 2, FIND_IN, 1, { "slot" }, 1, 0,
    stage_find_free, abi_FindFreeSlotFrom50, read_find_free, native_object_find_free_50
};

/* ---- stage 1's kinds (object/stage1_kinds.c) against the record's overlay at sectors 0259 to 025D ----
   The cases name the stage's sectors resident and the banks mapped (object.cases). A kind that calls the sound driver, the script
   slots or the list channels is not here: the record's routine reaches outside the resident sectors there, which the harness
   reports as a reach, not a result. */

void native_kind_21(const uint32_t *in, uint32_t *out);
void native_kind_22(const uint32_t *in, uint32_t *out);
void native_kind_23(const uint32_t *in, uint32_t *out);
void native_kind_24(const uint32_t *in, uint32_t *out);
void native_kind_26(const uint32_t *in, uint32_t *out);
void native_kind_28(const uint32_t *in, uint32_t *out);
void native_kind_2a(const uint32_t *in, uint32_t *out);
void native_kind_2c(const uint32_t *in, uint32_t *out);
void native_kind_2e(const uint32_t *in, uint32_t *out);
void native_kind_2f(const uint32_t *in, uint32_t *out);
void native_kind_30(const uint32_t *in, uint32_t *out);
void native_kind_31(const uint32_t *in, uint32_t *out);

void abi_LoadRecordPlaceByKind(void);
void abi_LoadRecordThenStepListByKind(void);
void abi_LoadRecordSinkThenStepListByKind(void);
void abi_LoadRecordThenSinkByF3520(void);
void abi_DriftRecordThenMoveWithJitter(void);
void abi_FollowObject19ThenStepListByMode(void);
void abi_JumpByStateTable025C51C(void);
void abi_LoadRecordOrCapPlayerX(void);
void abi_StartAtX120OrApplyVelocity(void);
void abi_LoadRecordFlashByNumberThenMoveOrClear(void);
void abi_LoadRecordRandomLiftThenMoveOrClear(void);
void abi_LoadRecordAtPlayerPlace(void);

#define KIND_SLOT_FIRST 0x30u           /* the slot the kinds are staged in: a free enemy slot above the player's */
#define WATCHED 0x10u                   /* the stage object the kinds follow */

/* A kind's staged slot: junk everywhere, then the kind, its state and the fields the cases name; the random state from the junk. */
static unsigned stage_kind(unsigned slot_in, uint8_t kind, unsigned state, uint8_t junk)
{
    unsigned slot = KIND_SLOT_FIRST + slot_in % 0x20u;

    junk_slot(slot, junk);
    WR8(OBJ->kind[slot], kind);
    WR8(OBJ->state[slot], (uint8_t)state);
    wr8(zRandom0, (uint8_t)(junk + 1));
    wr8(zRandom1, (uint8_t)(junk * 3 + 2));
    wr8(zRandom2, (uint8_t)(junk * 5 + 3));
    wr8(zRandom3, (uint8_t)(junk * 7 + 4));
    cpu.x = (uint8_t)slot;
    cpu.y = 0;
    return slot;
}

/* in: slot, state, start_arg, scroll_band, junk */
static void stage_21(const uint32_t *in)
{
    unsigned slot = stage_kind(in[0], 0x21, in[1], (uint8_t)in[4]);

    WR8(OBJ->start_arg[slot], (uint8_t)in[2]);
    WR8(OBJ->scroll_band[slot], (uint8_t)in[3]);
}

/* in: slot, state, start_arg, work_d, watched state, junk, x_hi */
static void stage_22(const uint32_t *in)
{
    unsigned slot = stage_kind(in[0], 0x22, in[1], (uint8_t)in[5]);

    WR8(OBJ->start_arg[slot], (uint8_t)in[2]);
    WR8(OBJ->work_d[slot], (uint8_t)in[3]);
    WR8(OBJ->state[WATCHED], (uint8_t)in[4]);
    WR8(OBJ->x_hi[slot], (uint8_t)in[6]);
}

/* in: slot, state, start_arg, watched work_e, junk, y_lo */
static void stage_23(const uint32_t *in)
{
    unsigned slot = stage_kind(in[0], 0x23, in[1], (uint8_t)in[4]);

    WR8(OBJ->start_arg[slot], (uint8_t)in[2]);
    WR8(OBJ->work_e[WATCHED], (uint8_t)in[3]);
    WR8(OBJ->y_lo[slot], (uint8_t)in[5]);
}

/* in: slot, state, watched work_e, junk, y_lo */
static void stage_24(const uint32_t *in)
{
    unsigned slot = stage_kind(in[0], 0x24, in[1], (uint8_t)in[3]);

    WR8(OBJ->work_e[WATCHED], (uint8_t)in[2]);
    WR8(OBJ->y_lo[slot], (uint8_t)in[4]);
}

/* in: slot, state, start_arg, work_d, watched state, junk, x_hi, y_hi */
static void stage_26(const uint32_t *in)
{
    unsigned slot = stage_kind(in[0], 0x26, in[1], (uint8_t)in[5]);

    WR8(OBJ->start_arg[slot], (uint8_t)in[2]);
    WR8(OBJ->work_d[slot], (uint8_t)in[3]);
    WR8(OBJ->state[WATCHED], (uint8_t)in[4]);
    WR8(OBJ->x_hi[slot], (uint8_t)in[6]);
    WR8(OBJ->y_hi[slot], (uint8_t)in[7]);
}

/* in: slot, state, followed object's work_i (its mode), work_d, junk */
static void stage_28(const uint32_t *in)
{
    unsigned slot = stage_kind(in[0], 0x28, in[1], (uint8_t)in[4]);

    WR8(OBJ->work_i[0x19], (uint8_t)in[2]);
    WR8(OBJ->work_d[slot], (uint8_t)in[3]);
}

/* in: slot, state, work_d (its number), work_e, junk */
static void stage_2a(const uint32_t *in)
{
    unsigned slot = stage_kind(in[0], 0x2A, in[1], (uint8_t)in[4]);

    WR8(OBJ->work_d[slot], (uint8_t)in[2]);
    WR8(OBJ->work_e[slot], (uint8_t)in[3]);
}

/* in: slot, state, player's x_lo, junk */
static void stage_2c(const uint32_t *in)
{
    stage_kind(in[0], 0x2C, in[1], (uint8_t)in[3]);
    WR8(OBJ->x_lo[0], (uint8_t)in[2]);
}

/* in: slot, state, junk */
static void stage_2e(const uint32_t *in)
{
    stage_kind(in[0], 0x2E, in[1], (uint8_t)in[2]);
}

/* in: slot, state, work_d, junk */
static void stage_2f(const uint32_t *in)
{
    unsigned slot = stage_kind(in[0], 0x2F, in[1], (uint8_t)in[3]);

    WR8(OBJ->work_d[slot], (uint8_t)in[2]);
}

/* in: slot, state, junk */
static void stage_30(const uint32_t *in)
{
    stage_kind(in[0], 0x30, in[1], (uint8_t)in[2]);
}

/* in: slot, state, scroll_band, player's x_lo, player's y_lo, junk */
static void stage_31(const uint32_t *in)
{
    unsigned slot = stage_kind(in[0], 0x31, in[1], (uint8_t)in[5]);

    WR8(OBJ->scroll_band[slot], (uint8_t)in[2]);
    WR8(OBJ->x_lo[0], (uint8_t)in[3]);
    WR8(OBJ->y_lo[0], (uint8_t)in[4]);
}

#define K_SLOT { "slot", 0x1F }
#define K_JUNK { "junk", 0xFF }

#define KIND_UNIT(var, unit_name, tag, native_name, nin_count, stage_fn, abi, native, ...) \
    static const Unit var = { unit_name, tag, native_name, nin_count, { __VA_ARGS__ }, 0, { 0 }, 1, 0, stage_fn, abi, 0, native }

KIND_UNIT(kind_21_unit, "Kind21", "LoadRecordPlaceByKind (025B:148)", "object_kind_21", 5, stage_21,
          abi_LoadRecordPlaceByKind, native_kind_21,
          K_SLOT, { "state", 2 }, { "start_arg", 1 }, { "scroll_band", 0xFF }, K_JUNK);
KIND_UNIT(kind_22_unit, "Kind22", "LoadRecordThenStepListByKind (025B:1BC)", "object_kind_22", 7, stage_22,
          abi_LoadRecordThenStepListByKind, native_kind_22,
          K_SLOT, { "state", 2 }, { "start_arg", 1 }, { "work_d", 3 }, { "watched_state", 7 }, K_JUNK, { "x_hi", 0xFF });
KIND_UNIT(kind_23_unit, "Kind23", "LoadRecordSinkThenStepListByKind (025B:229)", "object_kind_23", 6, stage_23,
          abi_LoadRecordSinkThenStepListByKind, native_kind_23,
          K_SLOT, { "state", 2 }, { "start_arg", 1 }, { "watched_work_e", 0xFF }, K_JUNK, { "y_lo", 0xFF });
KIND_UNIT(kind_24_unit, "Kind24", "LoadRecordThenSinkByF3520 (025B:1A1)", "object_kind_24", 5, stage_24,
          abi_LoadRecordThenSinkByF3520, native_kind_24,
          K_SLOT, { "state", 2 }, { "watched_work_e", 0xFF }, K_JUNK, { "y_lo", 0xFF });
KIND_UNIT(kind_26_unit, "Kind26", "DriftRecordThenMoveWithJitter (025B:308)", "object_kind_26", 8, stage_26,
          abi_DriftRecordThenMoveWithJitter, native_kind_26,
          K_SLOT, { "state", 2 }, { "start_arg", 1 }, { "work_d", 1 }, { "watched_state", 7 }, K_JUNK, { "x_hi", 0xFF },
          { "y_hi", 0xFF });
KIND_UNIT(kind_28_unit, "Kind28", "FollowObject19ThenStepListByMode (025C:5F8)", "object_kind_28", 5, stage_28,
          abi_FollowObject19ThenStepListByMode, native_kind_28,
          K_SLOT, { "state", 2 }, { "mode", 9 }, { "work_d", 9 }, K_JUNK);
KIND_UNIT(kind_2a_unit, "Kind2A", "JumpByStateTable025C51C (025C:51C) and its states", "object_kind_2a", 5, stage_2a,
          abi_JumpByStateTable025C51C, native_kind_2a,
          K_SLOT, { "state", 3 }, { "work_d", 6 }, { "work_e", 0xFF }, K_JUNK);
KIND_UNIT(kind_2c_unit, "Kind2C", "LoadRecordOrCapPlayerX (025A:6BA)", "object_kind_2c", 4, stage_2c,
          abi_LoadRecordOrCapPlayerX, native_kind_2c,
          K_SLOT, { "state", 2 }, { "player_x_lo", 0xFF }, K_JUNK);
KIND_UNIT(kind_2e_unit, "Kind2E", "StartAtX120OrApplyVelocity (025A:6CF)", "object_kind_2e", 3, stage_2e,
          abi_StartAtX120OrApplyVelocity, native_kind_2e,
          K_SLOT, { "state", 2 }, K_JUNK);
KIND_UNIT(kind_2f_unit, "Kind2F", "LoadRecordFlashByNumberThenMoveOrClear (025D:040)", "object_kind_2f", 4, stage_2f,
          abi_LoadRecordFlashByNumberThenMoveOrClear, native_kind_2f,
          K_SLOT, { "state", 2 }, { "work_d", 7 }, K_JUNK);
KIND_UNIT(kind_30_unit, "Kind30", "LoadRecordRandomLiftThenMoveOrClear (025D:0C0)", "object_kind_30", 3, stage_30,
          abi_LoadRecordRandomLiftThenMoveOrClear, native_kind_30,
          K_SLOT, { "state", 2 }, K_JUNK);
KIND_UNIT(kind_31_unit, "Kind31", "LoadRecordAtPlayerPlace (025B:182)", "object_kind_31", 6, stage_31,
          abi_LoadRecordAtPlayerPlace, native_kind_31,
          K_SLOT, { "state", 2 }, { "scroll_band", 0xFF }, { "player_x_lo", 0xFF }, { "player_y_lo", 0xFF }, K_JUNK);

const Unit *const object_units[] = {
    &clear_unit, &clear_except_place_unit, &move_x_unit, &move_y_unit, &move_unit, &negate_x_unit, &negate_y_unit,
    &copy_place_unit, &start_at_place_unit, &find_30_unit, &find_20_unit, &find_50_unit,
    &kind_21_unit, &kind_22_unit, &kind_23_unit, &kind_24_unit, &kind_26_unit, &kind_28_unit, &kind_2a_unit,
    &kind_2c_unit, &kind_2e_unit, &kind_2f_unit, &kind_30_unit, &kind_31_unit
};
const unsigned object_unit_count = sizeof object_units / sizeof object_units[0];
