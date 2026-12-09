/*
 * stage4_s2_h_own.h: the own-state view of object/stage4_s2.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE4_S2_H_OWN_H
#define RONDO_OBJECT_STAGE4_S2_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $26, the shot the thrower (kind $25, stage4_s2_b.c) starts and the shot's own code (stage4_s2_c.c) runs; and kinds $2A and
   $2B, the boss's parts (stage4_s2_c.c), and the swing kind $2B's state 2 runs (stage4_s2_d.c): their own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* the parts: the angle of their circle or swing (kind $2B: $80 once the water has flickered) */
    uint8_t second;                     /* the shot: which it is, 0 to 2 (the thrower's substate less one): picks its speeds; 2 hops;
                                           the parts: frames they wait or flicker the water, counted down */
} Stage4Part;
OBJECT_OWN_FITS(Stage4Part);

#endif
