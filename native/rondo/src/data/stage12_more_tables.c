/*
 * stage12_more_tables.c: the readers of stage 12's objects' overlay tables (stage12_more_tables.h), over the tables as the game holds
 * them (stage12_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it took
 * one, a word table by twice the index in a byte, so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage12_data.h"
#include "data/stage12_more_tables.h"

#define D stage12_more_data

/* An index a table has no entry for: one the code does not give (tools/tablegen gen_stage12.c names each table's domain). */
static unsigned within(unsigned index, unsigned count, const char *what)
{
    if (index >= count) {
        fprintf(stderr, "rondo: %s: index %u, the table has %u entries\n", what, index, count);
        exit(1);
    }
    return index;
}

/* ---- kind $23 ---- */
FrameList stage12_arena_hold_list(void) { return D.arena_hold_list; }
FrameList stage12_arena_shoot_list(void) { return D.arena_shoot_list; }

/* ---- kind $25 ---- */
uint8_t stage12_toss_count(unsigned entry) { return D.toss_counts[within(entry, STAGE12_TOSS_ENTRIES, "stage12_toss_count")]; }
int16_t stage12_toss_vx(unsigned entry) { return D.toss_speeds[within(entry, STAGE12_TOSS_ENTRIES, "stage12_toss_vx")].vx; }
int16_t stage12_toss_vy(unsigned entry) { return D.toss_speeds[within(entry, STAGE12_TOSS_ENTRIES, "stage12_toss_vy")].vy; }

/* ---- kind $27 ---- */
uint8_t stage12_rush_adpcm(unsigned boss) { return D.rush_adpcm[within(boss, STAGE12_RUSH_ADPCM, "stage12_rush_adpcm")]; }
uint8_t stage12_rush_kind(unsigned boss) { return D.rush_kinds[within(boss, STAGE12_RUSH_BOSSES, "stage12_rush_kind")]; }
uint8_t stage12_rush_script(unsigned boss) { return D.rush_scripts[within(boss, STAGE12_RUSH_BOSSES, "stage12_rush_script")]; }

/* ---- kind $28 ---- */
FrameList stage12_boss_flash_list(void) { return D.boss_flash_list; }
FrameList stage12_boss_spawn_list(void) { return D.boss_spawn_list; }
FrameList stage12_boss_box_list(void) { return D.boss_box_list; }
FrameList stage12_boss_move_list(void) { return D.boss_move_list; }
FrameList stage12_boss_end_list(void) { return D.boss_end_list; }
uint8_t stage12_boss_flicker_mask(unsigned sixteenth) { return D.boss_flicker_masks[within(sixteenth, STAGE12_FLICKER_MASKS, "stage12_boss_flicker_mask")]; }
uint16_t stage12_boss_point_x(unsigned pick) { return D.boss_points[within(pick, STAGE12_BOSS_POINTS, "stage12_boss_point_x")].x; }
uint16_t stage12_boss_point_y(unsigned pick) { return D.boss_points[within(pick, STAGE12_BOSS_POINTS, "stage12_boss_point_y")].y; }
uint8_t stage12_boss_rate(unsigned pick) { return D.boss_rates[within(pick, STAGE12_BOSS_RATES, "stage12_boss_rate")]; }
uint8_t stage12_boss_cycle(unsigned place) { return D.boss_cycle[within(place, STAGE12_CYCLE_PLACES, "stage12_boss_cycle")]; }
uint8_t stage12_boss_throw_count(unsigned entry) { return D.boss_throw_counts[within(entry, STAGE12_THROW_ENTRIES, "stage12_boss_throw_count")]; }
int16_t stage12_boss_throw_vx(unsigned entry) { return D.boss_throw_speeds[within(entry, STAGE12_THROW_ENTRIES, "stage12_boss_throw_vx")].vx; }
int16_t stage12_boss_throw_vy(unsigned entry) { return D.boss_throw_speeds[within(entry, STAGE12_THROW_ENTRIES, "stage12_boss_throw_vy")].vy; }

