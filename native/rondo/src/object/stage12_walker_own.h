/*
 * stage12_walker_own.h: the own-state views of object/stage12_walker.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE12_WALKER_OWN_H
#define RONDO_OBJECT_STAGE12_WALKER_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t frames;                     /* place 0 (work_d): counts every frame */
    uint8_t way;                        /* place 1 (work_e): which of the two walk speeds */
    uint8_t rest;                       /* place 2 (work_f): frames of walking before its next move */
    uint8_t unused_3;                   /* place 3 (work_g) */
    uint8_t cycle;                      /* place 4 (work_h): its next move's place in the cycle */
    uint8_t shake;                      /* place 5 (work_i): frames of the shake a hit starts */
} Stage12Walker1;
OBJECT_OWN_FITS(Stage12Walker1);

/* What the walker sets of the objects it starts: a kind $34's mirror (its first own byte) and a kind $35's turn (its sixth), as
   stage12_more.c's views of them. */
typedef OBJECT_OWN_VIEW {
    uint8_t mirrored;                   /* place 0 (work_d) */
} Stage12SmallPlatform;
OBJECT_OWN_FITS(Stage12SmallPlatform);

typedef OBJECT_OWN_VIEW {
    uint8_t unused_0_4[5];       /* places 0 to 4 */
    uint8_t turn;                       /* place 5 (work_i) */
} Stage12SpinnerStart;
OBJECT_OWN_FITS(Stage12SpinnerStart);
OBJECT_OWN_PLACE(Stage12SpinnerStart, turn, 5);

typedef OBJECT_OWN_VIEW {
    uint8_t frames;                     /* place 0 (work_d): counts every frame */
    uint8_t way;                        /* place 1 (work_e): which of the two walk speeds */
    uint8_t rest;                       /* place 2 (work_f): frames of walking before its next move */
    uint8_t wait;                       /* place 3 (work_g): frames of a move */
    uint8_t cycle;                      /* place 4 (work_h): its next move's place in the cycle */
    uint8_t unused_5;                   /* place 5 (work_i) */
    uint8_t drip_at;                    /* place 6 (work_j): which of the sixteen places the next drop falls at */
    uint8_t drip_wait;                  /* place 7 (work_k): frames to the next drop */
    uint8_t dissolve;                   /* place 8 (work_l): its dissolve's step */
} Stage12Walker2;
OBJECT_OWN_FITS(Stage12Walker2);

/* The shield (kind $3B in slot $11) keeps whether it has been struck as its first own byte (stage12_kinds.c's Stage12Shield). */
typedef OBJECT_OWN_VIEW {
    uint8_t struck;                     /* place 0 */
} Stage12ShieldStruck;
OBJECT_OWN_FITS(Stage12ShieldStruck);

#endif
