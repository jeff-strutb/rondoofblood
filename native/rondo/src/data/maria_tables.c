/*
 * maria_tables.c: the readers of Maria's overlay tables (maria_tables.h), over the tables as the game holds them (maria_data.h,
 * written by tools/tablegen/gen_maria.c). Each table is a typed array whose length is the indices the game can give it; an
 * index past it ends the run with a message, as does the list of an animation the game never starts.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/maria_data.h"
#include "data/maria_tables.h"

enum { MT_WORD_FIRST = 0x100 };

typedef struct ByteTable {
    const uint8_t *at;
    unsigned count;
} ByteTable;
typedef struct WordTable {
    const uint16_t *at;
    unsigned count;
} WordTable;

#define B(table, field) [table] = { maria_data.field, sizeof maria_data.field / sizeof maria_data.field[0] }
#define W(table, field) [table - MT_WORD_FIRST] = { maria_data.field, sizeof maria_data.field / sizeof maria_data.field[0] }

static const ByteTable byte_tables[MT_BYTE_TABLES] = {
    B(MT_FOOT_Y_BY_STATE, foot_y_by_state),
    B(MT_HIT_TIMERS, hit_timers),
    B(MT_CRASH_KINDS, crash_kinds),
    B(MT_CRASH_SOUNDS, crash_sounds),
    B(MT_ITEM4_BY_STATE, item4_by_state),
    B(MT_LEDGE_STATES, ledge_states),
    B(MT_LEDGE_FRAMES, ledge_frames),
    B(MT_LEDGE_ANIMATIONS, ledge_animations),
    B(MT_LEDGE_NUDGE_X, ledge_nudge_x),
    B(MT_LEDGE_NUDGE_Y, ledge_nudge_y),
    B(MT_LEDGE_NUDGE_X_BEHIND, ledge_nudge_x_behind),
    B(MT_LEDGE_NUDGE_Y_BEHIND, ledge_nudge_y_behind),
    B(MT_CLIMB_MOVE_SPEEDS, climb_move_speeds),
    B(MT_CLIMB_PADS_A, climb_pads_a),
    B(MT_CLIMB_PADS_B, climb_pads_b),
    B(MT_CLIMB_PADS_C, climb_pads_c),
    B(MT_CLIMB_TURN_PADS_A, climb_turn_pads_a),
    B(MT_CLIMB_TURN_PADS_B, climb_turn_pads_b),
    B(MT_CLIMB_TURN_PADS_C, climb_turn_pads_c),
    B(MT_CLIMB_TURN_ANIMATIONS, climb_turn_animations),
    B(MT_CLIMB_TURN_FRAMES, climb_turn_frames),
    B(MT_CLIMB_TURN_FACINGS, climb_turn_facings),
    B(MT_CLIMB_TURN_STATES, climb_turn_states),
    B(MT_CLIMB_LOW_LOOKS, climb_low_looks),
    B(MT_CLIMB_FACINGS, climb_facings),
    B(MT_CLIMB_TURN_PADS, climb_turn_pads),
    B(MT_CLIMB_FRAMES, climb_frames),
    B(MT_CLIMB_WORK, climb_work),
    B(MT_SLIDE_AHEAD, slide_ahead),
    B(MT_PROBE_OFFSETS, probe_offsets),
    B(MT_COLUMN_OFFSETS, column_offsets),
    B(MT_WALL_REACH, wall_reach),
    B(MT_WALL_PUSH_BITS, wall_push_bits),
    B(MT_ANIMATION_SOUNDS, animation_sounds),
    B(MT_ANIMATION_HITBOX_INDEX, animation_hitbox_index),
    B(MT_ANIMATION_HITBOX, animation_hitbox),
    B(MT_COMPANION_Y_OFFSETS, companion_y_offsets),
    B(MT_COMPANION_X_OFFSETS, companion_x_offsets),
    B(MT_SLOT_PLACES, slot_places),
    B(MT_SLOT_PLACE_BY_STATE, slot_place_by_state),
    B(MT_ATTACK_ANGLES, attack_angles),
    B(MT_FRAME_BY_PLAYER_FRAME, frame_by_player_frame),
};

static const WordTable word_tables[MT_WORD_TABLES - MT_WORD_FIRST] = {
    W(MT_WALK_SPEEDS, walk_speeds),
    W(MT_FALL_DRIFT_SPEEDS, fall_drift_speeds),
    W(MT_SLIDE_SPEEDS, slide_speeds),
    W(MT_SLIDE_FRICTION, slide_friction),
    W(MT_SLIDE_AIR_SPEEDS, slide_air_speeds),
    W(MT_CRAWL_SPEEDS, crawl_speeds),
    W(MT_ITEM4_WALK_SPEEDS, item4_walk_speeds),
    W(MT_OBJECT_ACCEL_STEPS, object_accel_steps),
    W(MT_WALL_LIFTS, wall_lifts),
};

static void no_element(unsigned table, unsigned index)
{
    fprintf(stderr, "rondo: Maria's table %u has no element %u\n", table, index);
    exit(1);
}

uint8_t maria_table8(MariaTable table, unsigned index)
{
    if (index >= byte_tables[table].count)
        no_element(table, index);
    return byte_tables[table].at[index];
}

uint16_t maria_table16(MariaTable table, unsigned index)
{
    const WordTable *t = &word_tables[table - MT_WORD_FIRST];

    if (index >= t->count)
        no_element(table, index);
    return t->at[index];
}

static MariaAnimationList present(MariaAnimationList list, unsigned count, const char *what, unsigned animation)
{
    if (animation >= count || !list.steps) {
        fprintf(stderr, "rondo: Maria has no %s animation list %u\n", what, animation);
        exit(1);
    }
    return list;
}

MariaAnimationList maria_animation_list(unsigned animation)
{
    return present(animation < MARIA_ANIMATIONS ? maria_data.animations[animation] : (MariaAnimationList){ 0 }, MARIA_ANIMATIONS,
                   "player", animation);
}

MariaAnimationList maria_object_animation_list(unsigned animation)
{
    return present(animation < MARIA_OBJECT_ANIMATIONS ? maria_data.object_animations[animation] : (MariaAnimationList){ 0 },
                   MARIA_OBJECT_ANIMATIONS, "object", animation);
}

/* The list ends with its $FF or $FE record and no read goes past it (maria_input.c and maria_e2_objects.c stop or start over at
   that record); a read past it ends the run. */
MariaAnimationStep maria_animation_step(MariaAnimationList list, unsigned at)
{
    at &= MARIA_ANIMATION_STEPS - 1u;           /* the step doubled in a byte (MariaAnimationPoint) */
    if (at >= list.count) {                     /* an object list past its end record: gen_maria.c proves none is read */
        fprintf(stderr, "rondo: Maria's animation list has no step %u\n", at);
        exit(1);
    }
    return list.steps[at];
}