/* ---- kind $2A ---- */
uint8_t stage12_debris_wait(unsigned number) { return D.debris_waits[within(number, STAGE12_DEBRIS, "stage12_debris_wait")]; }
int16_t stage12_debris_step_x(unsigned number) { return D.debris_first_steps[within(number, STAGE12_DEBRIS, "stage12_debris_step_x")].vx; }
int16_t stage12_debris_step_y(unsigned number) { return D.debris_first_steps[within(number, STAGE12_DEBRIS, "stage12_debris_step_y")].vy; }
int16_t stage12_debris_vy(unsigned number) { return D.debris_vy[within(number, STAGE12_DEBRIS, "stage12_debris_vy")]; }
int16_t stage12_debris_step(unsigned number) { return D.debris_steps[within(number, STAGE12_DEBRIS, "stage12_debris_step")]; }
uint8_t stage12_debris_lift(unsigned number) { return D.debris_lifts[within(number, STAGE12_DEBRIS, "stage12_debris_lift")]; }
FrameList stage12_debris_list(void) { return D.debris_list; }

/* ---- kind $2C ---- */
FrameList stage12_lead_walk_list(void) { return D.lead_walk_list; }
/* A word by the index doubled in a byte. */
int16_t stage12_lead_walk_speed(unsigned way) { return D.lead_walk_speeds[within(way, STAGE12_FACINGS, "stage12_lead_walk_speed")]; }
uint8_t stage12_lead_facing_angle(unsigned facing) { return D.lead_facing_angles[within(facing, STAGE12_FACINGS, "stage12_lead_facing_angle")]; }
uint8_t stage12_lead_cycle(unsigned place) { return D.lead_cycle[within(place, STAGE12_CYCLE_PLACES, "stage12_lead_cycle")]; }
FrameList stage12_lead_spit_list(void) { return D.lead_spit_list; }
FrameList stage12_lead_bob_list(void) { return D.lead_bob_list; }
int16_t stage12_lead_launch(unsigned facing) { return D.lead_launch[within(facing, STAGE12_FACINGS, "stage12_lead_launch")]; }
FrameList stage12_lead_charge_list(void) { return D.lead_charge_list; }
int16_t stage12_lead_charge_speed(unsigned facing) { return D.lead_charge_speeds[within(facing, STAGE12_FACINGS, "stage12_lead_charge_speed")]; }
FrameList stage12_lead_fall_list(void) { return D.lead_fall_list; }
uint8_t stage12_lead_script_count(unsigned entry) { return D.lead_script_counts[within(entry, STAGE12_LEAD_SCRIPT_COUNTS, "stage12_lead_script_count")]; }

TileWord stage12_lead_pattern_word(unsigned pattern, unsigned word)
{
    return D.lead_patterns[within(pattern, STAGE12_LEAD_PATTERNS, "stage12_lead_pattern_word")][within(word, STAGE12_DATA_PATTERN_WORDS, "stage12_lead_pattern_word")];
}

/* ---- kind $2D ---- */
uint8_t stage12_streamer_frame(unsigned number) { return D.streamer_frames[within(number, STAGE12_STREAMERS, "stage12_streamer_frame")]; }
uint8_t stage12_streamer_lag(unsigned number) { return D.streamer_lags[within(number, STAGE12_STREAMERS, "stage12_streamer_lag")]; }
uint8_t stage12_streamer_offset_x(unsigned table, unsigned index) { return D.streamer_offsets_x[within(table, 2u, "stage12_streamer_offset_x")][within(index, STAGE12_STREAMER_X, "stage12_streamer_offset_x")]; }
uint8_t stage12_streamer_offset_y(unsigned table, unsigned index) { return D.streamer_offsets_y[within(table, 2u, "stage12_streamer_offset_y")][within(index, STAGE12_STREAMER_Y, "stage12_streamer_offset_y")]; }

/* ---- kind $2F ---- */
FrameList stage12_spit_list(void) { return D.spit_list; }
int16_t stage12_spit_step(unsigned facing) { return D.spit_steps[within(facing, STAGE12_FACINGS, "stage12_spit_step")]; }
int16_t stage12_spit_speed(unsigned facing) { return D.spit_speeds[within(facing, STAGE12_FACINGS, "stage12_spit_speed")]; }
FrameList stage12_spit_fly_list(void) { return D.spit_fly_list; }

