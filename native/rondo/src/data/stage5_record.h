/*
 * stage5_record.h: the records of stage 5's tables that more than one of its table files hold: a hit box, a pair of offsets, a pair of
 * speeds. A reader returns the record of its row and the caller reads its fields by name (the original read each row's bytes at an
 * offset from its start).
 */
#ifndef RONDO_DATA_STAGE5_RECORD_H
#define RONDO_DATA_STAGE5_RECORD_H

#include <stdint.h>

/* A hit box: the centre's X and Y offsets and the half width and half height. */
typedef struct Stage5Box {
    uint8_t dx, dy, half_w, half_h;
} Stage5Box;

/* A pair of offsets (X, Y). */
typedef struct Stage5Offset {
    uint8_t dx, dy;
} Stage5Offset;

/* A pair of whole-pixel speeds (X, Y), as the original's high bytes. */
typedef struct Stage5Velocity {
    int16_t vx, vy;
} Stage5Velocity;

/* A scattered piece's wait and pick, and a burst piece's frame pick and life. */
typedef struct Stage5Scatter {
    uint8_t wait, pick;
} Stage5Scatter;
typedef struct Stage5BurstPiece {
    uint8_t face, life;
} Stage5BurstPiece;

/* A tile piece's record (sixteen bytes in the original, by the piece, which is the start argument): the breaks it takes, its hit box
   half width and height, its tile script, its row of the entries table, the kind it becomes, and the whole speeds each break after
   the first gives (the five pairs of its bytes 6 to 15). */
#define STAGE5_TILE_SPEEDS 5u
typedef struct Stage5TileRecord {
    uint8_t breaks, half_w, half_h, script, row, kind;
    Stage5Velocity speeds[STAGE5_TILE_SPEEDS];
} Stage5TileRecord;

#endif
