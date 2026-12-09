/*
 * stage9_message_own.h: the own-state view of object/stage9_message.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE9_MESSAGE_OWN_H
#define RONDO_OBJECT_STAGE9_MESSAGE_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t glyphs;                     /* place 0 (work_d): glyphs written, the next one's place */
    uint16_t text;                      /* places 1 and 2 (work_e low, work_f high): its text's number (the original's place in it moved with `glyphs`) */
    uint8_t end_wait;                   /* place 3 (work_g): frames it waits after its last glyph */
} Stage9Message;
OBJECT_OWN_FITS(Stage9Message);

#endif
