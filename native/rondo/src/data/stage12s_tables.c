/*
 * stage12s_tables.c: the readers of stage 12's secret route's objects' tables (stage12s_tables.h), over the tables as the game
 * holds them (stage12s_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where
 * it took one, so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage12s_data.h"
#include "data/stage12s_tables.h"

/* A pair of bytes a direction at twice it. */
int16_t stage12s_spew_step_x(unsigned direction) { return stage12s_data.spew_steps[direction & 7u].x; }
int16_t stage12s_spew_step_y(unsigned direction) { return stage12s_data.spew_steps[direction & 7u].y; }
int16_t stage12s_scatter_step_x(unsigned facing_left) { return stage12s_data.scatter_step_x[facing_left & 0xFFu]; }
int16_t stage12s_scatter_vy(unsigned pick) { return stage12s_data.scatter_vy[pick & 3u]; }
FrameList stage12s_scatter_list(void) { return stage12s_data.scatter_list; }
uint8_t stage12s_glow_raster(unsigned top_bit) { return stage12s_data.glow_raster[top_bit & 1u]; }

FrameList stage12s_boss_list(Stage12sBossList list)
{
    return stage12s_data.boss_lists[list];
}

int16_t stage12s_boss_walk_vx(unsigned direction) { return stage12s_data.boss_walk_vx[direction & 0x7Fu]; }
int16_t stage12s_boss_leap_vx(unsigned facing_left) { return stage12s_data.boss_leap_vx[facing_left & 0x7Fu]; }
int16_t stage12s_boss_hop_vx(unsigned facing_left) { return stage12s_data.boss_hop_vx[facing_left & 0x7Fu]; }
uint8_t stage12s_boss_roar_pick(unsigned roars) { return stage12s_data.boss_roar_picks[roars & 7u]; }
uint8_t stage12s_boss_roar_sound(unsigned pick_less_one) { return stage12s_data.boss_roar_sounds[pick_less_one & 0xFFu]; }

FrameList stage12s_twin_list(Stage12sTwinList list)
{
    return stage12s_data.twin_lists[list];
}

/* The word at the start argument doubled, in a byte; the arguments are those the table has (tools/tablegen gen_stage12s.c). */
FrameList stage12s_twin_dying_list(unsigned arg)
{
    FrameList list = stage12s_data.twin_dying_lists[arg & 0x7Fu];

    if (!list) {
        fprintf(stderr, "rondo: stage 12's secret route has no twin dying list %u\n", arg & 0x7Fu);
        exit(1);
    }
    return list;
}

/* Four bytes a point at four times it, in a byte. */
int16_t stage12s_twin_point_dx(unsigned n) { return stage12s_data.twin_points[n & 0x3Fu].dx; }
int16_t stage12s_twin_point_dy(unsigned n) { return stage12s_data.twin_points[n & 0x3Fu].dy; }
uint8_t stage12s_twin_attack_step(unsigned pick) { return stage12s_data.twin_attack_steps[pick & 0xFFu]; }
int16_t stage12s_twin_dive_dx(unsigned top_bit) { return stage12s_data.twin_dive_dx[top_bit & 1u]; }
uint8_t stage12s_twin_orbit_offset(unsigned arg) { return stage12s_data.twin_orbit_offsets[arg & 0xFFu]; }

/* The patterns walked are 0 to 5 (g.stream_count is set to $0006, object/stage12s_boss.c), each of 64 words. */
TileWord stage12s_boss_pattern_word(unsigned pattern, unsigned word)
{
    return stage12s_data.boss_patterns[pattern % STAGE12S_BOSS_PATTERNS][word % STAGE12S_BOSS_PATTERN_WORDS];
}
