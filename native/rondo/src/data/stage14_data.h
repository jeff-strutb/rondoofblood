/*
 * stage14_data.h: zStage 14's objects' tables as the game holds them: the schema of gen/stage14_data.c, which tools/tablegen writes
 * from the disc. data/stage14_tables.c reads them for the rest of the game (stage14_tables.h says what each is). An array's length
 * is every index its reader can give: the reader's own index in a byte, as the original indexed it (a byte table 256 entries, a word
 * table 128, a record table 256 over its record size). A table of list pointers holds only the lists the game reaches
 * (tools/tablegen/gen_stage14.c names them); the others are NULL.
 */
#ifndef RONDO_STAGE14_DATA_H
#define RONDO_STAGE14_DATA_H

#include <stdbool.h>
#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage14_tables.h"

/* Each count is the table's own entries (the disc's layout up to the next table or code; the comment on each names the reader's domain). */
#define STAGE14_PAIR 2                  /* a facing, side, way, row or start argument of two: 0 or 1 */
#define STAGE14_LIFT_LISTS 2            /* $D0F7: kind $24's start argument 0 or 1 */
#define STAGE14_FACE_LISTS 4            /* $B831: the crawler's lists 0, 2, 4, 6 at half the number */
#define STAGE14_TOSS_LISTS 4            /* $BABC: the fragments' first bytes are 0 to 3 */
#define STAGE14_WALK_LISTS 2            /* $BC61: the big walker's states 4 and 5 */
#define STAGE14_THROW_WAITS 4           /* $B930: the throws counted, in two bits */
#define STAGE14_POINTS 8                /* $B49E to $B4BD: the pest's points 0 to 7 */
#define STAGE14_PIECE_PICKS 8           /* $B773 to $B792 */
#define STAGE14_FRAGMENTS 6             /* $B9E9: PIECES (object/stage14_crawler.c) */
#define STAGE14_LEAP_PICKS 8            /* $BA54 to $BA63: the distance over 32 in a byte */
#define STAGE14_WALKER_HEALTHS 5        /* $BB8B: 01 01 03 05 07, then code */
#define STAGE14_PARTNER_FRAMES 7        /* $BF6F: frames $10 to $16 */
#define STAGE14_HOP_PICKS 8             /* $BE2E to $BE3D: the random byte & 7 */
#define STAGE14_SHARDS 9                /* $BEB0 and $BF20: the start arguments 0 to 8 */
#define STAGE14_DRAGON_STATES 8         /* $BFD2 and $C058: 8 bytes each, then the next table or code */
#define STAGE14_BAT_SLOTS 3             /* $C4A0: slots $12 to $14, then $C4A3 */
#define STAGE14_HOLD_TARGETS 8          /* $C59A, then $C5A2 */
#define STAGE14_BRUTE_STATES 16         /* $C5E8 */
#define STAGE14_BRUTE_COUNTS 4          /* $C6C6: the acts' low two bits */
#define STAGE14_BRUTE_SUBSTATES 8       /* $C717: the acts' low three bits */
#define STAGE14_BLOCK_HEIGHTS 5         /* $CBD4 to $CBD8, then code */
#define STAGE14_COLUMN_FIRSTS 4         /* $CDC5: the picture 0 to 3 */
#define STAGE14_COLUMN_ROWS 8           /* $CDC9: the first row 0 or 4 and the four after it */
#define STAGE14_COLUMN_TILES 20         /* $CDD1 to $CDE4, then code: the row's value (0 to $10) and the cell across (0 to 3) */
#define STAGE14_LIFT_REACHS 20          /* $CEEC to $CEFF, then code: the distance under $14 */
#define STAGE14_CONVEYOR_PAST 2         /* the bytes the reach table's picks 2 and 3 read, which are the push table's first word (see conveyor_reach_past) */
#define STAGE14_DELAY_WAITS 6           /* $C943 to $C948, then code */
#define STAGE14_CHAIN_HEIGHTS 16        /* $D5B0 to $D5BF, then code */
#define STAGE14_LIFT_HEIGHTS 64         /* $D17D to $D1BC, then code at $D1BD (the walkway tests the distance under $3B, so it reads the first 59) */
#define STAGE14_CRYSTAL_CELLS 7         /* $D02C to $D039, then code */
#define STAGE14_LIFT_PUSHES 4           /* $D0EF to $D0F6, then the walkway lists' pointers */
#define STAGE14_BLOCK_PARTNERS 22       /* $C8B5: frames $57 to $5E, then the bytes after (a pointer word on) the brute's frames to $6C read */
#define STAGE14_FALL_OFFSETS 6          /* $C9A0 to $C9AB, then code */
#define STAGE14_COPY_STEPS 6            /* $D33E: six steps; the pair after them has hold 0, which ends the list (stage14_copy_hold; its frame is never read) */

