/*
 * stage12s_kinds_own.h: the own-state views of object/stage12s_kinds.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE12S_KINDS_OWN_H
#define RONDO_OBJECT_STAGE12S_KINDS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 */
} Stage12sCry;
OBJECT_OWN_FITS(Stage12sCry);

typedef OBJECT_OWN_VIEW {
    uint8_t direction;                  /* place 0: counts its steps */
} Stage12sSpewer;
OBJECT_OWN_FITS(Stage12sSpewer);

typedef OBJECT_OWN_VIEW {
    uint8_t count;                      /* place 0 */
} Stage12sImage;
OBJECT_OWN_FITS(Stage12sImage);

#endif
