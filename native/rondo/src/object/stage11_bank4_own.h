/*
 * stage11_bank4_own.h: the own-state views of object/stage11_bank4.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE11_BANK4_OWN_H
#define RONDO_OBJECT_STAGE11_BANK4_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0 (work_d): the angle of its swing (its first random byte) */
} Stage11Leaper;
OBJECT_OWN_FITS(Stage11Leaper);

typedef OBJECT_OWN_VIEW {
    uint16_t wait;                      /* places 0 and 1 (work_d, work_e): frames until its next act (counted down) */
    uint8_t pieces;                     /* place 2 (work_f): the pieces it has started, whose kind the table at $9204 picks by its low bits */
} Stage11Thrower;
OBJECT_OWN_FITS(Stage11Thrower);

#endif
