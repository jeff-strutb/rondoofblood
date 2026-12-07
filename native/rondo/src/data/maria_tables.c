/*
 * maria_tables.c: the readers of Maria's overlay tables (maria_tables.h), over the tables as the game holds them (maria_data.h,
 * written by tools/tablegen/gen_maria.c). Each table is a typed array whose length is the indices the game can give it; an
 * index past it ends the run with a message, as does the list of an animation the game never starts.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/maria_data.h"
#include "data/maria_tables.h"

#define COUNT(field) (sizeof maria_data.field / sizeof maria_data.field[0])

static void no_element(const char *table, unsigned index)
{
    fprintf(stderr, "rondo: Maria's table %s has no element %u\n", table, index);
    exit(1);
}

/* One reader: `type name(index)` over the field's array, ending the run on an index past it. */
#define READER(type, name, field)                                                                                              \
    type name(unsigned index)                                                                                                  \
    {                                                                                                                          \
        if (index >= COUNT(field))                                                                                             \
            no_element(#field, index);                                                                                         \
        return maria_data.field[index];                                                                                        \
    }

READER(uint8_t, maria_frame_sound_list, animation_sounds)
READER(uint8_t, maria_foot_y, foot_y_by_state)
READER(uint8_t, maria_hit_timer, hit_timers)
READER(uint8_t, maria_crash_kind, crash_kinds)
READER(uint8_t, maria_crash_sound, crash_sounds)
READER(uint8_t, maria_item4_throw, item4_by_state)
READER(uint8_t, maria_ledge_state, ledge_states)
READER(uint8_t, maria_ledge_frame, ledge_frames)
READER(uint8_t, maria_ledge_animation, ledge_animations)
READER(int8_t, maria_ledge_nudge_x, ledge_nudge_x)
READER(int8_t, maria_ledge_nudge_y, ledge_nudge_y)
READER(int8_t, maria_ledge_nudge_x_behind, ledge_nudge_x_behind)
READER(int8_t, maria_ledge_nudge_y_behind, ledge_nudge_y_behind)
READER(int16_t, maria_climb_move_speed_x, climb_move_speeds_x)
READER(int16_t, maria_climb_move_speed_y, climb_move_speeds_y)
READER(uint8_t, maria_climb_pad_a, climb_pads_a)
READER(uint8_t, maria_climb_pad_b, climb_pads_b)
READER(uint8_t, maria_climb_pad_c, climb_pads_c)
READER(uint8_t, maria_climb_turn_pad_a, climb_turn_pads_a)
READER(uint8_t, maria_climb_turn_pad_b, climb_turn_pads_b)
READER(uint8_t, maria_climb_turn_pad_c, climb_turn_pads_c)
READER(uint8_t, maria_climb_turn_animation, climb_turn_animations)
READER(uint8_t, maria_climb_turn_frame, climb_turn_frames)
READER(uint8_t, maria_climb_turn_facing, climb_turn_facings)
READER(uint8_t, maria_climb_turn_state, climb_turn_states)
READER(uint8_t, maria_climb_low_look, climb_low_looks)
READER(uint8_t, maria_climb_facing, climb_facings)
READER(uint8_t, maria_climb_turn_hold_pad, climb_turn_pads)
READER(uint8_t, maria_climb_hold_frame, climb_frames)
READER(uint8_t, maria_climb_hold_animation, climb_work)
READER(int8_t, maria_slide_ahead, slide_ahead)
READER(MariaProbeOffset, maria_probe_offset, probe_offsets)
READER(int8_t, maria_wall_reach, wall_reach)
READER(uint8_t, maria_wall_push_bits, wall_push_bits)
READER(uint8_t, maria_hitbox_number, animation_hitbox_index)
READER(MariaHitbox, maria_hitbox, animation_hitbox)
READER(int8_t, maria_companion_y_offset, companion_y_offsets)
READER(int8_t, maria_companion_x_offset, companion_x_offsets)
READER(MariaSlotPlace, maria_slot_place, slot_places)
READER(uint8_t, maria_slot_place_start, slot_place_by_state)
READER(uint8_t, maria_attack_angle, attack_angles)
/* Indexes 0 and 1 are the table; 2 to 7 are the six bytes after it on the disc (the next routine's code), which the original
   reads for those frames; 8 and up ends the run. */
uint8_t maria_object_frame_for(unsigned index)
{
    if (index < COUNT(frame_by_player_frame))
        return maria_data.frame_by_player_frame[index];
    if (index - COUNT(frame_by_player_frame) < COUNT(frame_by_player_frame_past))
        return maria_data.frame_by_player_frame_past[index - COUNT(frame_by_player_frame)];
    no_element("frame_by_player_frame", index);
    return 0;
}
READER(int16_t, maria_wall_lift, wall_lifts)
READER(int16_t, maria_walk_speed, walk_speeds)
READER(int16_t, maria_fall_drift_speed, fall_drift_speeds)
READER(int16_t, maria_slide_speed, slide_speeds)
READER(int16_t, maria_slide_friction, slide_friction)
READER(int16_t, maria_slide_air_speed, slide_air_speeds)
READER(int16_t, maria_crawl_speed, crawl_speeds)
READER(int16_t, maria_item4_walk_speed, item4_walk_speeds)
READER(int16_t, maria_object_accel_step, object_accel_steps)

/* Her probe columns' offsets: by twice the column plus her facing (a column 0 to 4, a facing 0 or 1). */
int8_t maria_column_across(unsigned column, unsigned facing)
{
    unsigned index = column * 2u + facing;

    if (index >= COUNT(column_offsets))
        no_element("column_offsets", index);
    return maria_data.column_offsets[index];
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
