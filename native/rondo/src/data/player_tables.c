/*
 * player_tables.c: Richter's tables (player_tables.h), over the tables as the game holds them (player_data.h, written by
 * tools/tablegen/gen_player.c from the player overlay). This file knows no address and no place on the disc: it maps each table
 * to its array, and an index past the array's end (an index the game cannot give; see player_data.h) ends the run.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/player_data.h"
#include "data/player_tables.h"

typedef struct Bytes {
    const char *name;
    const uint8_t *at;
    unsigned count;
} Bytes;

typedef struct Words {
    const char *name;
    const uint16_t *at;
    unsigned count;
} Words;

#define BYTES(field) { #field, player_data.field, (unsigned)(sizeof player_data.field / sizeof player_data.field[0]) }
#define WORDS(field) BYTES(field)

static const Bytes byte_tables[PT_BYTE_TABLES] = {
    [PT_FOOT_Y_BY_STATE] = BYTES(foot_y_by_state),
    [PT_HIT_INVULNERABLE_FRAMES] = BYTES(hit_invulnerable_frames),
    [PT_ATTACK_ANIMATIONS] = BYTES(attack_animations),
    [PT_LEDGE_NUDGE] = BYTES(ledge_nudge),
    [PT_LEDGE_NUDGE_B] = BYTES(ledge_nudge_b),
    [PT_AIR_STEP3_FRAMES] = BYTES(air_step3_frames),
    [PT_AIR_STEP3_ANIMATIONS] = BYTES(air_step3_animations),
    [PT_AIR_ATTACK_ANIMATIONS] = BYTES(air_attack_animations),
    [PT_LAND_ATTACK_ANIMATIONS] = BYTES(land_attack_animations),
    [PT_CLIMB_LAND_ATTACK_ANIMATIONS] = BYTES(climb_land_attack_animations),
    [PT_CLIMB_LAND_STATES] = BYTES(climb_land_states),
    [PT_CLIMB_LAND_FRAMES] = BYTES(climb_land_frames),
    [PT_CLIMB_LAND_ANIMATIONS] = BYTES(climb_land_animations),
    [PT_CLIMB_LAND_STEPS_RIGHT] = BYTES(climb_land_steps_right),
    [PT_CLIMB_LAND_STEPS_LEFT] = BYTES(climb_land_steps_left),
    [PT_CRASH_FRAMES] = BYTES(crash_frames),
    [PT_CLIMB_STEP_SPEEDS] = BYTES(climb_step_speeds),
    [PT_CLIMB_PAD_ON] = BYTES(climb_pad_on),
    [PT_CLIMB_PAD_ON_ACROSS] = BYTES(climb_pad_on_across),
    [PT_CLIMB_PAD_ON_UP_DOWN] = BYTES(climb_pad_on_up_down),
    [PT_CLIMB_PAD_BACK] = BYTES(climb_pad_back),
    [PT_CLIMB_PAD_BACK_ACROSS] = BYTES(climb_pad_back_across),
    [PT_CLIMB_PAD_BACK_UP_DOWN] = BYTES(climb_pad_back_up_down),
    [PT_CLIMB_BACK_ANIMATIONS] = BYTES(climb_back_animations),
    [PT_CLIMB_BACK_FRAMES] = BYTES(climb_back_frames),
    [PT_CLIMB_BACK_FACINGS] = BYTES(climb_back_facings),
    [PT_CLIMB_BACK_STATES] = BYTES(climb_back_states),
    [PT_CLIMB_ANIMATIONS] = BYTES(climb_animations),
    [PT_CLIMB_LOW_OFFSETS] = BYTES(climb_low_offsets),
    [PT_CLIMB_REACH_FACINGS] = BYTES(climb_reach_facings),
    [PT_CLIMB_PULL_STEPS] = BYTES(climb_pull_steps),
    [PT_CLIMB_PULL_PADS] = BYTES(climb_pull_pads),
    [PT_CRASH_END_FRAMES] = BYTES(crash_end_frames),
    [PT_CRASH_END_ANIMATIONS] = BYTES(crash_end_animations),
    [PT_CLIMB_STEPS_HURT_AS_STANDING] = BYTES(climb_steps_hurt_as_standing),
    [PT_HURT_FROM_AIR_STATES] = BYTES(hurt_from_air_states),
    [PT_HURT_RESUME_FRAMES] = BYTES(hurt_resume_frames),
    [PT_TURN_STATES] = BYTES(turn_states),
    [PT_INVINCIBLE_SCRIPTS] = BYTES(invincible_scripts),
    [PT_INVINCIBLE_MARKS] = BYTES(invincible_marks),
    [PT_PROBE_OFFSETS] = BYTES(probe_offsets),
    [PT_ITEM_COSTS] = BYTES(item_costs),
    [PT_ITEM_CRASH_LISTS] = BYTES(item_crash_lists),
    [PT_ITEM_CRASH_SCRIPTS] = BYTES(item_crash_scripts),
    [PT_ITEM_THIRD_COSTS] = BYTES(item_third_costs),
    [PT_ITEM_SECOND_COSTS] = BYTES(item_second_costs),
    [PT_ITEM_USE_COSTS] = BYTES(item_use_costs),
    [PT_ITEM_USE_LISTS] = BYTES(item_use_lists),
    [PT_ITEM_USE_SCRIPTS] = BYTES(item_use_scripts),
    [PT_ITEM_ATTACKS] = BYTES(item_attacks),
    [PT_COLUMN_OFFSETS] = BYTES(column_offsets),
    [PT_WALL_REACH] = BYTES(wall_reach),
    [PT_WALL_PUSH_BITS] = BYTES(wall_push_bits),
    [PT_ANIMATION_SOUNDS] = BYTES(animation_sounds),
    [PT_ANIMATION_HITBOX_INDEX] = BYTES(animation_hitbox_index),
    [PT_ANIMATION_HITBOX] = BYTES(animation_hitbox),
    [PT_DEATH_PIECE_X_OFFSET] = BYTES(death_piece_x_offset),
    [PT_DEATH_PIECE_Y_OFFSET] = BYTES(death_piece_y_offset),
    [PT_COMPANION_PLACE_Y] = BYTES(companion_place_y),
    [PT_COMPANION_PLACE_X] = BYTES(companion_place_x),
    [PT_WHIP_ANIMATIONS] = BYTES(whip_animations),
    [PT_CHARGE_PADS] = BYTES(charge_pads),
    [PT_FLASH_FLAGS] = BYTES(flash_flags),
    [PT_FRAME_HITBOXES] = BYTES(frame_hitboxes),
    [PT_OBJECT_HITBOXES] = BYTES(object_hitboxes)
};

static const Words word_tables[PT_WORD_TABLES - PT_WALK_SPEEDS] = {
    [PT_WALK_SPEEDS - PT_WALK_SPEEDS] = WORDS(walk_speeds),
    [PT_BACKSTEP_SPEEDS - PT_WALK_SPEEDS] = WORDS(backstep_speeds),
    [PT_JUMP_SPEEDS - PT_WALK_SPEEDS] = WORDS(jump_speeds),
    [PT_KNOCK_SPEEDS - PT_WALK_SPEEDS] = WORDS(knock_speeds),
    [PT_FALL_DRIFT_SPEEDS - PT_WALK_SPEEDS] = WORDS(fall_drift_speeds),
    [PT_AIR_TURN_SPEEDS - PT_WALK_SPEEDS] = WORDS(air_turn_speeds),
    [PT_THROW_SPEEDS_X - PT_WALK_SPEEDS] = WORDS(throw_speeds_x),
    [PT_THROWN_LAND_SPEEDS_X - PT_WALK_SPEEDS] = WORDS(thrown_land_speeds_x),
    [PT_KNOCK_SPEEDS_X - PT_WALK_SPEEDS] = WORDS(knock_speeds_x),
    [PT_LEAP_SPEEDS - PT_WALK_SPEEDS] = WORDS(leap_speeds),
    [PT_OBJECT_SPEEDS_Y - PT_WALK_SPEEDS] = WORDS(object_speeds_y),
    [PT_OBJECT_SPEEDS_X - PT_WALK_SPEEDS] = WORDS(object_speeds_x),
    [PT_DEATH_PIECE_X_SPEED - PT_WALK_SPEEDS] = WORDS(death_piece_x_speed),
    [PT_DEATH_PIECE_Y_SPEED - PT_WALK_SPEEDS] = WORDS(death_piece_y_speed),
    [PT_WALL_LIFTS - PT_WALK_SPEEDS] = WORDS(wall_lifts)
};

static void outside(const char *name, unsigned index, unsigned count)
{
    fprintf(stderr, "rondo: Richter's table %s has %u elements, none at %u (tools/tablegen/gen_player.c says which the game gives)\n",
            name, count, index);
    exit(1);
}

uint8_t player_table8(PlayerTable table, unsigned index)
{
    const Bytes *t = &byte_tables[table];

    if (index >= t->count)
        outside(t->name, index, t->count);
    return t->at[index];
}

uint16_t player_table16(PlayerTable table, unsigned index)
{
    const Words *t = &word_tables[table - PT_WALK_SPEEDS];

    if (index >= t->count)
        outside(t->name, index, t->count);
    return t->at[index];
}

PlayerAnimList player_animation_list(unsigned animation)
{
    PlayerAnimList list = animation < PLAYER_ANIMATIONS ? player_data.animations[animation] : (PlayerAnimList){ 0, 0 };

    if (!list.steps) {
        fprintf(stderr, "rondo: Richter has no animation %u (tools/tablegen/gen_player.c names those the game starts)\n", animation);
        exit(1);
    }
    return list;
}

PlayerAnimStep player_animation_step(PlayerAnimList list, unsigned at)
{
    unsigned step = at & (PLAYER_ANIMATION_STEPS - 1u);         /* the original read it at twice the step, in a byte */

    if (step >= list.count) {
        fprintf(stderr, "rondo: an animation of Richter's has %u steps, none at %u\n", list.count, step);
        exit(1);
    }
    return list.steps[step];
}
