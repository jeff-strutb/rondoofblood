/*
 * stage12_data.h: zStage 12's objects' tables as the game holds them: the schema of gen/stage12_data.c and gen/stage12_more_data.c,
 * which tools/tablegen writes from the disc (tools/tablegen/gen_stage12.c). data/stage12_tables.c and data/stage12_more_tables.c read
 * them for the rest of the game (their headers say what each is). An array's length is every index its reader can give: the reader's
 * own index in a byte, as the original indexed it, or the values the code gives where the index has a bound of its own (a mask, a held
 * row, a constant, a count).
 */
#ifndef RONDO_STAGE12_DATA_H
#define RONDO_STAGE12_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage12_more_tables.h"
#include "data/stage12_tables.h"

#define STAGE12_SPEW_DIRECTIONS 8
#define STAGE12_SPLASH_PICKS 4
#define STAGE12_PIECES 16                              /* the drip's number is masked to $0F; 8 to 15 are the bytes after the eight speeds */
#define STAGE12_BOX_ROWS 6
#define STAGE12_SHIELD_ROWS 3
#define STAGE12_FACINGS 2                               /* the leader's facing, 0 or 1: the tables by a facing or a way */
#define STAGE12_START_ANGLES 8                          /* facing * 4 + the start argument (0 to 3) */

typedef struct Stage12Data {
    Stage12Speed spew_steps[STAGE12_SPEW_DIRECTIONS];   /* by direction: whole speeds */
    int16_t splash_vx[STAGE12_SPLASH_PICKS];
    int16_t splash_vy[STAGE12_SPLASH_PICKS];
    FrameList sink_list;
    Stage12Speed piece_speeds[STAGE12_PIECES];          /* by the piece's number (0 to $0F) */
    Stage12Box boxes[STAGE12_BOX_ROWS];                 /* by the leader's frame less $43 */
    FrameList cross_list;
    FrameList pop_list;
    FrameList slowing_list;
    FrameList hover_list;
    FrameList burst_list;
    FrameList bit_list;
    uint8_t scatter_steps[STAGE12_FACINGS];                         /* by facing, a byte */
    uint8_t scatter_headings[STAGE12_FACINGS];
    int16_t start_steps[STAGE12_FACINGS];                           /* X speeds (8.8), whole pixels, by facing */
    uint8_t start_angles[STAGE12_START_ANGLES];                         /* by facing * 4 + the start argument, in a byte */
    int16_t above_steps[STAGE12_FACINGS];
    Stage12Pair shield_offsets[STAGE12_SHIELD_ROWS];    /* by the leader's frame less $74 */
} Stage12Data;

extern const Stage12Data stage12_data;

#define STAGE12_TOSS_ENTRIES 8
#define STAGE12_RUSH_BOSSES 5
#define STAGE12_FLICKER_MASKS 8                         /* the timer starts at $70 and counts down: its high nibble is 0 to 7 */
#define STAGE12_RUSH_ADPCM 6                            /* the six values the original lists (the reference's StartSlot16KindByField92_12DAAdpcm) */
#define STAGE12_STREAMER_X 32                           /* eight streamers, four entries each */
#define STAGE12_STREAMER_Y 30                           /* the X table two bytes on: entry number*4+facing is 0 to 29 */
#define STAGE12_CARRIER_ARGS 3                          /* the start argument */
#define STAGE12_SPINNER_ARGS 16                         /* the start argument */
#define STAGE12_BOSS_POINTS 4
#define STAGE12_BOSS_RATES 8
#define STAGE12_CYCLE_PLACES 8
#define STAGE12_THROW_ENTRIES 8
#define STAGE12_DEBRIS 12
#define STAGE12_LEAD_PATTERNS 13
#define STAGE12_LEAD_SCRIPT_COUNTS 4
#define STAGE12_STREAMERS 8
#define STAGE12_SPINNER_LISTS 4
#define STAGE12_LEVEL_YS 8
#define STAGE12_DRIP_PLACES 16
#define STAGE12_WALKER2_PATTERNS 18
#define STAGE12_DATA_PATTERN_WORDS 64                   /* a pattern's words: STAGE12_PATTERN_WORDS (object/stage12_more.h) */

