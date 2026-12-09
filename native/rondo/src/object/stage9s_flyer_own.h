/*
 * stage9s_flyer_own.h: the own-state view of object/stage9s_flyer.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE9S_FLYER_OWN_H
#define RONDO_OBJECT_STAGE9S_FLYER_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

#pragma pack(push, 1)              /* its 16-bit fields keep the original's odd column places */
typedef OBJECT_OWN_VIEW {
    uint8_t list;                       /* place 0: its frame list (@routine 0F6B:711) */
    uint8_t count;                      /* place 1: its wait */
    union {                             /* places 2 and 3: the throwers' waits; dead, the death circle's angle, 8.8, which the original goes on from in the same two bytes */
        struct {
            uint8_t drop_reload;        /* place 3, the circle's fraction (the low byte): the wait between throwers */
            uint8_t drop_wait;          /* place 2, the circle's angle (the high byte): frames to its next thrower */
        };
        uint16_t circle;
    };
    uint8_t health_kept;                /* place 4: its health as it was */
    uint8_t unused_5_to_7[3];
    uint16_t swing;                     /* places 8 (fraction) and 9 (angle): its loop's angle, 8.8 */
    uint16_t bob;                       /* places 10 (angle) and 11 (fraction): its figure eight's up-down angle, 8.8 */
    uint8_t resume;                     /* place 12: the step it goes back to after dropping */
} Stage9sFlyer;
#pragma pack(pop)
OBJECT_OWN_FITS(Stage9sFlyer);

#endif
