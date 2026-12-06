/*
 * stage10s_data.h: zStage 10's secret route's objects' tables as the game holds them: the schema of gen/stage10s_data.c, which
 * tools/tablegen writes from the disc (tools/tablegen/gen_stage10s.c, in the secret route's context). data/stage10s_tables.c reads
 * them for the rest of the game (stage10s_tables.h says what each is). An array's length is every index its reader can give: the
 * reader's own index in a byte, as the original indexed it, or the values the game's own code can pass where an index has no
 * bound of its own (gen_stage10s.c says which).
 */
#ifndef RONDO_STAGE10S_DATA_H
#define RONDO_STAGE10S_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage10s_tables.h"

#define STAGE10S_LIST_SLOTS 128         /* the risers' list pointer table's words, by the list's number doubled in a byte */
#define STAGE10S_RISE_CUES 0x16         /* the counts the boss's rise cues scripts at, numbered 0 to $15 (object/stage10s_boss.c) */
#define STAGE10S_ROAR_CUES 8            /* and its roar's, 0 to 7 */
#define STAGE10S_BOSS_PATTERNS 14u      /* the patterns its dissolve walks: g.stream_count is set to $000E */

typedef struct Stage10sSeeker {
    int16_t step_x, step_y;                             /* whole speeds (the original bytes are their high bytes, the low byte 0) */
    uint8_t angle;
} Stage10sSeeker;

typedef struct Stage10sData {
    FrameList lists[S10_LISTS];                         /* by Stage10sList */
    int16_t hopper_vx[128];                             /* by the facing, a word each, in a byte */
    Stage10sBox arm_boxes[64];                          /* by the frame less $A6, four bytes each, in a byte */
    int16_t chip_step_x[256];
    uint8_t chip_angle_base[2];
    uint8_t bat_angle_base[2];
    uint8_t bat_counts[4];
    uint8_t bat_counts_armed[4];
    uint16_t bat_speeds[4];
    uint16_t spore_speeds[4];
    Stage10sSeeker seekers[64];                         /* by the number, four bytes each, in a byte */
    uint8_t riser_list_numbers[8];
    int16_t riser_dx[8];
    uint16_t riser_turns[8];
    FrameList riser_lists[STAGE10S_LIST_SLOTS];         /* by number; only those the numbers table gives */

    FrameList boss_lists[S10B_LISTS];                   /* by Stage10sBossList */
    uint8_t boss_cues[256];                             /* by the frame less 1 */
    uint8_t boss_rise_cues[STAGE10S_RISE_CUES];
    uint8_t boss_roar_cues[STAGE10S_ROAR_CUES];
    uint16_t boss_target_x[8];
    uint16_t boss_target_y[8];
    uint8_t boss_landing_x[2];
    Stage10sBox boss_boxes[64];                         /* by the frame less $94, four bytes each, in a byte */
    int16_t boss_walk_vx[128];                          /* by the facing, a word each, in a byte */
    int16_t boss_leap_vx[128];
    int16_t boss_stomp_vx[128];
    TileWord boss_patterns[STAGE10S_BOSS_PATTERNS][STAGE10S_BOSS_PATTERN_WORDS];
} Stage10sData;

extern const Stage10sData stage10s_data;

#endif
