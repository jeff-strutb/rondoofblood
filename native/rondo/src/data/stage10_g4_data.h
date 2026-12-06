/*
 * stage10_g4_data.h: the tables of stage 10's objects' overlay that kinds $41 to $4A read (stage10_g4_tables.h) as the game holds
 * them: the schema of gen/stage10_g4_data.c, which tools/tablegen writes from the disc. An array's length is every index its reader
 * can give: the reader's own index in a byte, as the original indexed it.
 */
#ifndef RONDO_STAGE10_G4_DATA_H
#define RONDO_STAGE10_G4_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage10_g4_tables.h"

typedef struct Stage10G4Data {
    FrameList lead_land_list;
    FrameList lead_walk_list;
    FrameList lead_turn_list;
    FrameList lead_bob_list;
    int16_t lead_walk_speeds[128];              /* words by the way, doubled in a byte */
    uint8_t lead_turns[256];
    uint16_t lead_offsets[128];                 /* words by the pick, doubled in a byte */
    uint8_t piece_frames[256];
    uint8_t piece_lags[256];
    G4Move piece_first_moves[128];              /* by the lead's frame less 1, doubled in a byte */
    uint8_t orbit_turns[256];
    G4Move drop_moves[128];                     /* by the number in the row, doubled in a byte */
    G4DropSpeed drop_speeds[64];                /* by the number in the row, times four in a byte */
    G4Point circle_points[64];                  /* by the pick, times four in a byte */
    FrameList circle_list;
    G4Box scout_boxes[256];                     /* by the frame less $74 */
    FrameList scout_walk_list;
    int16_t scout_walk_speeds[128];             /* words by the facing, doubled in a byte */
    uint8_t scout_next_substates[8];
    uint8_t scout_next_counts[8];
    FrameList scout_twice_list;
    FrameList scout_end_list;
    FrameList scout_frame_list;
} Stage10G4Data;

extern const Stage10G4Data stage10_g4_data;

#endif
