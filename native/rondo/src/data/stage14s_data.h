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
#define STAGE14S_POINTS 8               /* $B510 to $B52F: points 0 to 7, then a list */
#define STAGE14S_CALL_KINDS 4           /* $B56B: four kinds, then code */
#define STAGE14S_PAIR 2                 /* a facing or a hand: 0 or 1 */
#define STAGE14S_ARM_STEPS 10           /* $B95B: the head's frame less $0C, then code */
#define STAGE14S_SEGMENTS 5             /* $BA73 and $BA78: five segments */
#define STAGE14S_SHARDS 6               /* $BD2A and $BD30: the pieces 0 to 5 */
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
    Stage14sPoint boss_points[STAGE14S_POINTS];                 /* by the point */
    uint8_t boss_call_kinds[STAGE14S_CALL_KINDS];
    int16_t boss_recoil_vx[STAGE14S_PAIR];                  /* by the facing */
    TileWord boss_patterns[STAGE14S_BOSS_PATTERNS][STAGE14S_BOSS_PATTERN_WORDS];

    FrameList lists[S14_LISTS];                         /* by Stage14sList */
    int16_t spit_vx[4];
    int16_t spit_vy[4];
    uint8_t arm_steps[STAGE14S_ARM_STEPS];
    uint8_t segment_waits[STAGE14S_SEGMENTS];
    uint8_t segment_frames[STAGE14S_SEGMENTS];
    int16_t hand_steps[STAGE14S_PAIR];                           /* X speeds, whole pixels */
    uint8_t pull_ease[2];
    uint8_t shard_frames[STAGE14S_SHARDS];
    Stage14sSpeed shard_speeds[STAGE14S_SHARDS];                /* by the start argument */
} Stage14sData;

extern const Stage14sData stage14s_data;

#endif
