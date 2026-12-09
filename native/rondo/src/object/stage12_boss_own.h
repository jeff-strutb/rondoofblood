/*
 * stage12_boss_own.h: the own-state views of object/stage12_boss.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE12_BOSS_OWN_H
#define RONDO_OBJECT_STAGE12_BOSS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0 (work_d): the angle it flies at while it orbits */
    uint8_t timer;                      /* place 1 (work_e): frames of a wait */
    uint8_t frames;                     /* place 2 (work_f): counts every frame */
    uint8_t shown;                      /* place 3 (work_g): the frame it shows when it is not flickered out */
    uint8_t orbit;                      /* place 4 (work_h): frames of orbit left */
    uint8_t cycle;                      /* place 5 (work_i): its next move's place in the cycle */
} Stage12Boss;
OBJECT_OWN_FITS(Stage12Boss);

/* A piece a drip starts (kind $2B): its number is its first own byte, as stage12_kinds.c's. */
typedef OBJECT_OWN_VIEW {
    uint8_t number;                     /* place 0 (work_d) */
} Stage12DripPiece;
OBJECT_OWN_FITS(Stage12DripPiece);

typedef OBJECT_OWN_VIEW {
    uint8_t age;                        /* place 0 (work_d): counts every frame */
    uint8_t wait;                       /* place 1 (work_e): frames it flies for */
} Stage12Debris;
OBJECT_OWN_FITS(Stage12Debris);

#endif
