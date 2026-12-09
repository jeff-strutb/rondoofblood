/*
 * stage4s_data.h: the tables of stage 4's secret route's objects as the game holds them: the schema of gen/stage4s_data.c, which
 * tools/tablegen writes from the disc. data/stage4s_tables.c reads them for the rest of the game (stage4s_tables.h says what each
 * is). An array's length is the table's own entry count on the disc (tools/tablegen/gen_stage4s.c gives the extent of each, from where
 * the next table or code begins); a reader checks its index against it and faults past it (system/fault.h).
 */
#ifndef RONDO_STAGE4S_DATA_H
#define RONDO_STAGE4S_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage4s_tables.h"

#define STAGE4S_HELPERS 5
#define STAGE4S_ERASE_ENTRIES 18                /* the address words $BD0B to $BD2F, where code begins: the table's own extent (36 bytes) */
#define STAGE4S_ERASE_SECOND 8                  /* the second table starts sixteen bytes (eight words) on from the first */
#define STAGE4S_ERASE_WORDS 64                  /* word 0 to 63: a row's low nibble plus sixteen a quarter */

typedef struct Stage4sBobber {
    int16_t vx;                         /* the X speed, 8.8 */
    uint8_t wait;
} Stage4sBobber;

/* A word of the graphics' erasure: the tile word, and whether the entry names one at all. */
typedef struct Stage4sErase {
    TileWord at;
    uint8_t present;
} Stage4sErase;

typedef struct Stage4sData {
    FrameList faller_list;
    FrameList waker_lists[2];                   /* by whether the boss is beaten */
    FrameList waker_fall_list;
    int16_t shard_vxs[4];                       /* by the shard's number */
    uint8_t shard_waits[4];
    uint8_t echo_lags[4];                       /* by the echo's number */
    uint8_t echo_lag_shadows[4];
    FrameList echo_lists[4];                    /* by the echo's number: the boss's four echo helpers */
    Stage4sHitbox boss_hitboxes[58];            /* by the frame less 1 */
    Stage4sHitbox follower_hitboxes[58];
    Stage4sBobber bobbers[3];                   /* X speed, wait: by the number */
    Stage4sSpeed thrown_speeds[16];             /* by the number */
    FrameList thrown_list;

    FrameList boss_lists[11];                   /* by the index */
    uint8_t boss_faces_player[24];              /* by its state */
    uint8_t boss_stunnable[24];
    uint8_t boss_helper_kinds[STAGE4S_HELPERS];
    int16_t boss_walk_vxs[2];                   /* the walk's X speed by its direction */
    uint8_t boss_move_states[8];
    uint8_t boss_move_waits[4];
    uint8_t boss_move_picks[48];                /* by the health's row (three rows) and a random nibble */
    Stage4sSpeed boss_flights[8];
    uint8_t boss_bounce_picks[16];
    int16_t boss_return_vxs[2];                 /* the X speed back in, whole pixels */
    uint16_t boss_swoop_speeds[4];
    int16_t boss_dash_vxs[2];
    int16_t boss_dash_slows[2];
    int16_t boss_struck_vxs[2];
    Stage4sErase boss_erase[STAGE4S_ERASE_ENTRIES][STAGE4S_ERASE_WORDS];    /* by the address word (the second table's start eight on), word */
} Stage4sData;

extern const Stage4sData stage4s_data;

#endif
