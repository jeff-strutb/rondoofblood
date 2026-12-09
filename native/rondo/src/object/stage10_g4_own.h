/*
 * stage10_g4_own.h: the own-state views of object/stage10_g4.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE10_G4_OWN_H
#define RONDO_OBJECT_STAGE10_G4_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The lead's own state (kind $41). */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* the angle it points; the trail's source */
    uint16_t bob;                       /* its bob, 8.8; the whole part joins the angle in the trail */
    uint8_t bob_phase;                  /* the angle its bob's cosine is taken of */
    uint8_t frames;                     /* counted on each frame */
    uint8_t way;                        /* which of the two walk speeds */
    uint8_t count;                      /* frames to the next state 4; halved by a hard hit */
    uint8_t mode;                       /* what the pieces do (LEAD_MODE_*; 0 they orbit) */
    uint8_t turns;                      /* turns made; its low bit picks the aim's offset */
} G4Lead;
OBJECT_OWN_FITS(G4Lead);

/* A piece's own state (kind $42). */
typedef OBJECT_OWN_VIEW {
    uint8_t index;                      /* its number from 0, its lag in the trail and its frame */
    uint8_t angle;                      /* the angle it flies along */
    uint16_t speed;                     /* its speed, 8.8 */
    uint8_t landed;                     /* 1 once piece $E has asked the ground */
} G4Piece;
OBJECT_OWN_FITS(G4Piece);

/* The spawner's own state (kind $44). */
typedef OBJECT_OWN_VIEW {
    uint16_t wait;                      /* places 0 and 1 (work_d, work_e): frames to its next try */
} G4Spawner;
OBJECT_OWN_FITS(G4Spawner);

/* The faller's own state (kind $45). */
typedef OBJECT_OWN_VIEW {
    uint8_t frames;                     /* counted on each frame */
    uint8_t angle;                      /* the angle it flies along, in even values */
    uint16_t speed;                     /* its speed, 8.8 */
    uint8_t point;                      /* which of the eight points about the player it makes for */
    uint8_t timer;                      /* frames left before it picks a point again */
} G4Faller;
OBJECT_OWN_FITS(G4Faller);

/* The spill's own state (kind $48). */
typedef OBJECT_OWN_VIEW {
    uint8_t count;                      /* frames of spilling left */
} G4Spill;
OBJECT_OWN_FITS(G4Spill);

/* The hopper's own state (kind $49). */
typedef OBJECT_OWN_VIEW {
    uint8_t frames;                     /* counted on each frame */
    uint8_t count;                      /* frames of a wait left */
    uint8_t cycle;                      /* its turns made; picks the next by its low three bits */
    bool kept;                          /* the start argument's bit 7, then true once its first wait is over */
} G4Scout;
OBJECT_OWN_FITS(G4Scout);

/* The kind $25 objects it starts keep $8C where kind $25 reads its frame base (G1Piece in stage10_g1.c). */
typedef OBJECT_OWN_VIEW {
    uint8_t unused_0;
    uint8_t count;
} G4ScoutRow;
OBJECT_OWN_FITS(G4ScoutRow);

#endif
