/*
 * stage4s_kinds_own.h: the own-state views of object/stage4s_kinds.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE4S_KINDS_OWN_H
#define RONDO_OBJECT_STAGE4S_KINDS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t wait;
    uint8_t warned;                     /* 1 once its wait ran out and sound $99 played */
} Stage4sWaker;
OBJECT_OWN_FITS(Stage4sWaker);

typedef OBJECT_OWN_VIEW {
    uint8_t n;                          /* its number (0 to 2) */
    uint8_t wait;
} Stage4sShard;
OBJECT_OWN_FITS(Stage4sShard);

typedef OBJECT_OWN_VIEW {
    uint8_t n;                          /* its number, which its sender sets */
    uint8_t angle;
    uint8_t wait;
} Stage4sBobber;
OBJECT_OWN_FITS(Stage4sBobber);

typedef OBJECT_OWN_VIEW {
    uint8_t n;                          /* its number, which its sender sets */
} Stage4sThrown;
OBJECT_OWN_FITS(Stage4sThrown);

#endif
