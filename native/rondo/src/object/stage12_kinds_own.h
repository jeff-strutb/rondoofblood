/*
 * stage12_kinds_own.h: the own-state views of object/stage12_kinds.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE12_KINDS_OWN_H
#define RONDO_OBJECT_STAGE12_KINDS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t direction;                  /* place 0: counts its steps */
} Stage12Spewer;
OBJECT_OWN_FITS(Stage12Spewer);

typedef OBJECT_OWN_VIEW {
    uint8_t number;                     /* place 0: its number (0 to 7 from a burst, 0 to $0F from a drip), which picks its speeds */
} Stage12Piece;
OBJECT_OWN_FITS(Stage12Piece);

typedef OBJECT_OWN_VIEW {
    uint8_t struck;                     /* place 0: 1 once struck lightly */
} Stage12Shield;
OBJECT_OWN_FITS(Stage12Shield);

#endif
