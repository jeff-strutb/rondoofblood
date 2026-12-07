/*
 * stage8s_data.h: zStage 8's secret route's objects' tables as the game holds them: the schema of gen/stage8s_data.c, which
 * tools/tablegen writes from the disc (tools/tablegen/gen_stage8s.c, in the secret route's context). data/stage8s_tables.c reads
 * them for the rest of the game (stage8s_tables.h says what each is). An array's length is the table's own entry count (the next
 * table or the code that follows it in the overlay, or the game's own range of the index); its reader stops with a message on an
 * index past it.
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
    int16_t swing_steps[2];                             /* by the facing, 0 or 1 */
    int16_t swing_vx[2];
    uint16_t swing_ys[6];                               /* by the swings made (the game gives 1 to 4): the six words $B8C0 to $B8CB, before code */
    uint8_t rain_frames[4];
    uint8_t rain_sizes[4];
    int16_t rain_vx[16];
    Stage8sHitbox boss_boxes[78];                       /* by the frame less 1: 78 rows, $C024 to $C15B (the boss's frames are 1 to $44) */
    uint8_t bat_angles[7];                               /* by the start argument 0 to 6 (the table at $BDA1; code follows) */
    Stage8sStep shard_steps[15];                        /* by the start argument 0 to 14, a pair each ($BE2F to $BE4C) */
    Stage8sSpeed shard_speeds[15];                       /* by the start argument 0 to 14, four bytes each ($BE4D to $BE88) */
    int16_t shard_bounces[3];                           /* by the bounces 0 to 2, a word each */

    uint8_t boss_faces[16];                              /* by state: the 16 bytes $B089 to $B098, before code (the game gives 0 to 7) */
    Stage8sHitbox boss_own_boxes[78];                   /* by the frame less 1: 78 rows, $BEEC to $C023 */
    int16_t boss_walk_vx[2];                             /* by the direction, 0 or 1 */
    uint8_t boss_walk_turns[2];                          /* by the state less 4 (states 4 and 5) */
    uint8_t boss_walk_waits[4];
    uint8_t boss_attack_picks[48];                      /* by the health row (0, 16, 32) plus the attack count's low nibble ($B3F8 to $B427) */
    uint8_t boss_attack_steps[6];                       /* by the pick 0 to 5 ($B428 to $B42D; code follows) */
    int16_t boss_lunge_vx[2];                            /* by the facing, 0 or 1 */
    Stage8sSpeed boss_leaps[8];                         /* by the distance's eighth 0 to 7 ($B4C9 to $B4E8) */
    uint8_t boss_throw_counts[STAGE8S_THROW_COUNTS];
    uint8_t boss_drop_xs[16];
    uint16_t boss_quake_ys[8];
    TileWord boss_patterns[STAGE8S_BOSS_PATTERNS][STAGE8S_BOSS_PATTERN_WORDS];
} Stage8sData;

extern const Stage8sData stage8s_data;

#endif
