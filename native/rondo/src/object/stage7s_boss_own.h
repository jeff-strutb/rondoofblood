/*
 * stage7s_boss_own.h: the own-state view of object/stage7s_boss.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE7S_BOSS_OWN_H
#define RONDO_OBJECT_STAGE7S_BOSS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t wait;
    uint8_t angle;
    uint16_t speed;                     /* 8.8 */
    uint8_t frames;                     /* counts every frame */
    uint8_t drifts;                     /* drifts made: picks the next's speed and slowing */
    uint8_t drift_wait;                 /* frames before its next attack */
    uint8_t attacks;                    /* attacks made: picks the next */
    uint8_t bouncers;                   /* bouncers sent: picks the next's angle */
} Stage7sBoss;
OBJECT_OWN_FITS(Stage7sBoss);

#endif
