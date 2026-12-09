/*
 * stage4_s4_own.h: the own-state view of object/stage4_s4.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE4_S4_OWN_H
#define RONDO_OBJECT_STAGE4_S4_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $3A, the breakable; kind $3D, the falling spike trap; kind $40, the exit door: their own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t first;                      /* the breakable: the wait the argument gives, which a hit not by the player's state 2
                                           restores; the trap: frames to its next step; the door: frames of a wait, counted down */
    uint8_t second;                     /* the breakable: frames left to its next step, counted down; the door: the waits it has
                                           counted out (to four) */
    uint8_t caught;                     /* the door: 1 once a first hit has marked the kind 7 object in slot 5 caught */
} Stage4Fixture;
OBJECT_OWN_FITS(Stage4Fixture);

#endif
