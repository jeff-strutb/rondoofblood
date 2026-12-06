/*
 * stage8s_data.h: zStage 8's secret route's objects' tables as the game holds them: the schema of gen/stage8s_data.c, which
 * tools/tablegen writes from the disc (tools/tablegen/gen_stage8s.c, in the secret route's context). data/stage8s_tables.c reads
 * them for the rest of the game (stage8s_tables.h says what each is). An array's length is every index its reader can give: the
 * reader's own index in a byte, as the original indexed it, or the values the game's own code can pass where an index has no
 * bound of its own (gen_stage8s.c says which).
 */
#ifndef RONDO_STAGE8S_DATA_H
#define RONDO_STAGE8S_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage8s_tables.h"

#define STAGE8S_THROW_COUNTS 3          /* the throw's hold counts, numbered 0 to 2 (object/stage8s_boss.c throw_swingers) */

typedef struct Stage8sStep {
    int16_t x, y;                       /* a first step's X and Y speeds (8.8) */
} Stage8sStep;

typedef struct Stage8sData {
    FrameList lists[S8_LISTS];                          /* by Stage8sList */
    int16_t swing_steps[256];
    int16_t swing_vx[256];
    uint16_t swing_ys[128];                             /* by the swings, a word each, in a byte */
    uint8_t rain_frames[4];
    uint8_t rain_sizes[4];
    int16_t rain_vx[16];
    Stage8sHitbox boss_boxes[256];                      /* by the frame less 1, four bytes each, from the table's start (not in a byte) */
    uint8_t bat_angles[256];
    Stage8sStep shard_steps[128];                       /* by the start argument, a pair each, in a byte */
    Stage8sSpeed shard_speeds[64];                      /* by the start argument, four bytes each, in a byte */
    int16_t shard_bounces[128];                         /* by the bounces, a word each, in a byte */

    uint8_t boss_faces[256];                            /* by the state */
    Stage8sHitbox boss_own_boxes[128];                  /* by the frame less 1, doubled in a byte and added twice: four bytes each */
    int16_t boss_walk_vx[128];                          /* by the direction, a word each, in a byte */
    uint8_t boss_walk_turns[256];
    uint8_t boss_walk_waits[4];
    uint8_t boss_attack_picks[256];
    uint8_t boss_attack_steps[256];
    int16_t boss_lunge_vx[256];
    Stage8sSpeed boss_leaps[64];                        /* by the distance's eighth, four bytes each, in a byte */
    uint8_t boss_throw_counts[STAGE8S_THROW_COUNTS];
    uint8_t boss_drop_xs[16];
    uint16_t boss_quake_ys[8];
    TileWord boss_patterns[STAGE8S_BOSS_PATTERNS][STAGE8S_BOSS_PATTERN_WORDS];
} Stage8sData;

extern const Stage8sData stage8s_data;

#endif
