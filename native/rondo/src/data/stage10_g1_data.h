/*
 * stage10_g1_data.h: the tables of stage 10's objects' overlay that kinds $23 to $2E read (stage10_g1_tables.h) as the game holds
 * them: the schema of gen/stage10_g1_data.c, which tools/tablegen writes from the disc. An array's length is every index its reader
 * can give: the reader's own index in a byte, as the original indexed it, or what the callers can pass where an index has no bound
 * of its own.
 */
#ifndef RONDO_STAGE10_G1_DATA_H
#define RONDO_STAGE10_G1_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage10_g1_tables.h"

#define STAGE10_G1_HALVES 2

typedef struct Stage10G1Data {
    int16_t walk_speeds[2];                   /* whole X speeds (the original table byte is the high byte, the low byte 0) */
    FrameList walk_list;
    FrameList wait_list;
    Stage10G1BoxOffset box_offsets[16];         /* by the frame less 6: frames 6 to $15, a pair a frame ($B1E8 to $B208) */
    Stage10G1Speeds beat_speeds[8];             /* by the start argument 0 to 7, four bytes each ($B249 to $B269) */
    FrameList chase_list;
    Stage10G1ChaseOffset chase_offsets[8];      /* by the pick, random & 7, four bytes each ($B406 to $B426) */
    FrameList row_lists[11];                    /* by the row halved: the words at $B88F to $B8A5, rows 0, 2 ... $14 */
    Stage10G1FrameBox frame_boxes[78];          /* by the frame less $25: frames $25 to $72 ($B841 to $B88F) */
    int16_t slow_steps[2];
    int16_t side_speeds[12];                    /* by the facing eor its piece place, 0 to $0B: words at $B755 to $B76D */
    int16_t leap_speeds[2];
    Stage10G1Half halves[STAGE10_G1_HALVES];
    FrameList fish_lists[2];                    /* by the start argument 0 or 1: the two words at $BA08 (the lists follow at $BA0C) */
    FrameList spit_list;
} Stage10G1Data;

extern const Stage10G1Data stage10_g1_data;

#endif