typedef struct Stage14Data {
    FrameList lists[S14_LISTS];                 /* by Stage14List */
    FrameList lift_lists[STAGE14_LIFT_LISTS];  /* by the start argument of kind $24 (word index) */
    FrameList face_lists[STAGE14_FACE_LISTS];  /* by the crawler's list number over 2 */
    FrameList toss_lists[STAGE14_TOSS_LISTS];  /* by the list number of a piece of the crawler */
    FrameList walk_lists[STAGE14_WALK_LISTS];  /* by the big walker's state less 4 */
    Stage14Point points[STAGE14_POINTS];  /* by the point */
    int16_t scatter_steps[STAGE14_PAIR];  /* X speeds, whole pixels */
    uint8_t scatter_angles[STAGE14_PAIR];
    uint8_t scatter_headings[STAGE14_PAIR];
    Stage14Speed piece_speeds[STAGE14_PIECE_PICKS];  /* by the pick */
    int16_t drift_speeds[STAGE14_PAIR];
    uint8_t throw_waits[STAGE14_THROW_WAITS];
    int16_t leap_across_speeds[STAGE14_PAIR];
    Stage14Fragment fragments[STAGE14_FRAGMENTS];  /* by the piece */
    int16_t leap_speeds[STAGE14_LEAP_PICKS];  /* by the distance over 32 */
    int16_t pace_speeds[STAGE14_PAIR];
    int16_t walk_speeds[STAGE14_PAIR];
    uint8_t walker_sounds[STAGE14_PAIR];
    uint8_t walker_healths[STAGE14_WALKER_HEALTHS];
    Stage14Row rows[STAGE14_PAIR];  /* by the pick */
    Stage14Box partner_boxes[STAGE14_PARTNER_FRAMES];  /* by the frame less $10 */
    int16_t hop_steps[STAGE14_PAIR];
    int16_t hop_speeds[STAGE14_HOP_PICKS];  /* by the pick */
    Stage14Speed shard_speeds[STAGE14_SHARDS];  /* by the start argument */
    Stage14Speed shed_speeds[STAGE14_SHARDS];  /* by the start argument */
    uint8_t dragon_facings[STAGE14_PAIR];
    uint8_t dragon_aim_spreads[STAGE14_PAIR];
    bool dragon_hit_alloweds[STAGE14_DRAGON_STATES];
    bool dragon_side_alloweds[STAGE14_DRAGON_STATES];
    uint8_t bat_headings[STAGE14_BAT_SLOTS];
    uint8_t bat_turns[STAGE14_PAIR];
    int8_t hold_targets[STAGE14_HOLD_TARGETS];
    int8_t hold_steps[STAGE14_PAIR];
    bool brute_face_states[STAGE14_BRUTE_STATES];
    uint8_t brute_counts[STAGE14_BRUTE_COUNTS];
    uint8_t brute_substates[STAGE14_BRUTE_SUBSTATES];
    uint8_t block_heights[STAGE14_BLOCK_HEIGHTS];
    uint8_t column_firsts[STAGE14_COLUMN_FIRSTS];
    uint8_t column_rows[STAGE14_COLUMN_ROWS];
    uint8_t column_tiles[STAGE14_COLUMN_TILES];
    uint8_t column_tile_kinds[STAGE14_COLUMN_TILES];    /* the terrain kind of each (drawn with the tile's high bits 1) */
    uint8_t blank_entry_kind;           /* the terrain kind of the blank tile $0110 and of the crystal's tile $0111 */
    uint8_t crystal_entry_kind;
    int8_t lift_push_xs[STAGE14_PAIR];
    uint8_t lift_reachs[STAGE14_LIFT_REACHS];
    uint8_t conveyor_reachs[STAGE14_PAIR];
    uint8_t conveyor_reach_past[STAGE14_CONVEYOR_PAST];   /* picks 2 and 3: the original reads on into the push table's first word (calls_b33.c:289, table_byte(CONVEYOR_REACHES, y)) */
    uint8_t delay_waits[STAGE14_DELAY_WAITS];
    uint8_t chain_heights[STAGE14_CHAIN_HEIGHTS];
    uint8_t lift_heights[STAGE14_LIFT_HEIGHTS];
    Stage14Point dragon_points[STAGE14_PAIR];  /* by the start argument */
    int16_t dragon_toss_vxs[STAGE14_PAIR];  /* by the start argument (a word each, as the tables below) */
    int16_t brute_walk_vxs[STAGE14_PAIR];
    int16_t brute_lunge_vxs[STAGE14_PAIR];
    int16_t brute_slide_vxs[STAGE14_PAIR];
    int16_t brute_slide_eases[STAGE14_PAIR];
    MapPlace crystal_places[STAGE14_CRYSTAL_CELLS];     /* the first of each step's pair of cells */
    int16_t lift_vys[STAGE14_PAIR];
    int16_t conveyor_pushes[STAGE14_PAIR];      /* by its side less one (its side is 1 or 2) */
    int16_t lift_pushes[STAGE14_LIFT_PUSHES];
    Stage14BlockBox block_partner_boxes[STAGE14_BLOCK_PARTNERS];  /* by the frame less $57 */
    Stage14Speed fall_offsets[STAGE14_FALL_OFFSETS];  /* by the start argument */
    FrameHold copy_steps[STAGE14_COPY_STEPS];  /* the mirror's frames: by the animation step; the end pair is not held */
} Stage14Data;

extern const Stage14Data stage14_data;

#endif
