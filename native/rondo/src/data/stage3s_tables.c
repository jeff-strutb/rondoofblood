/*
 * stage3s_tables.c: the readers of stage 3's secret route's objects' tables (stage3s_tables.h), over the tables as the game holds
 * them (stage3s_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it
 * took one, so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage3s_data.h"
#include "data/stage3s_tables.h"
#include "data/data_internal.h"

#define ENTRIES(table) (sizeof(table) / sizeof((table)[0]))

/* An index past the table's entries: the tables hold the original's own entries (tools/tablegen gen_stage3s.c says where each ends),
   so a bigger index is a fault of the caller. */
static unsigned checked(const char *reader, unsigned index, unsigned entries)
{
    if (index >= entries) {
        fprintf(stderr, "rondo: %s: index %u is past the table's %u entries\n", reader, index, entries);
        exit(1);
    }
    return index;
}

/* A word by the start argument (the original's word at twice it): kinds $27 and $28 are placed with the arguments 0 to 3. */
uint16_t stage3s_rising_block_y(unsigned arg)
{
    return stage3s_data.rising_block_ys[checked("stage3s_rising_block_y", arg, ENTRIES(stage3s_data.rising_block_ys))];
}

uint16_t stage3s_level_block_y(unsigned arg)
{
    return stage3s_data.level_block_ys[checked("stage3s_level_block_y", arg, ENTRIES(stage3s_data.level_block_ys))];
}

FrameList stage3s_rising_piece_list(void)
{
    return stage3s_data.rising_piece_list;
}

/* Pieces 0 to 2: the loop over slots $3D to $3F (object/stage3s_kinds.c). */
int16_t stage3s_break_vx(unsigned n)
{
    return stage3s_data.break_speeds[data_index(n, STAGE3S_BREAK_PIECES, __func__)].vx;
}

int16_t stage3s_break_vy(unsigned n)
{
    return stage3s_data.break_speeds[data_index(n, STAGE3S_BREAK_PIECES, __func__)].vy;
}

/* ---- the boss chain ---- */

FrameList stage3s_chain_list(Stage3sChainList list)
{
    return stage3s_data.chain_lists[list];
}

uint8_t stage3s_chain_attr_by_height(unsigned y_nibble)
{
    return stage3s_data.chain_attr_by_height[data_index(y_nibble, 16u, __func__)];
}

/* The original masks here: object/enemies_unsorted.c:427 (the picks count is masked to its low three bits). */
uint8_t stage3s_chain_pick(unsigned count)
{
    return stage3s_data.chain_picks[count & 7u];
}

uint16_t stage3s_chain_orbit_x(unsigned side)
{
    return stage3s_data.chain_orbit_places[data_index(side, 2u, __func__)].x;
}

uint16_t stage3s_chain_orbit_y(unsigned side)
{
    return stage3s_data.chain_orbit_places[side & 1u].y;
}

int16_t stage3s_chain_orbit_vx_add(unsigned side)
{
    return stage3s_data.chain_orbit_vx_adds[side & 1u];
}

uint8_t stage3s_chain_orbit_turn(unsigned side)
{
    return stage3s_data.chain_orbit_turns[side & 1u];
}

int16_t stage3s_chain_shift(unsigned side)
{
    return stage3s_data.chain_shifts[side & 1u];
}

int16_t stage3s_chain_dive_vx(unsigned pick)
{
    return stage3s_data.chain_dives[data_index(pick, 4u, __func__)].vx;
}

int16_t stage3s_chain_dive_vy(unsigned pick)
{
    return stage3s_data.chain_dives[data_index(pick, 4u, __func__)].vy;
}

uint8_t stage3s_chain_hitbox_by_sign(unsigned negative)
{
    return stage3s_data.chain_hitbox_by_sign[data_index(negative, 2u, __func__)];
}

uint8_t stage3s_chain_leap_x(unsigned side)
{
    return stage3s_data.chain_leap_xs[side & 1u];
}

uint16_t stage3s_chain_leap_vx(unsigned side)
{
    return stage3s_data.chain_leap_vxs[side & 1u];
}

int16_t stage3s_chain_leap_vx_add(unsigned side)
{
    return stage3s_data.chain_leap_vx_adds[side & 1u];
}

/* Patterns 0 to 7 and words 0 to 63: the loops of object/stage3s_chain.c. */
TileWord stage3s_chain_pattern_word(unsigned pattern, unsigned word)
{
    return stage3s_data.chain_patterns[data_index(pattern, STAGE3S_CHAIN_PATTERNS, __func__)][data_index(word, STAGE3S_CHAIN_PATTERN_WORDS, __func__)];
}

/* The tables hold 21 entries; the chain has 22 segments and the original reads the byte after each table for the 22nd (the
   *_past parts: enemies_stage06_temp.c:2200 and :2249). */
uint8_t stage3s_segment_lag(unsigned segment)
{
    if (segment == ENTRIES(stage3s_data.segment_lags))
        return stage3s_data.segment_lags_past[0];
    return stage3s_data.segment_lags[checked("stage3s_segment_lag", segment, ENTRIES(stage3s_data.segment_lags))];
}

uint8_t stage3s_segment_lag_short(unsigned segment)
{
    if (segment == ENTRIES(stage3s_data.segment_lags_short))
        return stage3s_data.segment_lags_short_past[0];
    return stage3s_data.segment_lags_short[checked("stage3s_segment_lag_short", segment, ENTRIES(stage3s_data.segment_lags_short))];
}

uint8_t stage3s_segment_frame(unsigned segment)
{
    return stage3s_data.segment_frames[checked("stage3s_segment_frame", segment, ENTRIES(stage3s_data.segment_frames))];
}

uint8_t stage3s_segment_half_size(unsigned frame_less_one)
{
    return stage3s_data.segment_half_sizes[checked("stage3s_segment_half_size", frame_less_one, ENTRIES(stage3s_data.segment_half_sizes))];
}

int16_t stage3s_thrown_vx(unsigned n)
{
    return stage3s_data.thrown_vxs[checked("stage3s_thrown_vx", n, ENTRIES(stage3s_data.thrown_vxs))];
}
