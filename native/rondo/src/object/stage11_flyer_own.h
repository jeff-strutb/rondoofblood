/*
 * stage11_flyer_own.h: the own-state view of object/stage11_flyer.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE11_FLYER_OWN_H
#define RONDO_OBJECT_STAGE11_FLYER_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The flyer's own state, at the original's places (work_d to work_k). */
typedef OBJECT_OWN_VIEW {
    uint8_t unused_0;                   /* place 0 (work_d): not used by this kind */
    uint8_t walk;                       /* place 1 (work_e): frames it turns for, then walks for */
    uint16_t timer;                     /* places 2 and 3 (work_f, work_g): frames it walks and hops in state 5 before it is thrown up (state 8) */
    uint8_t fade;                       /* place 4 (work_h): the frames its colour fades after its dive */
    uint8_t phase;                      /* place 5 (work_i): the angle of its weave on Y */
    uint8_t angle;                      /* place 6 (work_j): the angle of its sweep on X */
    uint8_t bounces;                    /* place 7 (work_k): the bounces it has made */
    uint8_t weave;                      /* frames it weaves for before it may dive: the original kept it in place 3 (work_g), where the timer takes
                                           over at the dive; the two never live at once (the timer is read in state 5 only), so each is its own field */
} Stage11Flyer;
OBJECT_OWN_FITS(Stage11Flyer);

#endif
