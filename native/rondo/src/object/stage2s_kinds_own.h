/*
 * stage2s_kinds_own.h: the own-state views of object/stage2s_kinds.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE2S_KINDS_OWN_H
#define RONDO_OBJECT_STAGE2S_KINDS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t aimed;                      /* 1 once it has taken its aim */
    int8_t aim_x;                       /* the player's X and Y less its own when it took aim, worn towards 0 a frame */
    int8_t aim_y;
} Stage2sFollower;
OBJECT_OWN_FITS(Stage2sFollower);

typedef OBJECT_OWN_VIEW {
    uint8_t frames;                     /* counts every frame */
} Stage2sRunner;
OBJECT_OWN_FITS(Stage2sRunner);

#endif
