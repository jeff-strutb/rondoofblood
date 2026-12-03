/*
 * stage2_b_tables.h: the tables of stage 2's object overlay (the sector at $519, banks 8 and 9) that the kinds in
 * object/stage2_b*.c read, from the routines in src/rondo/object/stage02_objects_d.c. They lie in the banks the stage's scenes
 * loaded, so a reader answers for the stage whose scenes were loaded last (data/object_tables.h).
 */
#ifndef RONDO_STAGE2_B_TABLES_H
#define RONDO_STAGE2_B_TABLES_H

#include <stdint.h>

/* FallingRubble (051D:302): the animation list for a start argument (the table at $C38C, a word each, by the argument doubled). */
const uint8_t *rubble_list(uint8_t start_arg);
/* RisingPuff (051D:3C2): its animation list ($C3F4). */
const uint8_t *puff_list(void);
/* StepListByStartArg (051D:484): the list the table at $C4A1 names for the start argument (the argument is the byte offset). */
const uint8_t *picture_list(uint8_t start_arg);
/* FlickerColoursThenDrawWater (051D:4C6): the script number for a row 0 to 15 ($C4B6). */
uint8_t flicker_script(unsigned row);
/* StartScriptWhenOtherAdvances (051D:624): the script by (twice the stage part plus 1) plus the character (the stage overlay's table at $9C1A). */
uint8_t door_script(uint8_t row);
/* DrawWaterTiles (051D:4F5): the water's tiles, kept in their own bank, eight words (sixteen bytes) a row. The moving row `row` (0 to 7)
   of the wave place `wave` (0 to 15), and the merged row of the wave place (its low two bits count). */
const uint8_t *water_wave_row(uint8_t wave, unsigned row);
const uint8_t *water_merge_row(uint8_t wave);
/* RaftOnWater (051D:66E): the raft's animation list ($C64B). */
const uint8_t *raft_list(void);
/* SinkAndThrowOnTouch (051D:781): the raft's Y low byte for a step 1 to 15 of its bob ($C7E6). */
uint8_t raft_bob_y(uint8_t step);

#endif
