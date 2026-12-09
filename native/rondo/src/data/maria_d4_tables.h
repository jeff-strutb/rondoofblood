/*
 * maria_d4_tables.h: the tables of Maria's crash objects (crash kinds 0 and 1, the pieces of kind 0) and of her item objects
 * (items 3, 6 and 8, kind 9's pieces, item 6's pieces), as typed readers.
 *
 * They are written at build time as typed arrays (data/maria_d4_data.h, from tools/tablegen/gen_maria_d4.c) and read by
 * maria_d4_tables.c; the code asks for a table by what it is, and an index past a table's domain is a fault (system/fault.h).
 * Each table's comment names the record's symbol (src/rondo/include/ram.h).
 */
#ifndef RONDO_MARIA_D4_TABLES_H
#define RONDO_MARIA_D4_TABLES_H

#include <stdint.h>

/* A place of crash kind 0's pieces: a Y word and an X word (pixels in the stage, as the original's words). */
typedef struct MariaCrash0PiecePlace {
    uint16_t y;
    uint16_t x;
} MariaCrash0PiecePlace;

/* Each table by what it holds (symbols of src/rondo/include/ram.h); an index past a table's domain is a fault (system/fault.h) naming the table
   (data/maria_d4_data.h gives the domains). */
uint8_t maria_crash0_piece_frame(unsigned index);       /* MariaCrash0PieceFrames (4): the frames of crash kind 0's pieces */
uint8_t maria_crash1_sound(unsigned way);               /* MariaCrash1Sounds (2): the sound crash kind 1's object enters with, by the way it moves */
uint8_t maria_item3_angle(unsigned facing);             /* MariaItem3Angles (2): item 3's first angle, by facing */
int8_t maria_item3_turn(unsigned index);                /* MariaItem3Turns (4, signed): item 3's angle turns, by facing (flight) and facing + 2 (rush) */
int8_t maria_item6_wall_ahead(unsigned facing);         /* MariaKind2WallAhead (2, signed): how far across item 6 looks for a wall, by facing */
uint8_t maria_piece_facing(unsigned index);             /* MariaPieceFacings (6): item 6's pieces' facing, by slot less 6 */
int16_t maria_piece_vy(unsigned index);                 /* item 6's pieces' Y speed (8.8, signed), by slot less 6 (MariaPieceVyLo and MariaPieceVyHi as one value) */
uint8_t maria_piece_speed_entry(unsigned index);        /* MariaPieceVx (6): the entry of the objects' X speeds each takes */
uint8_t maria_item8_timer(unsigned index);              /* MariaItem8Timers (8): item 8's objects' delay, by slot less 5 */
uint8_t maria_item8_angle(unsigned index);              /* MariaItem8Angles (8): their first angle */
uint8_t maria_item8_animation(unsigned index);          /* MariaItem8Animations (8): their animation */
int16_t maria_piece_speed_x(unsigned index);            /* MariaPieceSpeedsX (4): the X speed (8.8, signed) of each of kind 9's four pieces, by slot less 5 */
uint16_t maria_crash1_side(unsigned facing);            /* MariaCrash1Sides (2): the X crash kind 1's object enters at, by facing */
MariaCrash0PiecePlace maria_crash0_piece_place(unsigned place);   /* MariaCrash0PiecePlaces (16): a place's Y and X */

#endif
