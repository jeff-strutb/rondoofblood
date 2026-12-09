/*
 * stage10_g2_own.h: the own-state views of object/stage10_g2.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE10_G2_OWN_H
#define RONDO_OBJECT_STAGE10_G2_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $2F's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames it waits before it fires (counted down while it stands) */
    uint8_t cycle;                      /* counted on each time it picks its next act, the low three bits the pick */
} Stage10Shooter;
OBJECT_OWN_FITS(Stage10Shooter);

/* Kind $25's own state, the one place (work_e) this kind sets it: the frame its start argument counts up from. */
typedef OBJECT_OWN_VIEW {
    uint8_t unused_0;
    uint8_t frame_base;                 /* work_e */
} Stage10RowPiece;
OBJECT_OWN_FITS(Stage10RowPiece);

/* Kind $30's own state (the original's column $34B8). */
typedef OBJECT_OWN_VIEW {
    uint8_t follow;                     /* work_d: frames it follows the player once struck */
} Stage10Shot;
OBJECT_OWN_FITS(Stage10Shot);

/* Kind $31's own state (the original's column $34B8). */
typedef OBJECT_OWN_VIEW {
    uint8_t pick;                       /* work_d: its slot's low two bits, which pick its X speed */
} Stage10Drifter;
OBJECT_OWN_FITS(Stage10Drifter);

/* Kind $33's own state (the original's columns $34B8 to $36C8). Kind $34 sets `pick` and `mode` when it starts one. */
typedef OBJECT_OWN_VIEW {
    uint16_t angle;                     /* work_d (high) and work_e (low): the angle its X speed waves by */
    uint8_t list;                       /* work_f: the number of its frame list */
    uint8_t pick;                       /* work_g: the starter's count, its low three bits pick its list, place and angle step */
    uint8_t mode;                       /* work_h: the starter's low nibble; 0 it clears itself on a solid tile; bit 0 it waits to rise past Y $58 */
    uint16_t step;                      /* work_i (low) and work_j (high): the angle's step */
} Stage10Waver;
OBJECT_OWN_FITS(Stage10Waver);

/* Kind $34's own state (the original's columns $34B8 to $3568). */
typedef OBJECT_OWN_VIEW {
    uint8_t delay;                      /* work_d: frames before it starts the next piece */
    uint8_t mode;                       /* work_e: the start argument's low nibble, which the pieces take */
    uint8_t started;                    /* work_f: pieces started, which the pieces take */
} Stage10Starter;
OBJECT_OWN_FITS(Stage10Starter);

/* Kind $37's own state (the original's columns $34B8 and $3568). */
typedef OBJECT_OWN_VIEW {
    uint8_t count;                      /* work_d: crossings to make before it goes on ($10 to $13) */
    uint8_t unused_1;
    uint8_t list;                       /* work_f: the number of its frame list */
} Stage10Crosser;
OBJECT_OWN_FITS(Stage10Crosser);

/* Kind $36's own state (the original's columns $34B8 to $3828). Slot $11 is the master: it signals which segment (by start
   argument) is to come down; the others carry out the signal. */
typedef OBJECT_OWN_VIEW {
    uint8_t heading;                    /* work_d: the angle it flies along */
    uint16_t speed;                     /* work_e (high) and work_f (low): its speed while it homes */
    uint8_t point;                      /* work_g: which of eight points it circles toward */
    uint8_t count;                      /* work_h: frames left on the point it circles toward */
    uint8_t timer;                      /* work_i: the master's frames to its next signal */
    uint8_t wait;                       /* work_j: frames left of its gate's shutting or its homing */
    uint8_t swell;                      /* work_k: the phase its circling speed swells by */
    uint8_t step;                       /* work_l: the master's step in the signal table */
    int8_t signal;                      /* work_m: the master's signal (-1 none, else the start argument that is to come down) */
    uint8_t brought_down;               /* work_n: 1 once the master is hit: it rises instead of falling */
} Stage10Segment;
OBJECT_OWN_FITS(Stage10Segment);

#endif
