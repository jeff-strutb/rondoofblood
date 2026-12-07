/*
 * stage9s_data.h: zStage 9's secret route's objects' tables as the game holds them: the schema of gen/stage9s_data.c, which
 * tools/tablegen writes from the disc (tools/tablegen/gen_stage9s.c, in the secret route's context). data/stage9s_tables.c reads
 * them for the rest of the game (stage9s_tables.h says what each is). An array's length is the table's own entry count; its reader
 * stops with a message on an index past it.
 */
#ifndef RONDO_STAGE9S_DATA_H
#define RONDO_STAGE9S_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage9s_tables.h"

#define STAGE9S_LISTS 7                 /* the kinds' list table's words: list numbers 0 to 6 (the table at $BA0A) */
#define STAGE9S_BOSS_LISTS 16           /* the boss's list table's words: list numbers 0 to 15 (the table at $C585) */

typedef struct Stage9sData {
    FrameList lists[STAGE9S_LISTS];                     /* by number; only those the kinds step */
    Stage9sSpeed break_speeds[4];                       /* by the piece 0 to 3 (two word tables) */
    uint8_t hanging_frames[5];                           /* by the start argument 0 to 4 */
    uint8_t hanging_waits[5];
    uint8_t drop_lists[4];                               /* by the start argument 0 to 3 */
    uint8_t drop_facings[4];
    int16_t drop_steps_x[4];                           /* whole speeds (the original table bytes are their high bytes, the low byte 0) */
    Stage9sSpeed drop_speeds[4];
    int16_t drop_spark_vxs[4];
    uint8_t shard_frames[7];                              /* by the start argument 0 to 6 */
    int16_t shard_steps_x[7];
    int16_t shard_steps_y[7];
    Stage9sSpeed shard_speeds[7];
    uint8_t piece_frames[2];                              /* by the start argument 0 or 1 */
    Stage9sSpeed piece_speeds[2];
    uint8_t piece_floors[2];
    Stage9sSpeed rising_speeds[4];

    FrameList boss_lists[STAGE9S_BOSS_LISTS];            /* by number; only those the boss sets */
    uint8_t boss_hittable[15];                          /* by the state 0 to $0E */
    Stage9sBox boss_boxes[48];                          /* by the frame 0 to 47 (the box-number table $C545..$C574) */
    uint8_t boss_turns[25];                            /* by the list step after a new frame: 1 to 24 of the tease list (the table at $BD60) */
    int16_t boss_wall_dx[4];                            /* the four words (the original indexes it by byte offset 0, 2, 4, 6) */
    int16_t boss_hop_vx[4];
    int16_t boss_throw_slowing[2];                     /* by the facing, 0 or 1 */
    int16_t boss_lunge_slowing[2];
    int16_t boss_hurt_slowing[2];
} Stage9sData;

extern const Stage9sData stage9s_data;

#endif
