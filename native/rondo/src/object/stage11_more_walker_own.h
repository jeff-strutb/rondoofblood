/*
 * stage11_more_walker_own.h: the own-state views of object/stage11_more_walker.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE11_MORE_WALKER_OWN_H
#define RONDO_OBJECT_STAGE11_MORE_WALKER_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The walker's own state, at the original's places (work_d to work_i). */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames before it stops walking (set to $50, then from the table at $C093) */
    uint8_t side;                       /* place 1 (work_e): the side it walks to (0 or 1: the index of its speed and of the wall it probes) */
    uint8_t cycle;                      /* place 2 (work_f): counted on at each of its random moves; its low two bits pick the wait */
    uint8_t count;                      /* place 3 (work_g): frames of the step it is in */
    uint8_t ticks;                      /* place 4 (work_h): frames it has run (counted on; nothing reads it) */
    uint8_t armed;                      /* place 5 (work_i): 1 once it has been hit or the player was near: a hard hit then sends it to state 6 */
} Stage11Walker;
OBJECT_OWN_FITS(Stage11Walker);

/* The pieces it shatters into (kind $2D: stage11_misc.c's view of them) and the one it drops (kind $2E). */
typedef OBJECT_OWN_VIEW {
    uint8_t picture;                    /* place 0 (work_d): its frame's entry */
    uint8_t life;                       /* place 1 (work_e): frames before it becomes debris */
} Stage11Piece;
OBJECT_OWN_FITS(Stage11Piece);

#endif
