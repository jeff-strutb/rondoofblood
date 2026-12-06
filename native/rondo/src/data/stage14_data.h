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

typedef struct Stage14Data {
    FrameList lists[S14_LISTS];                 /* by Stage14List */
    FrameList lift_lists[128];                  /* by the start argument of kind $24 (word index, in a byte) */
    FrameList face_lists[128];                  /* by the crawler's list number over 2 */
    FrameList toss_lists[128];                  /* by the list number of a piece of the crawler */
    FrameList walk_lists[128];                  /* by the big walker's state less 4 */
    Stage14Point points[64];                    /* by four bytes the point, in a byte */
    int16_t scatter_steps[256];                 /* X speeds, whole pixels */
    uint8_t scatter_angles[256];
    uint8_t scatter_headings[256];
    Stage14Speed piece_speeds[64];              /* by four bytes the pick, in a byte */
    int16_t drift_speeds[256];
    uint8_t throw_waits[4];
    int16_t leap_across_speeds[256];
    Stage14Fragment fragments[32];              /* by eight bytes the piece, in a byte */
    int16_t leap_speeds[128];                   /* by two bytes the pick, in a byte */
    int16_t pace_speeds[256];
    int16_t walk_speeds[256];
    uint8_t walker_sounds[256];
    uint8_t walker_healths[256];
    Stage14Row rows[128];                       /* by two bytes the pick, in a byte */
    Stage14Box partner_boxes[128];              /* by two bytes the frame, in a byte */
    int16_t hop_steps[256];
    int16_t hop_speeds[128];                    /* by two bytes the pick, in a byte */
    Stage14Speed shard_speeds[64];              /* by four bytes the start argument, in a byte */
    Stage14Speed shed_speeds[128];              /* by two bytes the start argument, in a byte */
    uint8_t dragon_facings[256];
    uint8_t dragon_aim_spreads[256];
    bool dragon_hit_alloweds[256];
    bool dragon_side_alloweds[256];
    uint8_t bat_headings[256];
    uint8_t bat_turns[256];
    int8_t hold_targets[256];
    int8_t hold_steps[256];
    bool brute_face_states[256];
    uint8_t brute_counts[256];
    uint8_t brute_substates[256];
    uint8_t block_heights[256];
    uint8_t column_firsts[256];
    uint8_t column_rows[256];
    uint8_t column_tiles[256];
    int8_t lift_push_xs[256];
    uint8_t lift_reachs[256];
    uint8_t conveyor_reachs[256];
    uint8_t delay_waits[256];
    uint8_t chain_heights[256];
    uint8_t lift_heights[256];
    Stage14Point dragon_points[64];             /* by four bytes the start argument, in a byte */
    int16_t dragon_toss_vxs[128];               /* by the word at twice the index, in a byte (as the tables below) */
    int16_t brute_walk_vxs[128];
    int16_t brute_lunge_vxs[128];
    int16_t brute_slide_vxs[128];
    int16_t brute_slide_eases[128];
    uint16_t crystal_addresses[128];
    int16_t lift_vys[128];
    int16_t conveyor_pushes[128];
    int16_t lift_pushes[128];
    Stage14BlockBox block_partner_boxes[64];    /* by four bytes the frame less $57, in a byte */
    Stage14Speed fall_offsets[128];              /* by two bytes the start argument, in a byte */
    FrameHold copy_steps[128];                  /* the mirror's frames: by two bytes the animation step, in a byte (not ended: see its reader) */
} Stage14Data;

extern const Stage14Data stage14_data;

#endif
