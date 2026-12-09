/*
 * stage12s_tables.c: the readers of stage 12's secret route's objects' tables (stage12s_tables.h), over the tables as the game
 * holds them (stage12s_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where
 * it took one, so a reader gives what the original read for every index the game can pass.
 */
#include "data/stage12s_data.h"
#include "data/stage12s_tables.h"
#include "data/data_internal.h"
#include "system/fault.h"

/* A pair of bytes a direction at twice it. */
int16_t stage12s_spew_step_x(unsigned direction) { return stage12s_data.spew_steps[data_index(direction, 8u, __func__)].x; }
int16_t stage12s_spew_step_y(unsigned direction) { return stage12s_data.spew_steps[data_index(direction, 8u, __func__)].y; }
int16_t stage12s_scatter_step_x(unsigned facing_left) { return stage12s_data.scatter_step_x[fault_index("stage12s_scatter_step_x", "index", facing_left, STAGE12S_FACINGS)]; }
int16_t stage12s_scatter_vy(unsigned pick) { return stage12s_data.scatter_vy[data_index(pick, 4u, __func__)]; }
FrameList stage12s_scatter_list(void) { return stage12s_data.scatter_list; }
uint8_t stage12s_glow_raster(unsigned top_bit) { return stage12s_data.glow_raster[data_index(top_bit, 2u, __func__)]; }

FrameList stage12s_boss_list(Stage12sBossList list)
{
    return stage12s_data.boss_lists[list];
}

int16_t stage12s_boss_walk_vx(unsigned direction) { return stage12s_data.boss_walk_vx[fault_index("stage12s_boss_walk_vx", "index", direction, STAGE12S_FACINGS)]; }
int16_t stage12s_boss_leap_vx(unsigned facing_left) { return stage12s_data.boss_leap_vx[fault_index("stage12s_boss_leap_vx", "index", facing_left, STAGE12S_FACINGS)]; }
int16_t stage12s_boss_hop_vx(unsigned facing_left) { return stage12s_data.boss_hop_vx[fault_index("stage12s_boss_hop_vx", "index", facing_left, STAGE12S_FACINGS)]; }
uint8_t stage12s_boss_roar_pick(unsigned roars) { return stage12s_data.boss_roar_picks[data_index(roars, 8u, __func__)]; }
uint8_t stage12s_boss_roar_sound(unsigned pick_less_one) { return stage12s_data.boss_roar_sounds[fault_index("stage12s_boss_roar_sound", "index", pick_less_one, STAGE12S_ROAR_SOUNDS)]; }

FrameList stage12s_twin_list(Stage12sTwinList list)
{
    return stage12s_data.twin_lists[list];
}

/* The word at the start argument doubled: the arguments are those the table has (tools/tablegen gen_stage12s.c). */
FrameList stage12s_twin_dying_list(unsigned arg)
{
    return stage12s_data.twin_dying_lists[fault_index("stage12s_twin_dying_list", "index", arg, STAGE12S_LIST_SLOTS)];
}

/* Four bytes a point. */
int16_t stage12s_twin_point_dx(unsigned n) { return stage12s_data.twin_points[fault_index("stage12s_twin_point_dx", "index", n, STAGE12S_TWIN_POINTS)].dx; }
int16_t stage12s_twin_point_dy(unsigned n) { return stage12s_data.twin_points[fault_index("stage12s_twin_point_dy", "index", n, STAGE12S_TWIN_POINTS)].dy; }
uint8_t stage12s_twin_attack_step(unsigned pick) { return stage12s_data.twin_attack_steps[fault_index("stage12s_twin_attack_step", "index", pick, STAGE12S_TWIN_ATTACKS)]; }
int16_t stage12s_twin_dive_dx(unsigned top_bit) { return stage12s_data.twin_dive_dx[data_index(top_bit, 2u, __func__)]; }
uint8_t stage12s_twin_orbit_offset(unsigned arg) { return stage12s_data.twin_orbit_offsets[fault_index("stage12s_twin_orbit_offset", "index", arg, STAGE12S_FACINGS)]; }

/* The patterns walked are 0 to 5 (g.stream_count is set to $0006, object/stage12s_boss.c), each of 64 words. */
TileWord stage12s_boss_pattern_word(unsigned pattern, unsigned word)
{
    return stage12s_data.boss_patterns[data_index(pattern, STAGE12S_BOSS_PATTERNS, __func__)][data_index(word, STAGE12S_BOSS_PATTERN_WORDS, __func__)];
}
