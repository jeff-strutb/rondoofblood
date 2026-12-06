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
    Stage10G2Box shooter_boxes[256];            /* by the frame less $74 */
    FrameList shooter_walk_list;
    int16_t shooter_walk_vxs[128];              /* words by the facing, doubled in a byte */
    uint8_t shooter_pick_substates[8];
    uint8_t shooter_pick_waits[8];
    FrameList shooter_fire_twice_list;
    FrameList shooter_fire_end_list;
    FrameList shooter_fire_frame_list;
    uint8_t signal_slots[256];
    int16_t shot_start_vxs[256];                 /* whole speeds (the original bytes are their high bytes, the low byte 0) */
    int16_t shot_start_vys[256];
    int16_t shot_vxs[128];                      /* words by the facing, doubled in a byte */
    int16_t shot_struck_vxs[128];
    uint8_t drift_ys[256];
    int16_t drift_vxs[4];
    uint16_t drift_places[128];                 /* words by the piece, doubled in a byte */
    uint8_t waver_list_numbers[8];
    int16_t waver_offsets[8];
    uint16_t waver_steps[8];
    FrameList waver_lists[128];                 /* by the list number, doubled in a byte; only the numbers the game gives */
    Stage10G2SegmentBox segment_boxes[64];      /* by the start argument, times four in a byte */
    Stage10G2Point signal_points[64];           /* by the pick, times four in a byte */
    uint16_t homing_offsets[2];
    int16_t cross_vxs[128];                     /* words by the facing, doubled in a byte */
    uint16_t cross_xs[128];
    int16_t cross_steps[128];
} Stage10G2Data;

extern const Stage10G2Data stage10_g2_data;

#endif
