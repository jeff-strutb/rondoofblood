/*
 * stage14s_kinds_own.h: the own-state views of object/stage14s_kinds.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE14S_KINDS_OWN_H
#define RONDO_OBJECT_STAGE14S_KINDS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 */
} Stage14sWait;
OBJECT_OWN_FITS(Stage14sWait);

typedef OBJECT_OWN_VIEW {
    uint16_t speed;                     /* 8.8 */
    uint8_t angle;
} Stage14sEye;
OBJECT_OWN_FITS(Stage14sEye);

#endif
