/*
 * stage3s_tables.h: the tables of stage 3's secret route's objects' overlay (sector 0729) its own kinds read, held in
 * data/stage3s_data.h. A reader says which routine reads it. A frame list is a FrameList for object_play_list.
 */
#ifndef RONDO_STAGE3S_TABLES_H
#define RONDO_STAGE3S_TABLES_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/video_tables.h"

/* @routine 072B:11B RisingDriftBlock and @routine 072B:179 LevelDriftBlock: the Y (screen and pixel) each starts at, by its start
   argument (0 to 3). */
uint16_t stage3s_rising_block_y(unsigned arg);
uint16_t stage3s_level_block_y(unsigned arg);
/* @routine 072B:1DC StepPieceOnParent and 072B:219: the rising piece's frame list. */
FrameList stage3s_rising_piece_list(void);
/* @routine 072B:2B5 BreakIntoPieces: piece `n`'s (0 to 2) X and Y speeds. */
int16_t stage3s_break_vx(unsigned n);
int16_t stage3s_break_vy(unsigned n);

/* ---- the boss chain: kind $24, its segments (kind $25) and what it throws (kind $26) ---- */

typedef enum Stage3sChainList {
    CHAIN_LIST_RISE,                    /* $B7AD its first appearance */
    CHAIN_LIST_DIVE,                    /* $B9B3 */
    CHAIN_LIST_LAND,                    /* $BA96 */
    CHAIN_LIST_THROW,                   /* $BAE6 */
    CHAIN_LIST_SINK,                    /* $BB45 */
    CHAIN_LIST_LEAP,                    /* $BC8A dead: its leap */
    CHAIN_LIST_DISSOLVE,                /* $BCD9 */
    CHAIN_LIST_SEGMENT_STRUCK,          /* $BEFD a segment while the head lands */
    CHAIN_LIST_SEGMENT_FALL,            /* $BF4E a segment once the head is gone */
    CHAIN_LIST_THROWN_FLY,              /* $BFEF */
    CHAIN_LIST_THROWN_BREAK,            /* $C010 */
    CHAIN_LISTS
} Stage3sChainList;
FrameList stage3s_chain_list(Stage3sChainList list);

/* @routine 072B:3A4 FlashByHeight: the attribute by the Y's high nibble. */
uint8_t stage3s_chain_attr_by_height(unsigned y_nibble);
/* @routine 072C:02C StopAndPickPhase: the move its count picks (0 to 7). */
uint8_t stage3s_chain_pick(unsigned count);
/* @routine 072C:053 StartPieceStreamA: by its side (0 or 1), where it comes on (X and Y, screen and pixel each). */
uint16_t stage3s_chain_orbit_x(unsigned side);
uint16_t stage3s_chain_orbit_y(unsigned side);
/* @routine 072C:09C OrbitingObject: by its side, what its X speed gains and its angle's step. */
int16_t stage3s_chain_orbit_vx_add(unsigned side);
uint8_t stage3s_chain_orbit_turn(unsigned side);
/* @routine 072C:0E9 ShiftObjectsX: by its side, what every object of the chain's X gains. */
int16_t stage3s_chain_shift(unsigned side);
/* @routine 072C:116 StartPieceStreamB: its dive's X and Y speeds, picks 0 to 3. */
int16_t stage3s_chain_dive_vx(unsigned pick);
int16_t stage3s_chain_dive_vy(unsigned pick);
/* @routine 072C:1BE HitboxByVerticalDirection: hit-tested while rising or not, by its Y speed's sign. */
uint8_t stage3s_chain_hitbox_by_sign(unsigned negative);
/* @routine 072C:1F0 StartPieceStreamC and 072C:242 AccelerateAndSway: by its side, its X, X speed's high byte and X speed's gain. */
uint8_t stage3s_chain_leap_x(unsigned side);
uint16_t stage3s_chain_leap_vx(unsigned side);       /* the whole part of the X speed in the high byte, 0 below */
int16_t stage3s_chain_leap_vx_add(unsigned side);
/* Its dissolve: word `word` (0 to 63) of pattern `pattern` (0 to 7) of its graphics. */
#define STAGE3S_CHAIN_PATTERNS 8u
#define STAGE3S_CHAIN_PATTERN_WORDS 64u
TileWord stage3s_chain_pattern_word(unsigned pattern, unsigned word);

/* A segment, by its number (0 to 21): where in the speed history it reads (two tables), its frame. */
uint8_t stage3s_segment_lag(unsigned segment);
uint8_t stage3s_segment_lag_short(unsigned segment);
uint8_t stage3s_segment_frame(unsigned segment);
/* A segment's hitbox half width and height by its frame less 1. */
uint8_t stage3s_segment_half_size(unsigned frame_less_one);
/* What the chain throws: its X speed by its number (0 to 3). */
int16_t stage3s_thrown_vx(unsigned n);

#endif
