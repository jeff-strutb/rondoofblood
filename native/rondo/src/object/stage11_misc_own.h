/*
 * stage11_misc_own.h: the own-state view of object/stage11_misc.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE11_MISC_OWN_H
#define RONDO_OBJECT_STAGE11_MISC_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $2D's own state: the picture it shows, then the frames it falls for. */
typedef OBJECT_OWN_VIEW {
    uint8_t picture;                    /* place 0 (work_d): its frame's entry (0 to 4) */
    uint8_t life;                       /* place 1 (work_e): frames before it becomes debris */
} Stage11Faller;
OBJECT_OWN_FITS(Stage11Faller);

#endif
