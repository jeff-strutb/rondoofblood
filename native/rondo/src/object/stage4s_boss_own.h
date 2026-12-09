/*
 * stage4s_boss_own.h: the own-state view of object/stage4s_boss.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE4S_BOSS_OWN_H
#define RONDO_OBJECT_STAGE4S_BOSS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames to its next move */
    uint8_t count;                      /* the step it is in's count */
    uint8_t land_wait;
    uint8_t dash_frames;                /* its fast flight's frames left */
    uint8_t direction;                  /* its walk's direction */
    uint8_t moves;                      /* moves made: picks the next wait */
    uint8_t frames;                     /* counts every frame */
    uint8_t erase_step;                 /* its graphics' erasure step */
    uint8_t quiet;                      /* 1 once it is eaten away: its frames start no lists */
} Stage4sBoss;
OBJECT_OWN_FITS(Stage4sBoss);

#endif
