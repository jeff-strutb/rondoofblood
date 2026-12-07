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
#define STAGE6_A_THROW_LISTS 6                  /* the throw lists' words: the word offsets 0, 2, 4, 6, 8, 10 (twice a pick plus a set), halved */
#define STAGE6_A_FLAME_PICKS 2                  /* the picks of kinds $31 and $33 (0 and 1) */
#define STAGE6_A_THROW_PICKS 3                  /* the picks the knife thrower gives: 0 to 2 */
#define STAGE6_A_THROW_REPEATS 12               /* four a pick */
#define STAGE6_A_FLIGHT_SPEEDS 4                /* a pick of kind $31 (0 and 1) and a facing */
#define STAGE6_A_WALK_SPEEDS 8                  /* a row (0 to 3) and a facing */
#define STAGE6_A_BOUNCE_REST_SPEEDS 7           /* the hand's bounces 0 to 6 */
#define STAGE6_A_WIPE_BLOCKS 10
#define STAGE6_A_START_SPEEDS 2                 /* START_SPEEDS $B411 to $B412 (the next routine, FallAndMove, starts at $B413) */
#define STAGE6_A_LIGHT_FRAMES 2                 /* LIGHT_FRAMES $B554 to $B555 (the next table starts at $B556) */
#define STAGE6_A_LIGHT_FRAME_WAITS 2            /* the second byte of the frame pair, read at $B555 + the argument: the two bytes $B555-$B556 */
#define STAGE6_A_LIGHT_WAITS 1                  /* LIGHT_WAITS $B556 (one byte; LIGHT_KINDS starts at $B557) */
#define STAGE6_A_LIGHT_KINDS 1                  /* LIGHT_KINDS $B557 (one byte; LIGHT_BOXES starts at $B558) */
#define STAGE6_A_LIGHT_BOXES 1                  /* LIGHT_BOXES $B558 to $B55B: one box (the handler table of the routine at $B55C follows) */
#define STAGE6_A_ARC_FRAMES 3                   /* ARC_FRAMES $B80F to $B811 */
#define STAGE6_A_ARC_SPEEDS 3                   /* ARC_SPEEDS_X $B812 to $B817 and ARC_SPEEDS_Y $B818 to $B81D: three words each */
#define STAGE6_A_CARRY_OFFSETS 16               /* CARRY_OFFSETS $D2A0 to $D2BF: sixteen X,Y byte pairs, frames $9C to $AB */
#define STAGE6_A_DROP_KINDS 9                   /* DROP_KINDS $D328 to $D330 */
#define STAGE6_A_FACES_PLAYER_STATES 16         /* FACES_PLAYER $D597 to $D5A6 */
#define STAGE6_A_FOLLOW_BOXES 32                /* FOLLOW_BOXES $DA18 to $DA97: 32 four-byte rows, frames $AD to $CC */
#define STAGE6_A_HAND_OFFSETS 32                /* HAND_OFFSETS $DB17 to $DB56: 32 X,Y word pairs, frames $AD to $CC */

typedef struct Stage6Launch {
    int16_t vx, vy;
} Stage6Launch;

typedef struct Stage6AData {
    FrameList lists[STAGE6_A_LISTS];                    /* by Stage6AList */
    FrameList side_lists[2];                            /* by the side pushed from */
    FrameList face_lists[4];
    FrameList shard_lists[STAGE6_A_SHARD_PICKS];        /* by pick */
    FrameList alternate_lists[2];
    FrameList throw_lists[STAGE6_A_THROW_LISTS];        /* by the word offset (twice the pick plus the set), halved: the offsets are all even */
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
    int16_t start_speeds[STAGE6_A_START_SPEEDS];
    uint8_t light_frames[STAGE6_A_LIGHT_FRAMES];
    uint8_t light_frame_waits[STAGE6_A_LIGHT_FRAME_WAITS];
    uint8_t light_waits[STAGE6_A_LIGHT_WAITS];
    uint8_t light_become_kinds[STAGE6_A_LIGHT_KINDS];
    Stage6HitBox light_boxes[STAGE6_A_LIGHT_BOXES];       /* by the start argument */
    uint8_t arc_frames[STAGE6_A_ARC_FRAMES];
    int16_t arc_speeds_x[STAGE6_A_ARC_SPEEDS];            /* by the pick */
    int16_t arc_speeds_y[STAGE6_A_ARC_SPEEDS];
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
    int8_t carry_offsets_x[STAGE6_A_CARRY_OFFSETS];      /* the whole part of the X speed (pixels), by the frame less $9C */
    int8_t carry_offsets_y[STAGE6_A_CARRY_OFFSETS];                        /* the whole part of the Y speed (pixels) */
    uint8_t drop_kinds[STAGE6_A_DROP_KINDS];
    int16_t walk_speeds[STAGE6_A_WALK_SPEEDS];          /* by four times the row plus twice the facing, in a byte, halved */
    Stage6Launch jump_speeds[4];
    uint8_t faces_player_in_state[STAGE6_A_FACES_PLAYER_STATES];
    int16_t bounce_speeds[2];
    uint8_t round_waits[4];
    int16_t leap_facing_speeds[2];
    int16_t hop_first_speeds[2];
    int16_t hop_speeds[8];
    Stage6HitBox follow_boxes[STAGE6_A_FOLLOW_BOXES];     /* by the frame less $AD */
    int16_t hand_offsets_x[STAGE6_A_HAND_OFFSETS];        /* by the frame less $AD */
    int16_t hand_offsets_y[STAGE6_A_HAND_OFFSETS];
    int16_t bounce_rest_speeds[STAGE6_A_BOUNCE_REST_SPEEDS];
    TileWord wipe_blocks[STAGE6_A_WIPE_BLOCKS];
} Stage6AData;

extern const Stage6AData stage6_a_data;

#endif
