/*
 * stage10_g1_own.h: the own-state views of object/stage10_g1.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE10_G1_OWN_H
#define RONDO_OBJECT_STAGE10_G1_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $25's own state, which kind $23 sets as it starts the piece. */
typedef OBJECT_OWN_VIEW {
    uint8_t unused_0[1];
    uint8_t frame_base;                 /* place 1 (work_e): added to its start argument for its frame */
} G1Piece;
OBJECT_OWN_FITS(G1Piece);
OBJECT_OWN_PLACE(G1Piece, frame_base, 1);

typedef OBJECT_OWN_VIEW {
    uint8_t unused_0[1];
    uint8_t side;                       /* place 1 (work_e): 0 or 1, the walk's direction (the speed table's index) */
    uint8_t unused_2;
    uint8_t wait;                       /* frames to wait before the next state */
    uint8_t unused_5[3];
    uint8_t steps;                      /* place 8 (work_l): steps left before it turns */
} G1Scatterer;
OBJECT_OWN_FITS(G1Scatterer);
OBJECT_OWN_PLACE(G1Scatterer, side, 1);
OBJECT_OWN_PLACE(G1Scatterer, wait, 3);
OBJECT_OWN_PLACE(G1Scatterer, steps, 7);

typedef OBJECT_OWN_VIEW {
    uint16_t timer;                     /* places 0 and 1 (work_d high, work_e low): frames to wait before the next chaser */
} G1Timer;
OBJECT_OWN_FITS(G1Timer);

typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0 (work_d): the angle it flies at, even */
    uint16_t speed;                     /* places 1 and 2 (work_e high, work_f low): its speed, 8.8 */
    uint8_t pick;                       /* place 3 (work_g): which of the eight offsets round the player it aims at */
    uint8_t wait;                       /* place 4 (work_h): frames before it picks again */
    uint8_t settled;                    /* place 5 (work_i): 1 once it has come down the first row */
} G1Chaser;
OBJECT_OWN_FITS(G1Chaser);

typedef OBJECT_OWN_VIEW {
    uint8_t piece_place;                /* place 1 (work_e): the row of its speeds, before the player's side is mixed in */
    uint8_t charge;                     /* place 2 (work_f): frames it waits out */
} G1Walker;
OBJECT_OWN_FITS(G1Walker);

typedef OBJECT_OWN_VIEW {
    uint8_t timer;                      /* place 0 (work_d): frames it lives */
} G1Fish;
OBJECT_OWN_FITS(G1Fish);

#endif
