/*
 * stage9s_data.h: zStage 9's secret route's objects' tables as the game holds them: the schema of gen/stage9s_data.c, which
 * tools/tablegen writes from the disc (tools/tablegen/gen_stage9s.c, in the secret route's context). data/stage9s_tables.c reads
 * them for the rest of the game (stage9s_tables.h says what each is). An array's length is every index its reader can give: the
 * reader's own index in a byte, as the original indexed it, or the values the game's own code can pass where an index has no
 * bound of its own (gen_stage9s.c says which).
 */
#ifndef RONDO_STAGE9S_DATA_H
#define RONDO_STAGE9S_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage9s_tables.h"

#define STAGE9S_LIST_SLOTS 128          /* a list pointer table's words, by the list's number doubled in a byte */

typedef struct Stage9sData {
    FrameList lists[STAGE9S_LIST_SLOTS];                /* by number; only those the kinds step */
    Stage9sSpeed break_speeds[128];                     /* by the piece doubled in a byte (two word tables) */
    uint8_t hanging_frames[256];
    uint8_t hanging_waits[256];
    uint8_t drop_lists[256];
    uint8_t drop_facings[256];
    int16_t drop_steps_x[256];                         /* whole speeds (the original table bytes are their high bytes, the low byte 0) */
    Stage9sSpeed drop_speeds[128];
    int16_t drop_spark_vxs[256];
    uint8_t shard_frames[256];
    int16_t shard_steps_x[256];
    int16_t shard_steps_y[256];
    Stage9sSpeed shard_speeds[128];
    uint8_t piece_frames[256];
    Stage9sSpeed piece_speeds[128];
    uint8_t piece_floors[256];
    Stage9sSpeed rising_speeds[4];

    FrameList boss_lists[STAGE9S_LIST_SLOTS];           /* by number; only those the boss sets */
    uint8_t boss_hittable[256];                         /* by the state */
    Stage9sBox boss_boxes[256];                         /* by the frame */
    uint8_t boss_turns[256];                            /* by the list step */
    int16_t boss_wall_dx[256];                          /* a word at the byte offset the index gives */
    int16_t boss_hop_vx[4];
    int16_t boss_throw_slowing[128];                    /* by the facing doubled in a byte */
    int16_t boss_lunge_slowing[128];
    int16_t boss_hurt_slowing[128];
} Stage9sData;

extern const Stage9sData stage9s_data;

#endif
