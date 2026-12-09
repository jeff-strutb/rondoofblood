/*
 * stage2_a_h_own.h: the own-state views of object/stage2_a.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE2_A_H_OWN_H
#define RONDO_OBJECT_STAGE2_A_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kinds $21 and $45 wait on a 16-bit count of frames. */
typedef OBJECT_OWN_VIEW {
    uint16_t wait;
} Stage2Waiter;
OBJECT_OWN_FITS(Stage2Waiter);

/* Kind $33 keeps its number, 0 to 3, the table rows of its speeds and list are by (the walker and the big walker start four); the
   number is the kind's only own byte, and it is read only of objects that set it (start_four_pieces). */
typedef OBJECT_OWN_VIEW {
    uint8_t number;
} Stage2Piece;
OBJECT_OWN_FITS(Stage2Piece);

#endif
