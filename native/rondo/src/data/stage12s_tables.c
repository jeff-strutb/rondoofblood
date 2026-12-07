/*
 * stage12s_tables.c: the readers of stage 12's secret route's objects' tables (stage12s_tables.h), over the tables as the game
 * holds them (stage12s_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where
 * it took one, so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage12s_data.h"
#include "data/stage12s_tables.h"
#include "data/data_internal.h"

/* An index a table has no entry for: one the code does not give (tools/tablegen gen_stage12s.c names each table's domain). */
static unsigned within(unsigned index, unsigned count, const char *what)
{
    if (index >= count) {
        fprintf(stderr, "rondo: %s: index %u, the table has %u entries\n", what, index, count);
        exit(1);
    }
    return index;
}

/* A pair of bytes a direction at twice it. */
int16_t stage12s_spew_step_x(unsigned direction) { return stage12s_data.spew_steps[data_index(direction, 8u, __func__)].x; }
int16_t stage12s_spew_step_y(unsigned direction) { return stage12s_data.spew_steps[data_index(direction, 8u, __func__)].y; }
int16_t stage12s_scatter_step_x(unsigned facing_left) { return stage12s_data.scatter_step_x[within(facing_left, STAGE12S_FACINGS, "stage12s_scatter_step_x")]; }
int16_t stage12s_scatter_vy(unsigned pick) { return stage12s_data.scatter_vy[data_index(pick, 4u, __func__)]; }
FrameList stage12s_scatter_list(void) { return stage12s_data.scatter_list; }
uint8_t stage12s_glow_raster(unsigned top_bit) { return stage12s_data.glow_raster[data_index(top_bit, 2u, __func__)]; }

FrameList stage12s_boss_list(Stage12sBossList list)
{
    return stage12s_data.boss_lists[list];
}

int16_t stage12s_boss_walk_vx(unsigned direction) { return stage12s_data.boss_walk_vx[within(direction, STAGE12S_FACINGS, "stage12s_boss_walk_vx")]; }
int16_t stage12s_boss_leap_vx(unsigned facing_left) { return stage12s_data.boss_leap_vx[within(facing_left, STAGE12S_FACINGS, "stage12s_boss_leap_vx")]; }
int16_t stage12s_boss_hop_vx(unsigned facing_left) { return stage12s_data.boss_hop_vx[within(facing_left, STAGE12S_FACINGS, "stage12s_boss_hop_vx")]; }
uint8_t stage12s_boss_roar_pick(unsigned roars) { return stage12s_data.boss_roar_picks[data_index(roars, 8u, __func__)]; }
uint8_t stage12s_boss_roar_sound(unsigned pick_less_one) { return stage12s_data.boss_roar_sounds[within(pick_less_one, STAGE12S_ROAR_SOUNDS, "stage12s_boss_roar_sound")]; }

FrameList stage12s_twin_list(Stage12sTwinList list)
{
    return stage12s_data.twin_lists[list];
}

/* The word at the start argument doubled: the arguments are those the table has (tools/tablegen gen_stage12s.c). */
FrameList stage12s_twin_dying_list(unsigned arg)
{
    return stage12s_data.twin_dying_lists[within(arg, STAGE12S_LIST_SLOTS, "stage12s_twin_dying_list")];
}

/* Four bytes a point. */
int16_t stage12s_twin_point_dx(unsigned n) { return stage12s_data.twin_points[within(n, STAGE12S_TWIN_POINTS, "stage12s_twin_point_dx")].dx; }
int16_t stage12s_twin_point_dy(unsigned n) { return stage12s_data.twin_points[within(n, STAGE12S_TWIN_POINTS, "stage12s_twin_point_dy")].dy; }
uint8_t stage12s_twin_attack_step(unsigned pick) { return stage12s_data.twin_attack_steps[within(pick, STAGE12S_TWIN_ATTACKS, "stage12s_twin_attack_step")]; }
int16_t stage12s_twin_dive_dx(unsigned top_bit) { return stage12s_data.twin_dive_dx[data_index(top_bit, 2u, __func__)]; }
uint8_t stage12s_twin_orbit_offset(unsigned arg) { return stage12s_data.twin_orbit_offsets[within(arg, STAGE12S_FACINGS, "stage12s_twin_orbit_offset")]; }

/* The patterns walked are 0 to 5 (g.stream_count is set to $0006, object/stage12s_boss.c), each of 64 words. */
TileWord stage12s_boss_pattern_word(unsigned pattern, unsigned word)
{
    return stage12s_data.boss_patterns[data_index(pattern, STAGE12S_BOSS_PATTERNS, __func__)][data_index(word, STAGE12S_BOSS_PATTERN_WORDS, __func__)];
}
