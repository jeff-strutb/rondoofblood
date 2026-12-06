/*
 * maria_d4_data.h: the tables of Maria's crash objects (crash kinds 0 and 1, the pieces of kind 0) and of her item objects (items
 * 3, 6 and 8, kind 9's pieces, item 6's pieces) as the game holds them: the schema of gen/maria_d4_data.c, which tools/tablegen
 * (gen_maria_d4.c) writes from the disc. data/maria_d4_tables.c reads them.
 *
 * An array's length is every index the readers' callers (player/maria_crashes.c, maria_items.c) can give:
 * - by facing, 0 or 1 (data/maria_data.h); item 3's turns by facing and facing plus 2: 4;
 * - crash kind 1's sound by (X speed >> 15), 0 or 1;
 * - crash kind 0's piece frame by ((slot & 1) ^ wave counter) & 3: 4;
 * - crash kind 0's places: PIECE_PLACE is kept to 0 to 15 (PIECE_PLACES, a mask of $0F), a Y word and an X word each: 16 places;
 * - kind 9's pieces by slot less 5: made in slots 5 to 8 (PIECE9_FIRST, PIECE9_LAST): 4;
 * - item 6's pieces by slot less 6: slots 6 to 11 (P6_FIRST_SLOT, I6_LAST_PIECE_SLOT): 6;
 * - item 8's objects by slot less 5: slots 5 to 12 (SLOT_ITEM, I8_LAST_SLOT): 8.
 */
#ifndef RONDO_MARIA_D4_DATA_H
#define RONDO_MARIA_D4_DATA_H

#include <stdint.h>

#include "data/maria_d4_tables.h"

#define MARIA_D4_FACINGS 2
#define MARIA_D4_PIECE6_SLOTS 6
#define MARIA_D4_ITEM8_SLOTS 8

typedef struct MariaD4Data {
    uint8_t crash0_piece_frames[4];
    uint8_t crash1_sounds[2];
    uint8_t item3_angles[MARIA_D4_FACINGS];
    int8_t item3_turns[4];                                  /* angle turns, signed */
    int8_t kind2_wall_ahead[MARIA_D4_FACINGS];              /* pixels across, signed */
    uint8_t piece_facings[MARIA_D4_PIECE6_SLOTS];
    int16_t piece_vy[MARIA_D4_PIECE6_SLOTS];                /* their Y speeds (8.8) */
    uint8_t piece_vx[MARIA_D4_PIECE6_SLOTS];                /* entries of the objects' X speeds */
    uint8_t item8_timers[MARIA_D4_ITEM8_SLOTS];
    uint8_t item8_angles[MARIA_D4_ITEM8_SLOTS];
    uint8_t item8_animations[MARIA_D4_ITEM8_SLOTS];
    int16_t piece_speeds_x[4];                              /* X speeds (8.8, signed) */
    uint16_t crash1_sides[MARIA_D4_FACINGS];
    MariaCrash0PiecePlace crash0_piece_places[16];
} MariaD4Data;

extern const MariaD4Data maria_d4_data;

#endif
