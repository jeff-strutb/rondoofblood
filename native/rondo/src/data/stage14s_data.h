/*
 * stage14s_data.h: zStage 14's secret route's objects' tables as the game holds them: the schema of gen/stage14s_data.c, which
 * tools/tablegen writes from the disc (tools/tablegen/gen_stage14s.c, in the secret route's context). data/stage14s_tables.c reads
 * them for the rest of the game (stage14s_tables.h says what each is). An array's length is every index its reader can give: the
 * reader's own index in a byte, as the original indexed it, or the values the game's own code can pass where an index has no
 * bound of its own (gen_stage14s.c says which).
 */
#ifndef RONDO_STAGE14S_DATA_H
#define RONDO_STAGE14S_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage14s_tables.h"

#define STAGE14S_CRIES 5                /* the boss's cry cues, numbered 0 to 4 (object/stage14s_boss.c) */
#define STAGE14S_BOSS_PATTERNS 10u      /* the patterns its dissolve walks: g.stream_count is set to $000A */

typedef struct Stage14sPoint {
    uint16_t x, y;
} Stage14sPoint;

typedef struct Stage14sSpeed {
    int16_t vx, vy;
} Stage14sSpeed;

typedef struct Stage14sData {
    FrameList boss_lists[S14B_LISTS];                   /* by Stage14sBossList */
    uint8_t boss_cry_counts[STAGE14S_CRIES];
    uint8_t boss_cry_scripts[STAGE14S_CRIES];
    Stage14sPoint boss_points[64];                      /* by the point, four bytes each, in a byte */
    uint8_t boss_call_kinds[256];
    int16_t boss_recoil_vx[128];                        /* by the facing, a word each, in a byte */
    TileWord boss_patterns[STAGE14S_BOSS_PATTERNS][STAGE14S_BOSS_PATTERN_WORDS];

    FrameList lists[S14_LISTS];                         /* by Stage14sList */
    int16_t spit_vx[4];
    int16_t spit_vy[4];
    uint8_t arm_steps[256];
    uint8_t segment_waits[256];
    uint8_t segment_frames[256];
    int16_t hand_steps[256];                            /* X speeds, whole pixels */
    uint8_t pull_ease[2];
    uint8_t shard_frames[256];
    Stage14sSpeed shard_speeds[64];                     /* by the start argument, four bytes each, in a byte */
} Stage14sData;

extern const Stage14sData stage14s_data;

#endif
