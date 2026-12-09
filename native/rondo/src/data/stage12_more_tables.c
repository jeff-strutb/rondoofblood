/*
 * stage12_more_tables.c: the readers of stage 12's objects' overlay tables (stage12_more_tables.h), over the tables as the game holds
 * them (stage12_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it took
 * one, a word table by twice the index in a byte, so a reader gives what the original read for every index the game can pass.
 */
#include "data/stage12_data.h"
#include "data/stage12_more_tables.h"
#include "system/fault.h"

#define D stage12_more_data

/* ---- kind $23 ---- */
FrameList stage12_arena_hold_list(void) { return D.arena_hold_list; }
FrameList stage12_arena_shoot_list(void) { return D.arena_shoot_list; }

/* ---- kind $25 ---- */
uint8_t stage12_toss_count(unsigned entry) { return D.toss_counts[fault_index("stage12_toss_count", "index", entry, STAGE12_TOSS_ENTRIES)]; }
int16_t stage12_toss_vx(unsigned entry) { return D.toss_speeds[fault_index("stage12_toss_vx", "index", entry, STAGE12_TOSS_ENTRIES)].vx; }
int16_t stage12_toss_vy(unsigned entry) { return D.toss_speeds[fault_index("stage12_toss_vy", "index", entry, STAGE12_TOSS_ENTRIES)].vy; }

/* ---- kind $27 ---- */
uint8_t stage12_rush_adpcm(unsigned boss) { return D.rush_adpcm[fault_index("stage12_rush_adpcm", "index", boss, STAGE12_RUSH_ADPCM)]; }
uint8_t stage12_rush_kind(unsigned boss) { return D.rush_kinds[fault_index("stage12_rush_kind", "index", boss, STAGE12_RUSH_BOSSES)]; }
uint8_t stage12_rush_script(unsigned boss) { return D.rush_scripts[fault_index("stage12_rush_script", "index", boss, STAGE12_RUSH_BOSSES)]; }

/* ---- kind $28 ---- */
FrameList stage12_boss_flash_list(void) { return D.boss_flash_list; }
FrameList stage12_boss_spawn_list(void) { return D.boss_spawn_list; }
FrameList stage12_boss_box_list(void) { return D.boss_box_list; }
FrameList stage12_boss_move_list(void) { return D.boss_move_list; }
FrameList stage12_boss_end_list(void) { return D.boss_end_list; }
uint8_t stage12_boss_flicker_mask(unsigned sixteenth) { return D.boss_flicker_masks[fault_index("stage12_boss_flicker_mask", "index", sixteenth, STAGE12_FLICKER_MASKS)]; }
uint16_t stage12_boss_point_x(unsigned pick) { return D.boss_points[fault_index("stage12_boss_point_x", "index", pick, STAGE12_BOSS_POINTS)].x; }
uint16_t stage12_boss_point_y(unsigned pick) { return D.boss_points[fault_index("stage12_boss_point_y", "index", pick, STAGE12_BOSS_POINTS)].y; }
uint8_t stage12_boss_rate(unsigned pick) { return D.boss_rates[fault_index("stage12_boss_rate", "index", pick, STAGE12_BOSS_RATES)]; }
uint8_t stage12_boss_cycle(unsigned place) { return D.boss_cycle[fault_index("stage12_boss_cycle", "index", place, STAGE12_CYCLE_PLACES)]; }
uint8_t stage12_boss_throw_count(unsigned entry) { return D.boss_throw_counts[fault_index("stage12_boss_throw_count", "index", entry, STAGE12_THROW_ENTRIES)]; }
int16_t stage12_boss_throw_vx(unsigned entry) { return D.boss_throw_speeds[fault_index("stage12_boss_throw_vx", "index", entry, STAGE12_THROW_ENTRIES)].vx; }
int16_t stage12_boss_throw_vy(unsigned entry) { return D.boss_throw_speeds[fault_index("stage12_boss_throw_vy", "index", entry, STAGE12_THROW_ENTRIES)].vy; }

