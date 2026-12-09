/*
 * stage8s_kinds_own.h: the own-state view of object/stage8s_kinds.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE8S_KINDS_OWN_H
#define RONDO_OBJECT_STAGE8S_KINDS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t a;                          /* its angle, or its frame count */
    uint8_t count;
    uint8_t turn_wait;
} Stage8sFlyer;
OBJECT_OWN_FITS(Stage8sFlyer);

#endif
