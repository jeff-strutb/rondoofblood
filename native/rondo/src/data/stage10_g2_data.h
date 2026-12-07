/*
 * stage10_g2_data.h: the tables of stage 10's objects' overlay that kinds $2F, $30, $31, $32, $33, $34, $36 and $37 read
 * (stage10_g2_tables.h) as the game holds them: the schema of gen/stage10_g2_data.c, which tools/tablegen writes from the disc. An
 * array's length is every index its reader can give: the reader's own index in a byte, as the original indexed it.
 */
#ifndef RONDO_STAGE10_G2_DATA_H
#define RONDO_STAGE10_G2_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage10_g2_tables.h"

typedef struct Stage10G2Data {
    Stage10G2Box shooter_boxes[40];             /* by the frame less $74: frames $74 to $9B ($BAD9 to $BB01) */
    FrameList shooter_walk_list;
    int16_t shooter_walk_vxs[2];                /* words by the facing */
    uint8_t shooter_pick_substates[8];
    uint8_t shooter_pick_waits[8];
    FrameList shooter_fire_twice_list;
    FrameList shooter_fire_end_list;
    FrameList shooter_fire_frame_list;
    uint8_t signal_slots[14];                   /* by the step 0 to 13 ($BFD2 to $BFE0) */
    int16_t shot_start_vxs[2];                   /* whole speeds (the original bytes are their high bytes, the low byte 0) */
    int16_t shot_start_vys[2];
    int16_t shot_vxs[2];                         /* words by the facing */
    int16_t shot_struck_vxs[2];
    uint8_t drift_ys[8];                         /* by the slot less $48 ($D9E2) */
    int16_t drift_vxs[4];
    uint16_t drift_places[8];                   /* words by the piece 0 to 7 ($D9D2) */
    uint8_t waver_list_numbers[8];
    int16_t waver_offsets[8];
    uint16_t waver_steps[8];
    FrameList waver_lists[4];                    /* by the list number 0 to 3: the four words at $DA62 (the first list is at $DA6A) */
    Stage10G2SegmentBox segment_boxes[14];      /* by the start argument 0 to 13, four bytes each ($C065 to $C09D) */
    Stage10G2Point signal_points[8];            /* by the pick, random & 7, four bytes each ($C16F to $C18F) */
    uint16_t homing_offsets[2];
    int16_t cross_vxs[2];                        /* words by the side */
    uint16_t cross_xs[2];
    int16_t cross_steps[2];
} Stage10G2Data;

extern const Stage10G2Data stage10_g2_data;

#endif
