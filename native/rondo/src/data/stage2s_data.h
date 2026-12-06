/*
 * stage2s_data.h: the tables of stage 2's secret route's objects as the game holds them: the schema of gen/stage2s_data.c, which
 * tools/tablegen writes from the disc. data/stage2s_tables.c reads them for the rest of the game (stage2s_tables.h says what each
 * is). An array's length is every index its reader can give: the reader's own index in a byte, as the original indexed it, or the
 * values the game's own code can pass where an index has no bound of its own.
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
    int16_t follow_vxs[256];                    /* by the place, in a byte */
    uint8_t aim_steps[2];                       /* by the aim's sign: positive or zero, then negative */
    int16_t bouncer_launch_vxs[256];            /* by the facing, in a byte */
    int16_t bouncer_vx_afters[128];             /* a word by the facing, at twice it in a byte */
    FrameList bouncer_list;
    int16_t bouncer_vxs[16];
    int16_t bouncer_vys[8];
    FrameList bouncer_fall_list;
    FrameList bouncer_end_list;
    FrameList struck_list;
    int16_t launch_vxs[256];                    /* by the facing, in a byte */
    int16_t launch_vxs_after[256];              /* the same table two bytes on */
    FrameList fall_list;
    int16_t turn_speeds[128];                   /* by the side at twice it in a byte: the table's byte in both halves */
    FrameList run_list;
    Stage2sSpeed flings[8];

    FrameList boss_lists[BOSS_LISTS];           /* by Stage2sBossList */
    uint8_t boss_frame_lists[256];              /* by the frame less 1, in a byte */
    int16_t boss_walk_speeds[128];              /* by the facing at twice it in a byte: the table's byte in both halves */
    int16_t boss_jump_vxs[128];                 /* a word by the facing, at twice it in a byte */
    uint8_t boss_attack_picks[8];
    uint8_t boss_attr_counts[STAGE2S_BOSS_ATTR_STEPS];
    uint8_t boss_attrs[STAGE2S_BOSS_ATTR_STEPS];
    uint8_t boss_throw_counts[STAGE2S_BOSS_THROWS];
    Stage2sPair boss_throw_speeds[STAGE2S_BOSS_THROWS];         /* X then Y speed */
    TileWord boss_patterns[STAGE2S_BOSS_PATTERNS][STAGE2S_BOSS_PATTERN_WORDS];
} Stage2sData;

extern const Stage2sData stage2s_data;

#endif
