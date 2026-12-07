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

#define STAGE16_PAIR 2                  /* a facing, or a slot of the two emitters: 0 or 1 */
#define STAGE16_SHIELD_BOXES 4          /* $BAC0: start arguments 0 to 3 */
#define STAGE16_GLOW_LIST_NUMBERS 16    /* $BE1C: sixteen bytes, then the list at $BE2C (the frames $73 to $81 are read) */
#define STAGE16_GLOW_BOXES 5            /* $BE08 to $BE1B: five boxes */
#define STAGE16_WAVER_HEADINGS 16       /* $BCDC: sixteen bytes, then the aims */
#define STAGE16_DART_ANGLES 8           /* $BED6: eight bytes, then code */
#define STAGE16_SPURT_VXS 8             /* $BFD5: eight words (a facing's four) */
#define STAGE16_ORBITERS 4              /* $C054, $C058 (X and Y) and $C0C1: four each */
#define STAGE16_BUBBLE_LISTS 4          /* $C11D: the start argument is a random 0 to 3 */

typedef struct Stage16Data {
    FrameList lists[S16_LISTS];                 /* by Stage16List */
    Stage16Box shield_boxes[STAGE16_SHIELD_BOXES];       /* by the start argument */
    int16_t emitter_first_vxs[STAGE16_PAIR];
    int16_t emitter_first_vys[STAGE16_PAIR];
    int16_t emitter_vxs[STAGE16_PAIR];                   /* by the facing */
    int16_t emitter_pulls[STAGE16_PAIR];                 /* by the facing */
    int16_t scatter_first_vxs[STAGE16_PAIR];
    int16_t flight_second_pulls[STAGE16_PAIR];           /* by the facing */
    uint8_t glow_list_numbers[STAGE16_GLOW_LIST_NUMBERS];
    Stage16Box glow_boxes[STAGE16_GLOW_BOXES];         /* by the frame less $7F */
    uint8_t flicker_delays[STAGE16_PAIR];
    int16_t waver_first_vxs[STAGE16_PAIR];
    uint8_t waver_headings[STAGE16_WAVER_HEADINGS];
    uint8_t waver_aims[STAGE16_PAIR];
    int16_t dart_first_vxs[STAGE16_PAIR];
    uint8_t dart_angles[STAGE16_DART_ANGLES];
    int16_t hopper_first_vxs[STAGE16_PAIR];
    int16_t hopper_vxs[STAGE16_PAIR];                    /* by the facing */
    int16_t spurt_vxs[STAGE16_SPURT_VXS];                /* a word each; the reader's index is the entry: facing * 4 + a pick */
    uint8_t orbiter_angles[STAGE16_ORBITERS];
    Stage16Place orbiter_places[STAGE16_ORBITERS];           /* by the orbiter */
    uint8_t orbiter_sides[STAGE16_ORBITERS];
    FrameList bubble_lists[STAGE16_BUBBLE_LISTS];         /* by the start argument */
} Stage16Data;

extern const Stage16Data stage16_data;

#endif
