/*
 * stage4s_data.h: the tables of stage 4's secret route's objects as the game holds them: the schema of gen/stage4s_data.c, which
 * tools/tablegen writes from the disc. data/stage4s_tables.c reads them for the rest of the game (stage4s_tables.h says what each
 * is). An array's length is every index its reader can give: the reader's own index in a byte, as the original indexed it, or the
 * values the game's own code can pass where an index has no bound of its own.
 */
#ifndef RONDO_STAGE4S_DATA_H
#define RONDO_STAGE4S_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage4s_tables.h"

#define STAGE4S_HELPERS 5
#define STAGE4S_ERASE_ENTRIES 16                /* the even byte offsets 0 to 30 of a table's entries */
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
    int16_t shard_vxs[128];                     /* by the shard's number, at twice it in a byte */
    uint8_t shard_waits[256];
    uint8_t echo_lags[256];                     /* by the echo's number, in a byte */
    uint8_t echo_lag_shadows[256];
    FrameList echo_lists[128];                  /* by the number at twice it in a byte; only the echoes the boss's helper table starts */
    Stage4sHitbox boss_hitboxes[64];            /* by the frame less 1, at four times it in a byte */
    Stage4sHitbox follower_hitboxes[64];
    Stage4sBobber bobbers[128];                 /* X speed, wait: by the number, at twice it in a byte */
    Stage4sSpeed thrown_speeds[64];             /* by the number, at four times it in a byte */
    FrameList thrown_list;

    FrameList boss_lists[128];                  /* by the index at twice it in a byte; only the indices its code passes */
    uint8_t boss_faces_player[256];             /* by its state */
    uint8_t boss_stunnable[256];
    uint8_t boss_helper_kinds[STAGE4S_HELPERS];
    int16_t boss_walk_vxs[256];                 /* the walk's X speed's whole part in the high byte, 0 below */
    uint8_t boss_move_states[256];
    uint8_t boss_move_waits[4];
    uint8_t boss_move_picks[256];               /* by the health's row and a random nibble, in a byte */
    Stage4sSpeed boss_flights[8];
    uint8_t boss_bounce_picks[16];
    int16_t boss_return_vxs[2];                 /* the X speed back in, whole pixels */
    uint16_t boss_swoop_speeds[4];
    int16_t boss_dash_vxs[2];
    int16_t boss_dash_slows[2];
    int16_t boss_struck_vxs[2];
    Stage4sErase boss_erase[2][STAGE4S_ERASE_ENTRIES][STAGE4S_ERASE_WORDS];    /* by table, entry at twice the index, word */
} Stage4sData;

extern const Stage4sData stage4s_data;

#endif
