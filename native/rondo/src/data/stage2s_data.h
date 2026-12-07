/*
 * stage2s_data.h: the tables of stage 2's secret route's objects as the game holds them: the schema of gen/stage2s_data.c, which
 * tools/tablegen writes from the disc. data/stage2s_tables.c reads them for the rest of the game (stage2s_tables.h says what each
 * is). An array's length is the table's own entry count (as the original's tables lie on the disc: the next table or code starts
 * where each ends); a reader checks its index against it.
 */
#ifndef RONDO_STAGE2S_DATA_H
#define RONDO_STAGE2S_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage2s_tables.h"

typedef struct Stage2sPair {
    int16_t vx, vy;                     /* a piece's speeds, 8.8 */
} Stage2sPair;

typedef struct Stage2sData {
    int16_t follow_vxs[4];                      /* by the place, 0 to 3 (the follower's slot and its leader's facing) */
    uint8_t aim_steps[2];                       /* by the aim's sign: positive or zero, then negative */
    int16_t bouncer_launch_vxs[2];              /* by the facing */
    int16_t bouncer_vx_afters[2];               /* a word by the facing */
    FrameList bouncer_list;
    int16_t bouncer_vxs[16];
    int16_t bouncer_vys[8];
    FrameList bouncer_fall_list;
    FrameList bouncer_end_list;
    FrameList struck_list;
    int16_t launch_vxs[2];                      /* by the facing */
    int16_t launch_vxs_after[2];                /* the same table two bytes on */
    FrameList fall_list;
    int16_t turn_speeds[2];                     /* by the side (the original's byte at twice it): the table's byte in both halves */
    FrameList run_list;
    Stage2sSpeed flings[8];

    FrameList boss_lists[BOSS_LISTS];           /* by Stage2sBossList */
    uint8_t boss_frame_lists[64];               /* by the frame less 1 (frames 1 to $40) */
    int16_t boss_walk_speeds[2];                /* by the facing (the original's byte at twice it): the table's byte in both halves */
    int16_t boss_jump_vxs[2];                   /* a word by the facing */
    uint8_t boss_attack_picks[8];
    uint8_t boss_attr_counts[STAGE2S_BOSS_ATTR_STEPS];
    uint8_t boss_attrs[STAGE2S_BOSS_ATTR_STEPS];
    uint8_t boss_throw_counts[STAGE2S_BOSS_THROWS];
    Stage2sPair boss_throw_speeds[STAGE2S_BOSS_THROWS];         /* X then Y speed */
    TileWord boss_patterns[STAGE2S_BOSS_PATTERNS][STAGE2S_BOSS_PATTERN_WORDS];
} Stage2sData;

extern const Stage2sData stage2s_data;

#endif
