/*
 * stage16_data.h: stage 16's own kinds' tables as the game holds them: the schema of gen/stage16_data.c, which tools/tablegen writes
 * from the disc. data/stage16_tables.c reads them for the rest of the game (stage16_tables.h says what each is). An array's length
 * is every index its reader can give: the reader's own index in a byte, as the original indexed it (a byte table 256 entries, a word
 * table 128, a record table 256 over its record size). A table of list pointers holds only the lists the game reaches
 * (tools/tablegen/gen_stage16.c names them); the others are NULL.
 */
#ifndef RONDO_STAGE16_DATA_H
#define RONDO_STAGE16_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage16_tables.h"

typedef struct Stage16Place {
    uint8_t x, y;
} Stage16Place;

typedef struct Stage16Data {
    FrameList lists[S16_LISTS];                 /* by Stage16List */
    Stage16Box shield_boxes[64];                /* by four bytes the start argument, in a byte */
    int16_t emitter_first_vxs[256];
    int16_t emitter_first_vys[256];
    int16_t emitter_vxs[128];                   /* by two bytes the facing, in a byte */
    int16_t emitter_pulls[128];                 /* by two bytes the facing, in a byte */
    int16_t scatter_first_vxs[256];
    int16_t flight_second_pulls[128];           /* by two bytes the facing, in a byte */
    uint8_t glow_list_numbers[256];
    Stage16Box glow_boxes[64];                  /* by four bytes the frame less $7F, in a byte */
    uint8_t flicker_delays[256];
    int16_t waver_first_vxs[256];
    uint8_t waver_headings[256];
    uint8_t waver_aims[256];
    int16_t dart_first_vxs[256];
    uint8_t dart_angles[256];
    int16_t hopper_first_vxs[256];
    int16_t hopper_vxs[128];                    /* by two bytes the facing, in a byte */
    int16_t spurt_vxs[256];                     /* the word at each byte place of the table (the reader's index is a byte place) */
    uint8_t orbiter_angles[256];
    Stage16Place orbiter_places[128];           /* by two bytes the index, in a byte */
    uint8_t orbiter_sides[256];
    FrameList bubble_lists[128];                /* by the start argument (a word at twice it, in a byte); only 0 to 3 */
} Stage16Data;

extern const Stage16Data stage16_data;

#endif
