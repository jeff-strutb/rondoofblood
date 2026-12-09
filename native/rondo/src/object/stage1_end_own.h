/*
 * stage1_end_own.h: the own-state view of object/stage1_end.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE1_END_OWN_H
#define RONDO_OBJECT_STAGE1_END_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 */
    uint8_t rounds;                     /* place 1 */
} Stage1Figure;
OBJECT_OWN_FITS(Stage1Figure);

#endif