typedef struct Stage12MoreData {
    /* kind $23 */
    FrameList arena_hold_list;
    FrameList arena_shoot_list;
    /* kind $25 */
    uint8_t toss_counts[STAGE12_TOSS_ENTRIES];
    Stage12Speed toss_speeds[STAGE12_TOSS_ENTRIES];
    /* kind $27, by the boss number */
    uint8_t rush_adpcm[STAGE12_RUSH_ADPCM];
    uint8_t rush_kinds[STAGE12_RUSH_BOSSES];
    uint8_t rush_scripts[STAGE12_RUSH_BOSSES];
    /* kind $28 */
    FrameList boss_flash_list;
    FrameList boss_spawn_list;
    FrameList boss_box_list;
    FrameList boss_move_list;
    FrameList boss_end_list;
    uint8_t boss_flicker_masks[STAGE12_FLICKER_MASKS];  /* by the timer's high nibble */
    Stage12Pair boss_points[STAGE12_BOSS_POINTS];       /* X then Y, a byte each */
    uint8_t boss_rates[STAGE12_BOSS_RATES];
    uint8_t boss_cycle[STAGE12_CYCLE_PLACES];
    uint8_t boss_throw_counts[STAGE12_THROW_ENTRIES];
    Stage12Speed boss_throw_speeds[STAGE12_THROW_ENTRIES];
    /* kind $2A, by the debris's number */
    uint8_t debris_waits[STAGE12_DEBRIS];
    Stage12Speed debris_first_steps[STAGE12_DEBRIS];
    int16_t debris_vy[STAGE12_DEBRIS];
    int16_t debris_steps[STAGE12_DEBRIS];
    uint8_t debris_lifts[STAGE12_DEBRIS];
    FrameList debris_list;
    /* kind $2C */
    FrameList lead_walk_list;
    int16_t lead_walk_speeds[STAGE12_FACINGS];                      /* by its way doubled in a byte */
    uint8_t lead_facing_angles[STAGE12_FACINGS];                    /* by its facing */
    uint8_t lead_cycle[STAGE12_CYCLE_PLACES];
    FrameList lead_spit_list;
    FrameList lead_bob_list;
    int16_t lead_launch[STAGE12_FACINGS];                           /* by its facing doubled in a byte: the X speed, both bytes the word's first byte */
    FrameList lead_charge_list;
    int16_t lead_charge_speeds[STAGE12_FACINGS];
    FrameList lead_fall_list;
    uint8_t lead_script_counts[STAGE12_LEAD_SCRIPT_COUNTS];
    TileWord lead_patterns[STAGE12_LEAD_PATTERNS][STAGE12_DATA_PATTERN_WORDS];
    /* kind $2D */
    uint8_t streamer_frames[STAGE12_STREAMERS];
    uint8_t streamer_lags[STAGE12_STREAMERS];
    uint8_t streamer_offsets_x[2][STAGE12_STREAMER_X];                 /* by the state's table, then number * 4 + the lead's facing in a byte */
    uint8_t streamer_offsets_y[2][STAGE12_STREAMER_Y];                 /* two bytes on from the X */
    /* kind $2F */
    FrameList spit_list;
    int16_t spit_steps[STAGE12_FACINGS];                            /* by facing: the X speed (8.8), whole pixels */
    int16_t spit_speeds[STAGE12_FACINGS];
    FrameList spit_fly_list;
    /* kind $31 */
    FrameList walker1_arms_list;
    FrameList walker1_walk_lists[2];                    /* by state less 2 */
    int16_t walker1_walk_speeds[STAGE12_FACINGS];
    uint8_t walker1_cycle[STAGE12_CYCLE_PLACES];
    FrameList walker1_roar_list;
    FrameList walker1_small_list;
    FrameList walker1_big_list;
    FrameList walker1_shoot_list;
    /* kind $34 */
    Stage12Place carrier_places[STAGE12_CARRIER_ARGS];                   /* by its start argument, four bytes each, in a byte */
    int16_t carrier_speeds[STAGE12_CARRIER_ARGS];
    /* kind $35 */
    uint8_t spinner_angles[STAGE12_SPINNER_ARGS];                       /* by its start argument */
    uint8_t spinner_waits[STAGE12_SPINNER_ARGS];
    uint16_t spinner_speeds[STAGE12_SPINNER_ARGS];
    uint8_t spinner_turns[STAGE12_FACINGS];
    FrameList spinner_lists[STAGE12_SPINNER_LISTS];     /* by the angle's bits 5 and 6 */
    /* kind $37 */
    FrameList walker2_walk_list;
    int16_t walker2_walk_speeds[STAGE12_FACINGS];
    uint8_t walker2_cycle[STAGE12_CYCLE_PLACES];
    FrameList walker2_chase_list;
    FrameList walker2_strike_list;
    FrameList walker2_leap_list;
    FrameList walker2_crash_list;
    FrameList walker2_quake_list;
    FrameList walker2_shoot_list;
    FrameList walker2_fall_list;
    uint16_t walker2_level_ys[STAGE12_LEVEL_YS];
    uint8_t walker2_drip_places[STAGE12_DRIP_PLACES];
    TileWord walker2_patterns[STAGE12_WALKER2_PATTERNS][STAGE12_DATA_PATTERN_WORDS];
} Stage12MoreData;

extern const Stage12MoreData stage12_more_data;

#endif
