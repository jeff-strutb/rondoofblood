/*
 * maria_d4_tables.h: the tables of Maria's crash objects (crash kinds 0 and 1, the pieces of kind 0) and of her item objects
 * (items 3, 6 and 8, kind 9's pieces, item 6's pieces), as typed readers.
 *
 * They lie in Maria's player overlay (16 KB run at $A000 to $DFFF: data/maria_tables.h gives its image through
 * maria_overlay_image). Where each lies is written once, in maria_d4_tables.c; the code asks for a table by what it is. Each
 * table's comment names the record's symbol (src/rondo/include/ram.h).
 */
#ifndef RONDO_MARIA_D4_TABLES_H
#define RONDO_MARIA_D4_TABLES_H

#include <stdint.h>

typedef enum MariaD4Table {
    /* bytes */
    MD4_CRASH0_PIECE_FRAMES,            /* MariaCrash0PieceFrames (4): the frames of crash kind 0's pieces */
    MD4_CRASH1_SOUNDS,                  /* MariaCrash1Sounds (2): the sound crash kind 1's object enters with, by the way it moves */
    MD4_ITEM3_ANGLES,                   /* MariaItem3Angles (2): item 3's first angle, by facing */
    MD4_ITEM3_TURNS,                    /* MariaItem3Turns (4): item 3's angle turns, by facing (flight) and facing + 2 (rush) */
    MD4_KIND2_WALL_AHEAD,               /* MariaKind2WallAhead (2, signed): how far across item 6 looks for a wall, by facing */
    MD4_PIECE_FACINGS,                  /* MariaPieceFacings (6): item 6's pieces' facing, by slot less 6 */
    MD4_PIECE_VY_LO,                    /* MariaPieceVyLo (6): their Y speed's low bytes */
    MD4_PIECE_VY_HI,                    /* MariaPieceVyHi (6): their Y speed's high bytes */
    MD4_PIECE_VX,                       /* MariaPieceVx (6): their X speed entries */
    MD4_ITEM8_TIMERS,                   /* MariaItem8Timers (8): item 8's objects' delay, by slot less 5 */
    MD4_ITEM8_ANGLES,                   /* MariaItem8Angles (8): their first angle */
    MD4_ITEM8_ANIMATIONS,               /* MariaItem8Animations (8): their animation */
    MD4_BYTE_TABLES,
    /* words (low byte first; an element is two bytes) */
    MD4_PIECE_SPEEDS_X = 0x100,         /* MariaPieceSpeedsX (4): the X speed of each of kind 9's four pieces, by slot less 5 */
    MD4_CRASH1_SIDES,                   /* MariaCrash1Sides (2): the X crash kind 1's object enters at, by facing */
    MD4_CRASH0_PIECE_PLACES,            /* MariaCrash0PiecePlaces (32): sixteen places of two words: Y, then X */
    MD4_WORD_TABLES
} MariaD4Table;

/* Element `index` of a table of bytes or of words (the enum says which). */
uint8_t maria_d4_table8(MariaD4Table table, unsigned index);
uint16_t maria_d4_table16(MariaD4Table table, unsigned index);

#endif
