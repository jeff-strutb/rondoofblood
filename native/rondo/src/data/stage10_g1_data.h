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
    int16_t walk_speeds[256];                 /* whole X speeds (the original table byte is the high byte, the low byte 0) */
    FrameList walk_list;
    FrameList wait_list;
    Stage10G1BoxOffset box_offsets[128];        /* by the frame less 6, doubled in a byte */
    Stage10G1Speeds beat_speeds[256];           /* by the byte offset the start argument times four gives */
    FrameList chase_list;
    Stage10G1ChaseOffset chase_offsets[64];     /* by the pick, times four in a byte */
    FrameList row_lists[256];                   /* by the row, a byte offset into a table of words; only the rows the walker plays */
    Stage10G1FrameBox frame_boxes[256];         /* by the frame less $25 */
    int16_t slow_steps[2];
    int16_t side_speeds[256];                   /* by the byte offset (the facing eor its piece place, doubled, in a byte) */
    int16_t leap_speeds[2];
    Stage10G1Half halves[STAGE10_G1_HALVES];
    FrameList fish_lists[128];                  /* by the start argument, doubled in a byte; only those the halves give */
    FrameList spit_list;
} Stage10G1Data;

extern const Stage10G1Data stage10_g1_data;

#endif
