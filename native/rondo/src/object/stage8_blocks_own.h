/*
 * stage8_blocks_own.h: the own-state views of object/stage8_blocks.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE8_BLOCKS_OWN_H
#define RONDO_OBJECT_STAGE8_BLOCKS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The own state of a block that moves to a Y (kinds $2F and $30). */
typedef OBJECT_OWN_VIEW {
    uint16_t rest;                      /* the Y pixel it sinks to */
    int8_t travel;                      /* the switch's frames of sinking left, below 0 when they are done */
} Stage8SinkingBlock;
OBJECT_OWN_FITS(Stage8SinkingBlock);

/* The own state of a block that moves for a count of frames (kinds $31 and $32). */
typedef OBJECT_OWN_VIEW {
    uint8_t frames;
    uint8_t ride_dx, ride_dy;           /* the slider's offset from the player as it rides with him (pixel low bytes; the original
                                           kept them in its speeds' low bytes, which riding does not move it by) */
} MovingBlock;
OBJECT_OWN_FITS(MovingBlock);

/* The event block's own state (kind $35). */
typedef OBJECT_OWN_VIEW {
    uint8_t let_go;                     /* stepped on once its event is marked */
} EventBlock;
OBJECT_OWN_FITS(EventBlock);

#endif
