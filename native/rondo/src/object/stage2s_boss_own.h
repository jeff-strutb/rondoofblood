/*
 * stage2s_boss_own.h: the own-state view of object/stage2s_boss.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE2S_BOSS_OWN_H
#define RONDO_OBJECT_STAGE2S_BOSS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t frames;                     /* counts every frame */
    uint8_t count;                      /* the wait or count of the step it is in */
    uint8_t attacks;                    /* attacks made: picks the next */
    uint8_t quiet;                      /* 1 once it has sunk: its frames start no lists */
    uint8_t turned_off_band;            /* it was away from the screen's middle as its walk began */
    uint8_t dissolve;                   /* its dissolve's step (0 to $3F) */
} Stage2sBoss;
OBJECT_OWN_FITS(Stage2sBoss);

#endif
