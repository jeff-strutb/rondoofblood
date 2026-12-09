/*
 * stage10s_kinds_own.h: the own-state views of object/stage10s_kinds.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE10S_KINDS_OWN_H
#define RONDO_OBJECT_STAGE10S_KINDS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0: frames before it may send again */
    uint8_t unused_1;
    uint8_t sent;                       /* place 2: sends made: each riser's pick */
} Stage10sSpawner;
OBJECT_OWN_FITS(Stage10sSpawner);

typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0 */
    uint16_t speed;                     /* places 1 (high) and 2 (low): 8.8 */
    uint8_t count;                      /* place 3 */
} Stage10sBat;
OBJECT_OWN_FITS(Stage10sBat);

typedef OBJECT_OWN_VIEW {
    uint8_t unused_0;
    uint8_t count;                      /* place 1 */
} Stage10sFlash;
OBJECT_OWN_FITS(Stage10sFlash);

typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0 */
    uint16_t speed;                     /* places 1 (high) and 2 (low): 8.8 */
} Stage10sSeeker;
OBJECT_OWN_FITS(Stage10sSeeker);

#endif
