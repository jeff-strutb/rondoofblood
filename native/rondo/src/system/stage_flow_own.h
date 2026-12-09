/*
 * stage_flow_own.h: the own-state view of system/stage_flow.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_SYSTEM_STAGE_FLOW_OWN_H
#define RONDO_SYSTEM_STAGE_FLOW_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The announcer object's own state: the pull (8.8) on its Y speed; its low byte is 0 once it has settled. */
typedef OBJECT_OWN_VIEW {
    uint8_t unused[4];
    uint16_t fall_pull;
} AnnouncerFall;
OBJECT_OWN_FITS(AnnouncerFall);
OBJECT_OWN_PLACE(AnnouncerFall, fall_pull, 4);

#endif
