/*
 * stage5s_data.h: the tables of stage 5's secret route's objects as the game holds them: the schema of gen/stage5s_data.c, which
 * tools/tablegen writes from the disc. data/stage5s_tables.c reads them for the rest of the game (stage5s_tables.h says what each
 * is). An array's length is every index its reader can give: the reader's own index in a byte, as the original indexed it, or the
 * values the game's own code can pass where an index has no bound of its own.
 */
#ifndef RONDO_STAGE5S_DATA_H
#define RONDO_STAGE5S_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage5s_tables.h"

#define STAGE5S_SPIT_TIMERS 22          /* object/stage5s_boss.c spit_scripts: indices 0 to 7 (frame 8) and 8 to 21 (frame $0A) */

typedef struct Stage5sPair {
    uint8_t first, second;
} Stage5sPair;
typedef struct Stage5sWave {
    uint16_t speed, step;
} Stage5sWave;

typedef struct Stage5sData {
    FrameList lists[S5_LISTS];                  /* by Stage5sList */
    uint8_t standing_is_b[256];                 /* by slot $10's state: 1 for S5_LIST_STANDING_B, 0 for _A */
    uint16_t shakes[4];
    Stage5sSpeed waker_steps[128];              /* whole X then Y speeds: by the start argument, at twice it in a byte */
    Stage5sSwing waker_swings[64];              /* by the start argument, at four times it in a byte */
    int16_t spark_vxs[256];                     /* by the facing, in a byte */
    Stage5sHitbox follower_hitboxes[64];        /* by the frame less 5, at four times it in a byte */
    uint8_t bubble_waits[256];
    uint8_t tail_waits[256];
    uint16_t tail_turns[8];
    int16_t tail_lead_vxs[256];
    Stage5sSpeed tail_falls[64];                /* by the part, at four times it in a byte */
    int16_t drop_vxs[256];
    uint8_t bit_waits[256];
    Stage5sSpeed shard_steps[128];               /* by the shard, at twice it in a byte */
    Stage5sSpeed shard_speeds[64];              /* by the shard, at four times it in a byte */
    Stage5sSpeed scatter_speeds[16];
    FrameList swimmer_lists[128];               /* by the phase, at twice it in a byte; only the phases it has */
    int16_t swimmer_vxs[128];                   /* a word at (phase * 4 + facing * 2), in a byte */

    FrameList boss_lists[S5B_LISTS];            /* by Stage5sBossList */
    uint8_t boss_faces[256];                    /* by its state */
    uint8_t boss_hit_rows[256];
    uint8_t boss_hit_states[256];               /* by the row, in a byte */
    uint8_t boss_health_marks[256];             /* by how many it has passed, in a byte */
    uint8_t boss_health_states[256];
    Stage5sHitbox boss_hitboxes[64];            /* by the frame less 5, at four times it in a byte */
    uint8_t boss_move_waits[4];
    Stage5sPair boss_moves[2];                  /* state, then sound, by the random bit */
    uint8_t boss_spit_timers[STAGE5S_SPIT_TIMERS];
    uint8_t boss_swim_picks[16];
    int16_t boss_swim_vxs[4];
    Stage5sWave boss_waves[4];
    uint8_t boss_throw_counts[STAGE5S_BOSS_THROWS];
    Stage5sSpeed boss_throw_speeds[STAGE5S_BOSS_THROWS];
} Stage5sData;

extern const Stage5sData stage5s_data;

#endif
