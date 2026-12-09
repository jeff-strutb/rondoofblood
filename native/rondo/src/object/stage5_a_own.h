/*
 * stage5_a_own.h: the own-state views of object/stage5_a.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE5_A_OWN_H
#define RONDO_OBJECT_STAGE5_A_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $3A, the breakable wall; kind $32, the one that carries a child: one count each. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* the wall: frames it waits broken before it falls; the carrier: frames it falls before it clears */
} Stage5Waiter;
OBJECT_OWN_FITS(Stage5Waiter);

/* Kind $22, the crumbling column. */
typedef OBJECT_OWN_VIEW {
    uint8_t pieces;                     /* pieces it has left */
    uint8_t wait;                       /* frames to its next crumble */
} CrumblingColumn;
OBJECT_OWN_FITS(CrumblingColumn);

/* Kind $33, the banner. */
typedef OBJECT_OWN_VIEW {
    uint8_t glyphs;                     /* glyphs written (the glyph's place, and the glyph of its text it writes next) */
    uint8_t text;                       /* its text's number (stage5_banner_text) */
    uint8_t end_wait;                   /* frames it waits after its last glyph */
} Banner;
OBJECT_OWN_FITS(Banner);

/* Kind $40, the platform on water. */
typedef OBJECT_OWN_VIEW {
    uint8_t stood_on;                   /* 1 while the player has been on it */
} WaterPlatform;
OBJECT_OWN_FITS(WaterPlatform);

#endif
