/*
 * gate_tables.h: the tables of the stage overlay's gate (the object kind $19, src/rondo/object/stage_pickups.c and
 * stage_attack.c) and of stage 2's tile pieces (kind $17, 051A:01D), over the tables as the game holds them (gate_data.h, written
 * by tools/tablegen): the set of the stage route the game holds (g.stage's index and secret bit). The gate's code and tables lie
 * at the same addresses in stage 1's and stage 2's overlays.
 */
#ifndef RONDO_GATE_TABLES_H
#define RONDO_GATE_TABLES_H

#include <stdint.h>

/* StageGateShow (0250:1DB), StageGateFrame: a gate's first frame by side (the start argument's bit 0), the table at $99EB. */
uint8_t gate_first_frame(unsigned side);
/* StageGateFrame: what is added to a gate's frame to give its list by side, the table at $99ED. */
uint8_t gate_list_offset(unsigned side);

/* Stage 2's tile pieces (the tables of the objects' overlay at sector $519): record `field` of the piece whose byte E is `y`
   (start_arg times 16). Fields: 0 the breaks it takes, 1 and 2 its hit box half width and height, 3 its tile script, 4 its row of
   the entries table, 5 the kind it becomes, 6 on the speeds (X high, Y high) of each break. Records start at $B07E. */
uint8_t tile_piece_record(uint8_t y, unsigned field);
/* The entries table at $B0DE: non-zero where a hit (the row's sixteen places, by hit) breaks the piece. */
uint8_t tile_piece_entry(uint8_t index);

#endif
