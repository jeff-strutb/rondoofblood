/*
 * stage2_b_tables.h: the tables of stage 2's object overlay (the sector at $519, banks 8 and 9) that the kinds in
 * object/stage2_b*.c read, from the routines in src/rondo/object/stage02_objects_d.c, held in data/stage2_data.h (written by
 * tools/tablegen/gen_stage2.c). Each reader indexes as the original's code did, in a byte where it took one.
 */
#ifndef RONDO_STAGE2_B_TABLES_H
#define RONDO_STAGE2_B_TABLES_H

#include <stdint.h>

#include "data/frame_list.h"

/* One row of the water's tiles: eight words (a tile's first half), as the original kept them, sixteen bytes. */
typedef struct Stage2WaterRow {
    uint16_t words[8];
} Stage2WaterRow;

/* FallingRubble (051D:302): the animation list for a start argument (the table at $C38C, a word each, by the argument doubled in
   a byte: the argument's low seven bits). */
FrameList rubble_list(uint8_t start_arg);
/* RisingPuff (051D:3C2): its animation list. */
FrameList puff_list(void);
/* StepListByStartArg (051D:484): the list the table names for the start argument (the argument is the byte offset). */
FrameList picture_list(uint8_t start_arg);
/* FlickerColoursThenDrawWater (051D:4C6): the script number for a row 0 to 15. */
uint8_t flicker_script(unsigned row);
/* StartScriptWhenOtherAdvances (051D:624): the script by the stage part (the section plus 1) and the character (0 or 1): a pair of
   scripts a part (the stage overlay's table). */
uint8_t door_script(uint8_t part, unsigned character);
/* DrawWaterTiles (051D:4F5): the water's tiles, eight words a row. The moving row `row` (0 to 7: the row's low three bits) of the
   wave place `wave` (0 to 15), and the merged row of the wave place (its low two bits count). */
const Stage2WaterRow *water_wave_row(uint8_t wave, unsigned row);
const Stage2WaterRow *water_merge_row(uint8_t wave);
/* RaftOnWater (051D:66E): the raft's animation list. */
FrameList raft_list(void);
/* SinkAndThrowOnTouch (051D:781): the raft's Y low byte for a step 1 to 15 of its bob. */
uint8_t raft_bob_y(uint8_t step);

#endif
