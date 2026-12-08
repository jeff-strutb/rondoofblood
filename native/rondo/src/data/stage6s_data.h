/*
 * stage6s_data.h: the tables of stage 6's secret route's objects as the game holds them: the schema of gen/stage6s_data.c, which
 * tools/tablegen writes from the disc. data/stage6s_tables.c reads them for the rest of the game (stage6s_tables.h says what each
 * is). An array's length is the table's own length on the disc (to the next table or routine of the overlay); a reader given an
 * index outside it names itself and stops. The two hit-box tables keep their 64 rows: the original's byte offset wraps there.
 */
#ifndef RONDO_STAGE6S_DATA_H
#define RONDO_STAGE6S_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage6s_tables.h"

#define STAGE6S_WAKE_STEPS 18           /* the 17 steps and the end mark's row (frame $FF) the wake loop reads after them */
#define STAGE6S_COLLAPSE_SCRIPTS 3      /* object/stage6s_boss.c: the frame less $48, only when it is below 3 */

typedef struct Stage6sPair {
    uint8_t first, second;
} Stage6sPair;
typedef struct Stage6sWake {
    uint8_t frame, script, wait;
} Stage6sWake;

typedef struct Stage6sData {
    FrameList lists[S6_LISTS];                  /* by Stage6sList */
    Stage6sScatter scatters[24];                /* by the piece (eight bytes a piece: SCATTERS $ABE8, 192 bytes) */
    uint16_t shakes[4];
    uint16_t column_shakes[4];
    Stage6sPair wall_cracks[3];                  /* the Y offset, then the frame: by the cracks (WALL_CRACKS $AE02, 6 bytes) */
    int16_t wall_piece_vxs[2];                  /* whole speeds (the original wrote their high bytes alone: its fractions are 0 there) */
    int16_t flame_vxs[2];                       /* by the facing */
    Stage6sPair flame_sizes[2];                  /* half width, then half height: by the frame less 1 (FLAME_SIZES $BF51, 4 bytes) */
    int16_t leap_vxs[2];                        /* by the facing */
    Stage6sSpeed leap_speeds[5];                /* by the leaper's number (LEAP_SPEEDS $BF9D, 20 bytes) */
    Stage6sHitbox follower_hitboxes[64];        /* by the frame less 1, at four times it in a byte: the original's offset wraps at 64 rows (FOLLOWER_HITBOXES $C33B) */
    uint8_t column_frames[2];
    uint8_t block_waits[13];                    /* by the start argument (BLOCK_WAITS $C0C0, 13 bytes) */
    TileWord dissolve[STAGE6S_DISSOLVE_PATTERNS][STAGE6S_DISSOLVE_WORDS];
    MapPlace floor_places[256];                 /* by the place byte */

    FrameList boss_lists[S6B_LISTS];            /* by Stage6sBossList */
    uint8_t boss_faces[24];                     /* by its state (BOSS_FACES $B596, 24 bytes) */
    uint8_t boss_damage_rows[16];                /* by its state (16 bytes) */
    uint8_t boss_staggers[16];                    /* by its state (16 bytes) */
    Stage6sHitbox boss_hitboxes[64];            /* by the frame less 1, at four times it in a byte: the original's offset wraps at 64 rows (the table has 77) */
    Stage6sWake boss_wake_steps[STAGE6S_WAKE_STEPS]; /* by the step: 17 steps, then the end mark's frame $FF (BOSS_WAKE_STEPS $B729, 69 bytes) */
    int8_t boss_walk_speeds[2];                 /* the whole part of the X speed (pixels a frame), by direction */
    uint8_t boss_walk_lengths[4];
    uint8_t boss_move_states[5];
    uint8_t boss_move_picks[53];                /* by the health's row and a random nibble (BOSS_MOVE_PICKS $B8A2, 53 bytes) */
    Stage6sSpeed boss_leaps[8];                 /* by the distance over 32 (BOSS_LEAPS $B93F, 32 bytes) */
    int8_t boss_charge_steps[2];               /* the whole part of the X speed (pixels a frame) */
    int16_t boss_charge_run_vxs[2];
    int16_t boss_stomp_hop_vxs[2];
    int8_t boss_jab_steps[2];                  /* the whole part of the X speed (pixels a frame) */
    int16_t boss_struck_vxs[2];                 /* a word by the facing */
    int16_t boss_stagger_vxs[2];
    int16_t boss_topple_vxs[2];
    int16_t boss_bounce_vys[3];                 /* a word by the count (BOSS_BOUNCES $BE83, 6 bytes) */
    uint8_t boss_throw_counts[STAGE6S_BOSS_THROWS];
    int16_t boss_throw_vxs[STAGE6S_BOSS_THROWS];
    int16_t boss_throw_vys[STAGE6S_BOSS_THROWS];
    uint8_t boss_collapse_scripts[STAGE6S_COLLAPSE_SCRIPTS];
    MapPlace slam_places[64];                   /* by the column, 0 to 63 */
    uint8_t slam_mark_kind;                     /* the terrain kind of the tile the slam marks the floor with */
    uint8_t floor_blank_kind;                   /* and of the blank tile the burnt floor takes */
} Stage6sData;

extern const Stage6sData stage6s_data;

#endif
