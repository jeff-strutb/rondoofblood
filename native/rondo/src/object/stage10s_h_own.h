/*
 * stage10s_h_own.h: the own-state view of object/stage10s.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE10S_H_OWN_H
#define RONDO_OBJECT_STAGE10S_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The riser's own state (kind $24); its spawner (kind $23) sets its pick. */
typedef OBJECT_OWN_VIEW {
    uint16_t sway;                      /* places 0 (angle) and 1 (fraction): its sway's angle, 8.8 */
    uint8_t list;                       /* place 2: its list's number */
    uint8_t pick;                       /* place 3: what its spawner gave it (its low 3 bits pick its list, offset and turn) */
    uint16_t turn;                      /* places 4 (low) and 5 (high): what its sway turns by a frame */
} Stage10sRiser;
OBJECT_OWN_FITS(Stage10sRiser);

#endif
