/*
 * stage6s_data.h: the tables of stage 6's secret route's objects as the game holds them: the schema of gen/stage6s_data.c, which
 * tools/tablegen writes from the disc. data/stage6s_tables.c reads them for the rest of the game (stage6s_tables.h says what each
 * is). An array's length is every index its reader can give: the reader's own index in a byte, as the original indexed it, or the
 * values the game's own code can pass where an index has no bound of its own.
 */
#ifndef RONDO_STAGE6S_DATA_H
#define RONDO_STAGE6S_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage6s_tables.h"

#define STAGE6S_COLLAPSE_SCRIPTS 3      /* object/stage6s_boss.c: the frame less $48, only when it is below 3 */

typedef struct Stage6sPair {
    uint8_t first, second;
} Stage6sPair;
typedef struct Stage6sWake {
    uint8_t frame, script, wait;
} Stage6sWake;

typedef struct Stage6sData {
    FrameList lists[S6_LISTS];                  /* by Stage6sList */
    Stage6sScatter scatters[32];                /* by the piece, at eight times it in a byte */
    uint16_t shakes[4];
    uint16_t column_shakes[4];
    Stage6sPair wall_cracks[128];               /* the Y offset, then the frame: by the cracks, at twice it in a byte */
    int16_t wall_piece_vxs[2];                  /* whole speeds (the original wrote their high bytes alone: its fractions are 0 there) */
    int16_t flame_vxs[256];                     /* by the facing, in a byte */
    Stage6sPair flame_sizes[128];               /* half width, then half height: by the frame less 1, at twice it in a byte */
    int16_t leap_vxs[256];
    Stage6sSpeed leap_speeds[64];               /* by the leaper's number, at four times it in a byte */
    Stage6sHitbox follower_hitboxes[64];        /* by the frame less 1, at four times it in a byte */
    uint8_t column_frames[2];
    uint8_t block_waits[256];                   /* by the start argument, in a byte */
    TileWord dissolve[STAGE6S_DISSOLVE_PATTERNS][STAGE6S_DISSOLVE_WORDS];
    MapPlace floor_places[256];                 /* by the place byte */

    FrameList boss_lists[S6B_LISTS];            /* by Stage6sBossList */
    uint8_t boss_faces[256];                    /* by its state */
    uint8_t boss_damage_rows[256];
    uint8_t boss_staggers[256];
    Stage6sHitbox boss_hitboxes[64];            /* by the frame less 1, at four times it in a byte */
    Stage6sWake boss_wake_steps[64];            /* by the step, at four times it in a byte */
    int8_t boss_walk_speeds[256];                /* the whole part of the X speed (pixels a frame), by direction */
    uint8_t boss_walk_lengths[4];
    uint8_t boss_move_states[256];
    uint8_t boss_move_picks[256];               /* by the health's row and a random nibble, in a byte */
    Stage6sSpeed boss_leaps[64];                /* by the distance over 32, at four times it in a byte */
    int8_t boss_charge_steps[256];                /* the whole part of the X speed (pixels a frame) */
    int16_t boss_charge_run_vxs[256];
    int16_t boss_stomp_hop_vxs[256];
    int8_t boss_jab_steps[256];                   /* the whole part of the X speed (pixels a frame) */
    int16_t boss_struck_vxs[128];               /* a word by the facing, at twice it in a byte */
    int16_t boss_stagger_vxs[256];
    int16_t boss_topple_vxs[256];
    int16_t boss_bounce_vys[128];               /* a word by the count, at twice it in a byte */
    uint8_t boss_throw_counts[STAGE6S_BOSS_THROWS];
    int16_t boss_throw_vxs[STAGE6S_BOSS_THROWS];
    int16_t boss_throw_vys[STAGE6S_BOSS_THROWS];
    uint8_t boss_collapse_scripts[STAGE6S_COLLAPSE_SCRIPTS];
    MapPlace slam_places[256];                  /* by the column byte */
} Stage6sData;

extern const Stage6sData stage6s_data;

#endif
