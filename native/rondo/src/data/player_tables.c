/*
 * player_tables.c: Richter's tables (player_tables.h), over the tables as the game holds them (player_data.h, written by
 * tools/tablegen/gen_player.c from the player overlay). This file knows no address and no place on the disc: it reads each table
 * as the type it holds, and an index past the array's end (an index the game cannot give; see player_data.h) ends the run.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/player_data.h"
#include "data/player_tables.h"

static void outside(const char *name, unsigned index, unsigned count)
{
    fprintf(stderr, "rondo: Richter's table %s has %u elements, none at %u (tools/tablegen/gen_player.c says which the game gives)\n",
            name, count, index);
    exit(1);
}

#define ELEMENTS(field) (unsigned)(sizeof player_data.field / sizeof player_data.field[0])
#define AT(field, index) player_data.field[(index) < ELEMENTS(field) ? (index) : (outside(#field, (index), ELEMENTS(field)), 0u)]

/* One reader per table: the element `index`, in the table's own type. */
#define TABLE(type, name, field) type name(unsigned index) { return AT(field, index); }
TABLE(uint8_t, player_foot_y, foot_y_by_state)
TABLE(uint8_t, player_turn_state, turn_states)
TABLE(uint8_t, player_whip_animation, whip_animations)
TABLE(uint8_t, player_hurt_from_air_state, hurt_from_air_states)
TABLE(uint8_t, player_hit_invulnerable_frames, hit_invulnerable_frames)
TABLE(uint8_t, player_attack_animation, attack_animations)
TABLE(uint8_t, player_air_attack_animation, air_attack_animations)
TABLE(uint8_t, player_land_attack_animation, land_attack_animations)
TABLE(uint8_t, player_climb_land_attack_animation, climb_land_attack_animations)
TABLE(uint8_t, player_crash_frame_at, crash_frames)
TABLE(uint8_t, player_item_cost, item_costs)
TABLE(uint8_t, player_item_crash_list, item_crash_lists)
TABLE(uint8_t, player_item_crash_script, item_crash_scripts)
TABLE(uint8_t, player_item_third_cost, item_third_costs)
TABLE(uint8_t, player_item_second_cost, item_second_costs)
TABLE(uint8_t, player_item_use_cost, item_use_costs)
TABLE(uint8_t, player_item_use_list, item_use_lists)
TABLE(uint8_t, player_item_use_script, item_use_scripts)
TABLE(uint8_t, player_item_attack, item_attacks)
TABLE(uint8_t, player_air_step3_frame, air_step3_frames)
TABLE(uint8_t, player_air_step3_animation, air_step3_animations)
TABLE(uint8_t, player_climb_land_state, climb_land_states)
TABLE(uint8_t, player_climb_land_frame, climb_land_frames)
TABLE(uint8_t, player_climb_land_animation, climb_land_animations)
TABLE(int8_t, player_climb_land_step_right, climb_land_steps_right)
TABLE(int8_t, player_climb_land_step_left, climb_land_steps_left)
TABLE(int16_t, player_climb_step_speed, climb_step_speeds)
TABLE(uint8_t, player_climb_pad_on, climb_pad_on)
TABLE(uint8_t, player_climb_pad_on_across, climb_pad_on_across)
TABLE(uint8_t, player_climb_pad_on_up_down, climb_pad_on_up_down)
TABLE(uint8_t, player_climb_pad_back, climb_pad_back)
TABLE(uint8_t, player_climb_pad_back_across, climb_pad_back_across)
TABLE(uint8_t, player_climb_pad_back_up_down, climb_pad_back_up_down)
TABLE(uint8_t, player_climb_back_animation, climb_back_animations)
TABLE(uint8_t, player_climb_back_frame, climb_back_frames)
TABLE(uint8_t, player_climb_back_facing, climb_back_facings)
TABLE(uint8_t, player_climb_back_state, climb_back_states)
TABLE(uint8_t, player_climb_animation, climb_animations)
TABLE(uint8_t, player_climb_low_probe, climb_low_probes)
TABLE(uint8_t, player_climb_reach_facing, climb_reach_facings)
TABLE(int8_t, player_climb_pull_step, climb_pull_steps)
TABLE(uint8_t, player_climb_pull_pad, climb_pull_pads)
TABLE(uint8_t, player_crash_end_frame, crash_end_frames)
TABLE(uint8_t, player_crash_end_animation, crash_end_animations)
TABLE(uint8_t, player_climb_step_hurts_as_standing, climb_steps_hurt_as_standing)
TABLE(uint8_t, player_hurt_resume_frame, hurt_resume_frames)
TABLE(uint8_t, player_invincible_script, invincible_scripts)
TABLE(uint8_t, player_invincible_mark, invincible_marks)
TABLE(PlayerProbeOffset, player_probe_offset, probe_offsets)
TABLE(int8_t, player_column_offset_at, column_offsets)
TABLE(int8_t, player_wall_reach, wall_reach)
TABLE(uint8_t, player_wall_push_bit, wall_push_bits)
TABLE(int16_t, player_wall_lift, wall_lifts)
TABLE(int8_t, player_ledge_nudge, ledge_nudge)
TABLE(int8_t, player_ledge_nudge_b, ledge_nudge_b)
TABLE(int16_t, player_walk_speed, walk_speeds)
TABLE(int16_t, player_backstep_speed, backstep_speeds)
TABLE(int16_t, player_jump_speed_x, jump_speeds)
TABLE(int16_t, player_knock_speed, knock_speeds)
TABLE(int16_t, player_fall_drift_speed, fall_drift_speeds)
TABLE(int16_t, player_air_turn_speed, air_turn_speeds)
TABLE(int16_t, player_throw_speed_x, throw_speeds_x)
TABLE(int16_t, player_thrown_land_speed_x, thrown_land_speeds_x)
TABLE(int16_t, player_knock_side_speed_x, knock_speeds_x)
TABLE(int16_t, player_leap_speed, leap_speeds)
TABLE(int16_t, player_object_speed_y, object_speeds_y)
TABLE(int16_t, player_object_speed_x, object_speeds_x)
TABLE(uint8_t, player_animation_sound_list, animation_sounds)
TABLE(uint8_t, player_animation_hitbox_index, animation_hitbox_index)
TABLE(int8_t, player_death_piece_x_offset, death_piece_x_offset)
TABLE(int8_t, player_death_piece_y_offset, death_piece_y_offset)
TABLE(int16_t, player_death_piece_x_speed, death_piece_x_speed)
TABLE(int16_t, player_death_piece_y_speed, death_piece_y_speed)
TABLE(int8_t, player_companion_place_y, companion_place_y)
TABLE(int8_t, player_companion_place_x, companion_place_x)
TABLE(uint8_t, player_charge_pad, charge_pads)
TABLE(uint8_t, player_charge_colour, charge_colours)
/* RichterObjectFlash (@routine 01BD:49F, rondoofblood object/richter_objects.c:396) reads RichterFlashFlags ($C4F9, include/ram.h:760) at the
   byte (count - $0E), and a charged object's count is $0C or more: counts $0C and $0D give 254 and 255, the two bytes before the table. Those
   are the last two entries of the charge colours table, which ends at $C4F8 (gen_player.c: charge_colours, 12 entries from $C4ED). Any other
   index past the table's 12 stops. */
uint8_t player_flash_flags(unsigned index)
{
    const unsigned before = 2u;                  /* the bytes before the table that a charged object's count reaches */
    const unsigned colours = ELEMENTS(charge_colours);

    if (index >= 256u - before && index < 256u)
        return player_data.charge_colours[colours - before + (index - (256u - before))];
    return AT(flash_flags, index);
}
TABLE(uint8_t, player_frame_hitbox, frame_hitboxes)

/* A hitbox is read by its number: the animation hitbox table's own 12 and the objects' table's 31 (player_data.h). */
PlayerHitbox player_animation_hitbox(unsigned hitbox)
{
    return AT(animation_hitbox, hitbox);
}

PlayerHitbox player_object_hitbox_record(unsigned hitbox)
{
    return AT(object_hitboxes, hitbox);
}

PlayerAnimList player_animation_list(unsigned animation)
{
    for (unsigned i = 0; i < player_data.animation_count; i++)
        if (player_data.animations[i].number == animation)
            return player_data.animations[i].list;
    fprintf(stderr, "rondo: Richter has no animation %u (tools/tablegen/gen_player.c names those the game starts)\n", animation);
    exit(1);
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
