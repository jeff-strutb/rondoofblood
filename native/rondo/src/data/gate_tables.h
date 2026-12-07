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

/* Stage 2's tile pieces (the tables of the objects' overlay at sector $519): a piece's record is sixteen bytes in the original, from
   $B07E, by the piece (the start argument): the breaks it takes, its hit box half width and height, its tile script, its row of the
   entries table, the kind it becomes, and the speeds (X high, Y high, whole pixels) each break after the first gives (the five
   pairs of its bytes 6 to 15). */
#define TILE_PIECE_SPEEDS 5u
typedef struct TilePieceSpeed {
    int8_t vx, vy;
} TilePieceSpeed;
typedef struct TilePieceRecord {
    uint8_t breaks, half_w, half_h, script, row, kind;
    TilePieceSpeed speeds[TILE_PIECE_SPEEDS];
} TilePieceRecord;
TilePieceRecord tile_piece_record(unsigned piece);
/* The speed the piece's break gives, by the break less one (the pair of its record). */
TilePieceSpeed tile_piece_speed(unsigned piece, unsigned break_less_1);
/* The entries table at $B0DE: non-zero where a hit (a row of sixteen places, by the hit) breaks the piece. */
uint8_t tile_piece_entry(unsigned row, unsigned hit);

#endif
