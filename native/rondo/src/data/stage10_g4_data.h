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
    int16_t lead_walk_speeds[2];                /* words by the way ($C995) */
    uint8_t lead_turns[2];                        /* $CAD5: by the facing */
    uint16_t lead_offsets[2];                   /* words by the turn count & 1 ($CAD7) */
    uint8_t piece_frames[15];                     /* by the piece 0 to 14 ($CBD6) */
    uint8_t piece_lags[16];                       /* $CC1B to $CC2A, then code: 0, 2 .. $1E; the pieces 0 to 14 read the first fifteen */
    G4Move piece_first_moves[19];               /* by the lead's frame less 1: frames 1 to 19, two bytes each ($CC5C to $CC82) */
    uint8_t orbit_turns[2];                       /* by the facing ($CD51) */
    G4Move drop_moves[9];                       /* $CC82 to $CC93, then code: nine pairs; the number in the row 0 to 7 (slots $11 to $18) reads the first eight */
    G4DropSpeed drop_speeds[8];                 /* by the number in the row 0 to 7, four bytes each ($CDCB to $CDEB) */
    G4Point circle_points[8];                   /* by the pick, random & 7, four bytes each ($CFA8 to $CFC8) */
    FrameList circle_list;
    G4Box scout_boxes[40];                      /* by the frame less $74: frames $74 to $9B */
    FrameList scout_walk_list;
    int16_t scout_walk_speeds[2];               /* words by the facing */
    uint8_t scout_next_substates[8];
    uint8_t scout_next_counts[8];
    FrameList scout_twice_list;
    FrameList scout_end_list;
    FrameList scout_frame_list;
} Stage10G4Data;

extern const Stage10G4Data stage10_g4_data;

#endif
