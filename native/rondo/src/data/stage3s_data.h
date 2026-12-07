/*
 * stage3s_data.h: the tables of stage 3's secret route's objects as the game holds them: the schema of gen/stage3s_data.c, which
 * tools/tablegen writes from the disc. data/stage3s_tables.c reads them for the rest of the game (stage3s_tables.h says what each
 * is). An array's length is the table's own entry count (as the original's tables lie on the disc: the next table or code starts
 * where each ends); a reader checks its index against it.
 */
#ifndef RONDO_STAGE3S_DATA_H
#define RONDO_STAGE3S_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage3s_tables.h"

#define STAGE3S_BREAK_PIECES 3
#define STAGE3S_SEGMENT_LAGS 21                /* the lag tables' own entries (BE24 to BE39, BE99 to BEAE); the chain has 22 segments */

typedef struct Stage3sSpeed {
    int16_t vx, vy;
} Stage3sSpeed;
typedef struct Stage3sPlace {
    uint16_t x, y;
} Stage3sPlace;

typedef struct Stage3sData {
    uint16_t rising_block_ys[4];                /* by the start argument, 0 to 3 (the original's word at twice it) */
    uint16_t level_block_ys[4];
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
    uint8_t segment_lags[STAGE3S_SEGMENT_LAGS]; /* by the segment's number, 0 to 20 */
    uint8_t segment_lags_past[1];               /* the byte after the table, which the original reads for the 22nd segment (number 21): enemies_stage06_temp.c:2200 (FollowPathAndShow at $BE24 by the timer) */
    uint8_t segment_lags_short[STAGE3S_SEGMENT_LAGS];
    uint8_t segment_lags_short_past[1];         /* the same for the table at $BE99 (enemies_stage06_temp.c:2249, FollowPathB) */
    uint8_t segment_frames[22];                 /* by the segment's number, 0 to 21 */
    uint8_t segment_half_sizes[7];              /* by the frame less 1 (frames 1 to 7) */
    int16_t thrown_vxs[4];                      /* by the number of the piece in the throw, 0 to 3 */
} Stage3sData;

extern const Stage3sData stage3s_data;

#endif
