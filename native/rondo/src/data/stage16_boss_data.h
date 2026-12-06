/*
 * stage16_boss_data.h: stage 16's boss's tables as the game holds them: the schema of gen/stage16_boss_data.c, which tools/tablegen
 * writes from the disc. data/stage16_boss_tables.c reads them for the rest of the game (stage16_boss_tables.h says what each is). An
 * array's length is every index its reader can give: the reader's own index in a byte or mask, as the original indexed it.
 */
#ifndef RONDO_STAGE16_BOSS_DATA_H
#define RONDO_STAGE16_BOSS_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage16_boss_tables.h"

typedef struct Stage16BossData {
    FrameList lists[S16B_LISTS];                /* by Stage16BossList */
    uint8_t channels[256];                      /* by the frame less $52, in a byte */
    uint8_t hit_times[256];                     /* by the hit, in a byte */
    uint8_t drop_xs[8];
    uint8_t after_cues[16];
    int16_t launch_vxs[2];
    uint8_t cycle_states[16];
    int16_t hop_vxs[2];
    int16_t walk_vxs[2];
    uint8_t choices[8];
} Stage16BossData;

extern const Stage16BossData stage16_boss_data;

#endif
