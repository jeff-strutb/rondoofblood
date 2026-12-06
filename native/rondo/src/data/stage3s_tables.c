/*
 * stage3s_tables.c: the readers of stage 3's secret route's objects' tables (stage3s_tables.h), over the tables as the game holds
 * them (stage3s_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it
 * took one, so a reader gives what the original read for every index the game can pass.
 */
#include "data/stage3s_data.h"
#include "data/stage3s_tables.h"

/* A word at twice the start argument, in a byte. */
uint16_t stage3s_rising_block_y(unsigned arg)
{
    return stage3s_data.rising_block_ys[arg & 0x7Fu];
}

uint16_t stage3s_level_block_y(unsigned arg)
{
    return stage3s_data.level_block_ys[arg & 0x7Fu];
}

FrameList stage3s_rising_piece_list(void)
{
    return stage3s_data.rising_piece_list;
}

/* Pieces 0 to 2: the loop over slots $3D to $3F (object/stage3s_kinds.c). */
int16_t stage3s_break_vx(unsigned n)
{
    return stage3s_data.break_speeds[n % STAGE3S_BREAK_PIECES].vx;
}

int16_t stage3s_break_vy(unsigned n)
{
    return stage3s_data.break_speeds[n % STAGE3S_BREAK_PIECES].vy;
}

/* ---- the boss chain ---- */

FrameList stage3s_chain_list(Stage3sChainList list)
{
    return stage3s_data.chain_lists[list];
}

uint8_t stage3s_chain_attr_by_height(unsigned y_nibble)
{
    return stage3s_data.chain_attr_by_height[y_nibble & 0x0Fu];
}

uint8_t stage3s_chain_pick(unsigned count)
{
    return stage3s_data.chain_picks[count & 7u];
}

uint16_t stage3s_chain_orbit_x(unsigned side)
{
    return stage3s_data.chain_orbit_places[side & 1u].x;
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
    return stage3s_data.chain_dives[pick & 3u].vx;
}

int16_t stage3s_chain_dive_vy(unsigned pick)
{
    return stage3s_data.chain_dives[pick & 3u].vy;
}

uint8_t stage3s_chain_hitbox_by_sign(unsigned negative)
{
    return stage3s_data.chain_hitbox_by_sign[negative & 1u];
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
    return stage3s_data.chain_patterns[pattern % STAGE3S_CHAIN_PATTERNS][word % STAGE3S_CHAIN_PATTERN_WORDS];
}

uint8_t stage3s_segment_lag(unsigned segment)
{
    return stage3s_data.segment_lags[segment & 0xFFu];
}

uint8_t stage3s_segment_lag_short(unsigned segment)
{
    return stage3s_data.segment_lags_short[segment & 0xFFu];
}

uint8_t stage3s_segment_frame(unsigned segment)
{
    return stage3s_data.segment_frames[segment & 0xFFu];
}

uint8_t stage3s_segment_half_size(unsigned frame_less_one)
{
    return stage3s_data.segment_half_sizes[frame_less_one & 0xFFu];
}

int16_t stage3s_thrown_vx(unsigned n)
{
    return stage3s_data.thrown_vxs[n & 0xFFu];
}
