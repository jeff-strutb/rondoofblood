/*
 * stage6_a_data.h: zStage 6's first part of the objects' tables as the game holds them: the schema of gen/stage6_a_data.c, which
 * tools/tablegen writes from the disc. data/stage6_a_tables.c reads them for the rest of the game (stage6_a_tables.h says what each
 * is). An array's length is every index its reader can give: the reader's own index in a byte, as the original indexed it, or the
 * values the game's own tables can pass where an index has no bound of its own (tools/tablegen/gen_stage6_a.c says which).
 */
#ifndef RONDO_STAGE6_A_DATA_H
#define RONDO_STAGE6_A_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage6_a_tables.h"

#define STAGE6_A_LISTS 24                       /* Stage6AList */
#define STAGE6_A_SHARD_PICKS 4                  /* the picks the burst's six shards carry (0 to 3) */
#define STAGE6_A_THROW_LIST_BYTES 11            /* the throw lists' word offsets: twice a pick plus a set, in a byte, to 10 */
#define STAGE6_A_FLAME_PICKS 2                  /* the picks of kinds $31 and $33 (0 and 1) */
#define STAGE6_A_THROW_PICKS 3                  /* the picks the knife thrower gives: 0 to 2 */
#define STAGE6_A_THROW_REPEATS 12               /* four a pick */
#define STAGE6_A_FLIGHT_SPEEDS 4                /* a pick of kind $31 (0 and 1) and a facing */
#define STAGE6_A_WALK_SPEEDS 8                  /* a row (0 to 3) and a facing */
#define STAGE6_A_BOUNCE_REST_SPEEDS 7           /* the hand's bounces 0 to 6 */
#define STAGE6_A_WIPE_BLOCKS 10

typedef struct Stage6Launch {
    int16_t vx, vy;
} Stage6Launch;

typedef struct Stage6AData {
    FrameList lists[STAGE6_A_LISTS];                    /* by Stage6AList */
    FrameList side_lists[2];                            /* by the side pushed from */
    FrameList face_lists[4];
    FrameList shard_lists[STAGE6_A_SHARD_PICKS];        /* by pick */
    FrameList alternate_lists[2];
    FrameList throw_lists[STAGE6_A_THROW_LIST_BYTES];   /* by twice the pick plus the set, in a byte; only those a pick and set reach */
    FrameList group_lists[2];
    FrameList fall_lists[STAGE6_A_FLAME_PICKS];         /* by pick of kind $31 */
    FrameList timed_lists[STAGE6_A_FLAME_PICKS];        /* by pick of kind $33 */
    Stage6Place ring_places[8];
    uint8_t last_part_picks[4];
    int16_t direction_speeds_x[128];                    /* by the direction doubled in a byte */
    int16_t direction_speeds_y[128];
    uint8_t direction_rounds[2];
    int16_t drop_speeds[2];
    uint16_t level_y_steps[4];
    int16_t start_speeds[256];
    uint8_t light_frames[256];
    uint8_t light_frame_waits[256];
    uint8_t light_waits[256];
    uint8_t light_become_kinds[256];
    Stage6HitBox light_boxes[128];                      /* by the argument doubled in a byte */
    uint8_t arc_frames[256];
    int16_t arc_speeds_x[128];                          /* by the pick doubled in a byte */
    int16_t arc_speeds_y[128];
    Stage6Point steer_points[16];
    uint8_t flip_by_side[2];
    uint8_t random_kinds[8];
    uint8_t actions_by_distance[16];
    uint8_t fall_frames[2];
    Stage6Shard burst_shards[6];
    int16_t leap_speeds[8];
    uint8_t throw_picks[16];
    uint8_t throw_repeats[STAGE6_A_THROW_REPEATS];
    uint8_t throw_sets[2];
    uint8_t thrown_kinds[STAGE6_A_THROW_PICKS];
    Stage6Launch flight_speeds[STAGE6_A_FLIGHT_SPEEDS]; /* by twice the pick plus the facing */
    int16_t shot_speeds[2];
    int8_t carry_offsets_x[128];                        /* the whole part of the X speed (pixels), by the frame less $9C, doubled in a byte */
    int8_t carry_offsets_y[128];                        /* the whole part of the Y speed (pixels) */
    uint8_t drop_kinds[256];
    int16_t walk_speeds[STAGE6_A_WALK_SPEEDS];          /* by four times the row plus twice the facing, in a byte, halved */
    Stage6Launch jump_speeds[4];
    uint8_t faces_player_in_state[256];
    int16_t bounce_speeds[2];
    uint8_t round_waits[4];
    int16_t leap_facing_speeds[2];
    int16_t hop_first_speeds[2];
    int16_t hop_speeds[8];
    Stage6HitBox follow_boxes[64];                      /* by the frame less $AD, quadrupled in a byte */
    int16_t hand_offsets_x[128];                        /* by the frame less $AD, doubled in a byte */
    int16_t hand_offsets_y[128];
    int16_t bounce_rest_speeds[STAGE6_A_BOUNCE_REST_SPEEDS];
    TileWord wipe_blocks[STAGE6_A_WIPE_BLOCKS];
} Stage6AData;

extern const Stage6AData stage6_a_data;

#endif
