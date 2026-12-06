/*
 * stage3s_data.h: the tables of stage 3's secret route's objects as the game holds them: the schema of gen/stage3s_data.c, which
 * tools/tablegen writes from the disc. data/stage3s_tables.c reads them for the rest of the game (stage3s_tables.h says what each
 * is). An array's length is every index its reader can give: the reader's own index in a byte, as the original indexed it, or the
 * values the game's own code can pass where an index has no bound of its own.
 */
#ifndef RONDO_STAGE3S_DATA_H
#define RONDO_STAGE3S_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage3s_tables.h"

#define STAGE3S_BREAK_PIECES 3

typedef struct Stage3sSpeed {
    int16_t vx, vy;
} Stage3sSpeed;
typedef struct Stage3sPlace {
    uint16_t x, y;
} Stage3sPlace;

typedef struct Stage3sData {
    uint16_t rising_block_ys[128];              /* by the start argument, at twice it in a byte */
    uint16_t level_block_ys[128];
    FrameList rising_piece_list;
    Stage3sSpeed break_speeds[STAGE3S_BREAK_PIECES];            /* by piece */

    FrameList chain_lists[CHAIN_LISTS];         /* by Stage3sChainList */
    uint8_t chain_attr_by_height[16];
    uint8_t chain_picks[8];
    Stage3sPlace chain_orbit_places[2];         /* by side */
    int16_t chain_orbit_vx_adds[2];
    uint8_t chain_orbit_turns[2];
    int16_t chain_shifts[2];
    Stage3sSpeed chain_dives[4];
    uint8_t chain_hitbox_by_sign[2];
    uint8_t chain_leap_xs[2];
    uint16_t chain_leap_vxs[2];                 /* the X speed's whole part in the high byte, 0 below */
    int16_t chain_leap_vx_adds[2];
    TileWord chain_patterns[STAGE3S_CHAIN_PATTERNS][STAGE3S_CHAIN_PATTERN_WORDS];
    uint8_t segment_lags[256];                  /* by the segment's number, in a byte */
    uint8_t segment_lags_short[256];
    uint8_t segment_frames[256];
    uint8_t segment_half_sizes[256];            /* by the frame less 1, in a byte */
    int16_t thrown_vxs[256];                    /* by the number, in a byte */
} Stage3sData;

extern const Stage3sData stage3s_data;

#endif
