/*
 * stage14_blocks_own.h: the own-state views of object/stage14_blocks.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE14_BLOCKS_OWN_H
#define RONDO_OBJECT_STAGE14_BLOCKS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $21's own state: a column of four blocks (kinds $21 and $A1 in four slots) that sinks one after the other. */
typedef OBJECT_OWN_VIEW {
    uint8_t picture;                    /* its place in the column (0 to 3) */
    int8_t count;                       /* the count that goes down through 0 in states 2 and 5 (and its 0 / 1 flag in state 3) */
    uint8_t clock;                      /* the frames counted up in states 4 and 6 */
    uint8_t argument;                   /* its start argument as it was given (its low nibble kept in the start argument) */
    uint8_t started;                    /* 1 once its first frames have run */
    uint8_t drawn;                      /* 1 once its column has been drawn in this life (the original's mark $13 in the column's first cell) */
} Stage14BlockOwn;
OBJECT_OWN_FITS(Stage14BlockOwn);

/* Kind $3F's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t cells;                      /* place 0 (work_d): pairs of cells drawn so far */
} Stage14CrystalOwn;
OBJECT_OWN_FITS(Stage14CrystalOwn);

/* Kind $42's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t side;                       /* 0 while it does not push; else 1 (right of him) or 2 (left of him): the push table's word */
} Stage14ConveyorOwn;
OBJECT_OWN_FITS(Stage14ConveyorOwn);

/* Kind $45's own state. */
typedef OBJECT_OWN_VIEW {
    bool going_down;
    uint8_t position;                   /* how far it has gone (0 to $A0) */
    bool counting;                      /* turns over each frame: it counts every other frame */
} Stage14LiftOwn;
OBJECT_OWN_FITS(Stage14LiftOwn);

/* Kind $4F's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames before it falls */
} Stage14DelayOwn;
OBJECT_OWN_FITS(Stage14DelayOwn);

/* Kind $53's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* counted down; each time it passes through $FF a lap is gone */
    int8_t laps;                        /* $10 at the start, counted down at each pass of the wait through $FF */
} Stage14DriftOwn;
OBJECT_OWN_FITS(Stage14DriftOwn);

/* Kind $55's own state. */
typedef OBJECT_OWN_VIEW {
    uint16_t phase;                     /* the angle of its swoop (its high byte) and the fraction of it: grows by $0280 */
} Stage14BirdOwn;
OBJECT_OWN_FITS(Stage14BirdOwn);

#endif