/* ---- kind $2A ---- */
uint8_t stage12_debris_wait(unsigned number) { return D.debris_waits[fault_index("stage12_debris_wait", "index", number, STAGE12_DEBRIS)]; }
int16_t stage12_debris_step_x(unsigned number) { return D.debris_first_steps[fault_index("stage12_debris_step_x", "index", number, STAGE12_DEBRIS)].vx; }
int16_t stage12_debris_step_y(unsigned number) { return D.debris_first_steps[fault_index("stage12_debris_step_y", "index", number, STAGE12_DEBRIS)].vy; }
int16_t stage12_debris_vy(unsigned number) { return D.debris_vy[fault_index("stage12_debris_vy", "index", number, STAGE12_DEBRIS)]; }
int16_t stage12_debris_step(unsigned number) { return D.debris_steps[fault_index("stage12_debris_step", "index", number, STAGE12_DEBRIS)]; }
uint8_t stage12_debris_lift(unsigned number) { return D.debris_lifts[fault_index("stage12_debris_lift", "index", number, STAGE12_DEBRIS)]; }
FrameList stage12_debris_list(void) { return D.debris_list; }

/* ---- kind $2C ---- */
FrameList stage12_lead_walk_list(void) { return D.lead_walk_list; }
/* A word by the index doubled in a byte. */
int16_t stage12_lead_walk_speed(unsigned way) { return D.lead_walk_speeds[fault_index("stage12_lead_walk_speed", "index", way, STAGE12_FACINGS)]; }
uint8_t stage12_lead_facing_angle(unsigned facing) { return D.lead_facing_angles[fault_index("stage12_lead_facing_angle", "index", facing, STAGE12_FACINGS)]; }
uint8_t stage12_lead_cycle(unsigned place) { return D.lead_cycle[fault_index("stage12_lead_cycle", "index", place, STAGE12_CYCLE_PLACES)]; }
FrameList stage12_lead_spit_list(void) { return D.lead_spit_list; }
FrameList stage12_lead_bob_list(void) { return D.lead_bob_list; }
int16_t stage12_lead_launch(unsigned facing) { return D.lead_launch[fault_index("stage12_lead_launch", "index", facing, STAGE12_FACINGS)]; }
FrameList stage12_lead_charge_list(void) { return D.lead_charge_list; }
int16_t stage12_lead_charge_speed(unsigned facing) { return D.lead_charge_speeds[fault_index("stage12_lead_charge_speed", "index", facing, STAGE12_FACINGS)]; }
FrameList stage12_lead_fall_list(void) { return D.lead_fall_list; }
uint8_t stage12_lead_script_count(unsigned entry) { return D.lead_script_counts[fault_index("stage12_lead_script_count", "index", entry, STAGE12_LEAD_SCRIPT_COUNTS)]; }

TileWord stage12_lead_pattern_word(unsigned pattern, unsigned word)
{
    return D.lead_patterns[fault_index("stage12_lead_pattern_word", "index", pattern, STAGE12_LEAD_PATTERNS)][fault_index("stage12_lead_pattern_word", "index", word, STAGE12_DATA_PATTERN_WORDS)];
}

/* ---- kind $2D ---- */
uint8_t stage12_streamer_frame(unsigned number) { return D.streamer_frames[fault_index("stage12_streamer_frame", "index", number, STAGE12_STREAMERS)]; }
uint8_t stage12_streamer_lag(unsigned number) { return D.streamer_lags[fault_index("stage12_streamer_lag", "index", number, STAGE12_STREAMERS)]; }
uint8_t stage12_streamer_offset_x(unsigned table, unsigned index) { return D.streamer_offsets_x[fault_index("stage12_streamer_offset_x", "index", table, 2u)][fault_index("stage12_streamer_offset_x", "index", index, STAGE12_STREAMER_X)]; }
uint8_t stage12_streamer_offset_y(unsigned table, unsigned index) { return D.streamer_offsets_y[fault_index("stage12_streamer_offset_y", "index", table, 2u)][fault_index("stage12_streamer_offset_y", "index", index, STAGE12_STREAMER_Y)]; }

/* ---- kind $2F ---- */
FrameList stage12_spit_list(void) { return D.spit_list; }
int16_t stage12_spit_step(unsigned facing) { return D.spit_steps[fault_index("stage12_spit_step", "index", facing, STAGE12_FACINGS)]; }
int16_t stage12_spit_speed(unsigned facing) { return D.spit_speeds[fault_index("stage12_spit_speed", "index", facing, STAGE12_FACINGS)]; }
FrameList stage12_spit_fly_list(void) { return D.spit_fly_list; }

