/*
 * stage6s_kinds_own.h: the own-state views of object/stage6s_kinds.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE6S_KINDS_OWN_H
#define RONDO_OBJECT_STAGE6S_KINDS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t index;                      /* its frame less $12 */
    uint8_t unused;
    int16_t vx;                         /* its speeds after its first step (the original kept them high byte first) */
    int16_t vy;
} Stage6sScatterOwn;
OBJECT_OWN_FITS(Stage6sScatterOwn);

typedef OBJECT_OWN_VIEW {
    uint8_t rises;
    int8_t wait;                        /* frames to its next rise, counted down: below 0 once the count has run out */
} Stage6sColumn;
OBJECT_OWN_FITS(Stage6sColumn);

typedef OBJECT_OWN_VIEW {
    uint8_t cracks;
    uint8_t pieces_left;                /* (a thrown piece's) */
} Stage6sWall;
OBJECT_OWN_FITS(Stage6sWall);

typedef OBJECT_OWN_VIEW {
    uint8_t wait;
    uint8_t place;                      /* the map row's place byte its burnt floor clears at */
    uint8_t pushed;                     /* 1 once the boss has pushed it */
} Stage6sGate;
OBJECT_OWN_FITS(Stage6sGate);

typedef OBJECT_OWN_VIEW {
    uint8_t wait;
    uint8_t dissolve;
} Stage6sRemains;
OBJECT_OWN_FITS(Stage6sRemains);

#endif
