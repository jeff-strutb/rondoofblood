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

#define STAGE10S_LIST_SLOTS 2           /* the risers' list pointer table's words, by the list's number ($C4C1 to $C4C5) */
#define STAGE10S_BOSS_CUES 169          /* the boss's cue table: frames 1 to $A9, a byte each ($B1A9 to $B252, where code begins) */
#define STAGE10S_BOSS_CUES_PAST 4       /* the bytes after it that the boss's frames $AA to $AD index (see boss_cues_past) */
#define STAGE10S_BOSS_BOXES 26          /* the boss's boxes: frames $94 to $AD, four bytes each ($B958 to $B9C0, where code begins) */
#define STAGE10S_RISE_CUES 0x16         /* the counts the boss's rise cues scripts at, numbered 0 to $15 (object/stage10s_boss.c) */
#define STAGE10S_ROAR_CUES 8            /* and its roar's, 0 to 7 */
#define STAGE10S_BOSS_PATTERNS 14u      /* the patterns its dissolve walks: g.stream_count is set to $000E */

typedef struct Stage10sSeeker {
    int16_t step_x, step_y;                             /* whole speeds (the original bytes are their high bytes, the low byte 0) */
    uint8_t angle;
} Stage10sSeeker;

typedef struct Stage10sData {
    FrameList lists[S10_LISTS];                         /* by Stage10sList */
    int16_t hopper_vx[2];                               /* by the facing, a word each ($BE55) */
    Stage10sBox arm_boxes[8];                           /* by the frame less $A6, four bytes each ($BF2F to $BF4F) */
    int16_t chip_step_x[2];                              /* by the facing ($BFC9) */
    uint8_t chip_angle_base[2];
    uint8_t bat_angle_base[2];
    uint8_t bat_counts[4];
    uint8_t bat_counts_armed[4];
    uint16_t bat_speeds[4];
    uint16_t spore_speeds[4];
    Stage10sSeeker seekers[6];                          /* by the number 0 to 5 (slots $13 to $18), four bytes each ($C275 to $C28D) */
    uint8_t riser_list_numbers[8];
    int16_t riser_dx[8];
    uint16_t riser_turns[8];
    FrameList riser_lists[STAGE10S_LIST_SLOTS];         /* by number */

    FrameList boss_lists[S10B_LISTS];                   /* by Stage10sBossList */
    uint8_t boss_cues[STAGE10S_BOSS_CUES];              /* by the frame less 1 */
    /* The boss (kind $A5) cues its frame's byte on every frame (calls_b11.c:895, PieceChannelByFrame10CB), and its crouch list (frames
       $94 to $AD) shows frames $AA to $AD, whose indexes (169 to 172) lie past the table: the original reads the four bytes of the code
       that follows it ($B252 to $B255) as their cues, and this holds those bytes. */
    uint8_t boss_cues_past[STAGE10S_BOSS_CUES_PAST];
    uint8_t boss_rise_cues[STAGE10S_RISE_CUES];
    uint8_t boss_roar_cues[STAGE10S_ROAR_CUES];
    uint16_t boss_target_x[8];
    uint16_t boss_target_y[8];
    uint8_t boss_landing_x[2];
    Stage10sBox boss_boxes[STAGE10S_BOSS_BOXES];        /* by the frame less $94, four bytes each */
    int16_t boss_walk_vx[4];                            /* words from $BB48 to $BB4F, then code; the walk reads the first two by the facing */
    int16_t boss_leap_vx[2];                            /* ($BB87) */
    int16_t boss_stomp_vx[2];                           /* by the side ($BC27) */
    TileWord boss_patterns[STAGE10S_BOSS_PATTERNS][STAGE10S_BOSS_PATTERN_WORDS];
} Stage10sData;

extern const Stage10sData stage10s_data;

#endif
