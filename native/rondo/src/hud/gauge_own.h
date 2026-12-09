/*
 * gauge_own.h: the own-state view of hud/gauge.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_HUD_GAUGE_OWN_H
#define RONDO_HUD_GAUGE_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The gauge object's own state: the boss's life timer (not zero once the boss is done), and the flash's step. */
typedef OBJECT_OWN_VIEW {
    uint8_t life_timer;
    uint8_t flash_step;
} GaugeOwn;
OBJECT_OWN_FITS(GaugeOwn);

#endif
