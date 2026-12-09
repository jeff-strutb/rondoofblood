/*
 * stage10s_boss_own.h: the own-state view of object/stage10s_boss.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE10S_BOSS_OWN_H
#define RONDO_OBJECT_STAGE10S_BOSS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

#pragma pack(push, 1)              /* its 16-bit fields keep the original's odd column places */
typedef OBJECT_OWN_VIEW {
    uint8_t frames;                     /* counts every frame */
    uint8_t wait;
    uint8_t count;                      /* its cue count while rising; its walk's count on the ground */
    uint8_t angle;                      /* its heading in flight; its sway on the ground */
    uint16_t speed;                     /* its flight's speed, 8.8 */
    uint8_t target;                     /* the point (0 to 7) it flies at */
    uint8_t retarget;                   /* frames before it picks another */
    uint8_t quiet;                      /* 1 once dying: its frames cue nothing */
    uint8_t bat_wait;
    uint8_t zone;                       /* where it stands on the level: 0 the middle, 1 near an edge, 2 at one */
    uint8_t side;                       /* which half of the level (1 the right) */
    uint8_t dissolve;                   /* its dissolve's step (0 to $3F) */
} Stage10sBoss;
#pragma pack(pop)
OBJECT_OWN_FITS(Stage10sBoss);

#endif