/* ---- kind $31 ---- */
FrameList stage12_walker1_arms_list(void) { return D.walker1_arms_list; }
/* State 2's or state 3's: the table is by the state less 2. */
FrameList stage12_walker1_walk_list(unsigned state) { return D.walker1_walk_lists[fault_index("stage12_walker1_walk_list", "index", state - 2u, 2u)]; }
int16_t stage12_walker1_walk_speed(unsigned way) { return D.walker1_walk_speeds[fault_index("stage12_walker1_walk_speed", "index", way, STAGE12_FACINGS)]; }
uint8_t stage12_walker1_cycle(unsigned place) { return D.walker1_cycle[fault_index("stage12_walker1_cycle", "index", place, STAGE12_CYCLE_PLACES)]; }
FrameList stage12_walker1_roar_list(void) { return D.walker1_roar_list; }
FrameList stage12_walker1_small_list(void) { return D.walker1_small_list; }
FrameList stage12_walker1_big_list(void) { return D.walker1_big_list; }
FrameList stage12_walker1_shoot_list(void) { return D.walker1_shoot_list; }

/* ---- kind $34 ---- */
/* Four bytes an argument, in a byte. */
uint16_t stage12_carrier_x(unsigned arg) { return D.carrier_places[fault_index("stage12_carrier_x", "index", arg, STAGE12_CARRIER_ARGS)].x; }
uint16_t stage12_carrier_y(unsigned arg) { return D.carrier_places[fault_index("stage12_carrier_y", "index", arg, STAGE12_CARRIER_ARGS)].y; }
int16_t stage12_carrier_vx(unsigned arg) { return D.carrier_speeds[fault_index("stage12_carrier_vx", "index", arg, STAGE12_CARRIER_ARGS)]; }

/* ---- kind $35 ---- */
uint8_t stage12_spinner_angle(unsigned arg) { return D.spinner_angles[fault_index("stage12_spinner_angle", "index", arg, STAGE12_SPINNER_ARGS)]; }
uint8_t stage12_spinner_wait(unsigned arg) { return D.spinner_waits[fault_index("stage12_spinner_wait", "index", arg, STAGE12_SPINNER_ARGS)]; }
uint16_t stage12_spinner_speed(unsigned arg) { return D.spinner_speeds[fault_index("stage12_spinner_speed", "index", arg, STAGE12_SPINNER_ARGS)]; }
uint8_t stage12_spinner_turn(unsigned pick) { return D.spinner_turns[fault_index("stage12_spinner_turn", "index", pick, STAGE12_FACINGS)]; }
FrameList stage12_spinner_list(unsigned pick) { return D.spinner_lists[fault_index("stage12_spinner_list", "index", pick, STAGE12_SPINNER_LISTS)]; }

/* ---- kind $37 ---- */
FrameList stage12_walker2_walk_list(void) { return D.walker2_walk_list; }
int16_t stage12_walker2_walk_speed(unsigned way) { return D.walker2_walk_speeds[fault_index("stage12_walker2_walk_speed", "index", way, STAGE12_FACINGS)]; }
uint8_t stage12_walker2_cycle(unsigned place) { return D.walker2_cycle[fault_index("stage12_walker2_cycle", "index", place, STAGE12_CYCLE_PLACES)]; }
FrameList stage12_walker2_chase_list(void) { return D.walker2_chase_list; }
FrameList stage12_walker2_strike_list(void) { return D.walker2_strike_list; }
FrameList stage12_walker2_leap_list(void) { return D.walker2_leap_list; }
FrameList stage12_walker2_crash_list(void) { return D.walker2_crash_list; }
FrameList stage12_walker2_quake_list(void) { return D.walker2_quake_list; }
FrameList stage12_walker2_shoot_list(void) { return D.walker2_shoot_list; }
FrameList stage12_walker2_fall_list(void) { return D.walker2_fall_list; }
uint16_t stage12_walker2_level_y(unsigned pick) { return D.walker2_level_ys[fault_index("stage12_walker2_level_y", "index", pick, STAGE12_LEVEL_YS)]; }
uint8_t stage12_walker2_drip_place(unsigned place) { return D.walker2_drip_places[fault_index("stage12_walker2_drip_place", "index", place, STAGE12_DRIP_PLACES)]; }

TileWord stage12_walker2_pattern_word(unsigned pattern, unsigned word)
{
    return D.walker2_patterns[fault_index("stage12_walker2_pattern_word", "index", pattern, STAGE12_WALKER2_PATTERNS)][fault_index("stage12_walker2_pattern_word", "index", word, STAGE12_DATA_PATTERN_WORDS)];
}