/* ---- kind $31 ---- */
FrameList stage12_walker1_arms_list(void) { return D.walker1_arms_list; }
/* State 2's or state 3's: the table is by the state less 2. */
FrameList stage12_walker1_walk_list(unsigned state) { return D.walker1_walk_lists[within(state - 2u, 2u, "stage12_walker1_walk_list")]; }
int16_t stage12_walker1_walk_speed(unsigned way) { return D.walker1_walk_speeds[within(way, STAGE12_FACINGS, "stage12_walker1_walk_speed")]; }
uint8_t stage12_walker1_cycle(unsigned place) { return D.walker1_cycle[within(place, STAGE12_CYCLE_PLACES, "stage12_walker1_cycle")]; }
FrameList stage12_walker1_roar_list(void) { return D.walker1_roar_list; }
FrameList stage12_walker1_small_list(void) { return D.walker1_small_list; }
FrameList stage12_walker1_big_list(void) { return D.walker1_big_list; }
FrameList stage12_walker1_shoot_list(void) { return D.walker1_shoot_list; }

/* ---- kind $34 ---- */
/* Four bytes an argument, in a byte. */
uint16_t stage12_carrier_x(unsigned arg) { return D.carrier_places[within(arg, STAGE12_CARRIER_ARGS, "stage12_carrier_x")].x; }
uint16_t stage12_carrier_y(unsigned arg) { return D.carrier_places[within(arg, STAGE12_CARRIER_ARGS, "stage12_carrier_y")].y; }
int16_t stage12_carrier_vx(unsigned arg) { return D.carrier_speeds[within(arg, STAGE12_CARRIER_ARGS, "stage12_carrier_vx")]; }

/* ---- kind $35 ---- */
uint8_t stage12_spinner_angle(unsigned arg) { return D.spinner_angles[within(arg, STAGE12_SPINNER_ARGS, "stage12_spinner_angle")]; }
uint8_t stage12_spinner_wait(unsigned arg) { return D.spinner_waits[within(arg, STAGE12_SPINNER_ARGS, "stage12_spinner_wait")]; }
uint16_t stage12_spinner_speed(unsigned arg) { return D.spinner_speeds[within(arg, STAGE12_SPINNER_ARGS, "stage12_spinner_speed")]; }
uint8_t stage12_spinner_turn(unsigned pick) { return D.spinner_turns[within(pick, STAGE12_FACINGS, "stage12_spinner_turn")]; }
FrameList stage12_spinner_list(unsigned pick) { return D.spinner_lists[within(pick, STAGE12_SPINNER_LISTS, "stage12_spinner_list")]; }

/* ---- kind $37 ---- */
FrameList stage12_walker2_walk_list(void) { return D.walker2_walk_list; }
int16_t stage12_walker2_walk_speed(unsigned way) { return D.walker2_walk_speeds[within(way, STAGE12_FACINGS, "stage12_walker2_walk_speed")]; }
uint8_t stage12_walker2_cycle(unsigned place) { return D.walker2_cycle[within(place, STAGE12_CYCLE_PLACES, "stage12_walker2_cycle")]; }
FrameList stage12_walker2_chase_list(void) { return D.walker2_chase_list; }
FrameList stage12_walker2_strike_list(void) { return D.walker2_strike_list; }
FrameList stage12_walker2_leap_list(void) { return D.walker2_leap_list; }
FrameList stage12_walker2_crash_list(void) { return D.walker2_crash_list; }
FrameList stage12_walker2_quake_list(void) { return D.walker2_quake_list; }
FrameList stage12_walker2_shoot_list(void) { return D.walker2_shoot_list; }
FrameList stage12_walker2_fall_list(void) { return D.walker2_fall_list; }
uint16_t stage12_walker2_level_y(unsigned pick) { return D.walker2_level_ys[within(pick, STAGE12_LEVEL_YS, "stage12_walker2_level_y")]; }
uint8_t stage12_walker2_drip_place(unsigned place) { return D.walker2_drip_places[within(place, STAGE12_DRIP_PLACES, "stage12_walker2_drip_place")]; }

TileWord stage12_walker2_pattern_word(unsigned pattern, unsigned word)
{
    return D.walker2_patterns[within(pattern, STAGE12_WALKER2_PATTERNS, "stage12_walker2_pattern_word")][within(word, STAGE12_DATA_PATTERN_WORDS, "stage12_walker2_pattern_word")];
}
