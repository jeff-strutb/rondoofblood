/*
 * stage8s_boss_own.h: the own-state view of object/stage8s_boss.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE8S_BOSS_OWN_H
#define RONDO_OBJECT_STAGE8S_BOSS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The pickup it becomes reads its places 0 and 1 (count, direction) as it leaves them. */
typedef OBJECT_OWN_VIEW {
    uint8_t count;                      /* the wait or count of the step it is in */
    uint8_t direction;                  /* its walk's direction (0 right, 1 left) */
    uint8_t frames;                     /* counts every frame */
    uint8_t attacks;                    /* attacks picked: picks the next */
    uint8_t walks;                      /* walk steps before its next attack */
    uint8_t drops;                      /* stones dropped: picks the next's X */
    uint8_t dissolve;                   /* its dissolve's step (0 to $3F) */
} Stage8sBoss;
OBJECT_OWN_FITS(Stage8sBoss);

#endif
