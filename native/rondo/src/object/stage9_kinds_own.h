/*
 * stage9_kinds_own.h: the own-state views of object/stage9_kinds.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE9_KINDS_OWN_H
#define RONDO_OBJECT_STAGE9_KINDS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t thrown[2];                  /* the thrown item's own (ItemOwn) */
    uint8_t life;                       /* its frames left */
} Stage9Tumble;
OBJECT_OWN_FITS(Stage9Tumble);

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames before the next piece */
    uint8_t count;                      /* the pieces started, which pick the next kind */
} Stage9Pieces;
OBJECT_OWN_FITS(Stage9Pieces);

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* its frames before it sets off */
    uint8_t frames;                     /* counted on each frame */
    uint16_t arc;                       /* its flight's angle, 8.8 */
} Stage9Flyer;
OBJECT_OWN_FITS(Stage9Flyer);

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* its drift's frames */
    uint8_t caught;                     /* in section 3, set once it has caught the player's kind 7 */
} Stage9RouteDoor;
OBJECT_OWN_FITS(Stage9RouteDoor);

typedef OBJECT_OWN_VIEW {
    uint8_t stood_on;                   /* 1 while the player stands on it */
    uint8_t rest_y;                     /* its Y low as it loaded */
} Stage9Weight;
OBJECT_OWN_FITS(Stage9Weight);

typedef OBJECT_OWN_VIEW {
    uint8_t picks;                      /* counted on at each pick; its low four bits pick the next phase */
    uint8_t wait;                       /* its rest after landing */
    uint8_t hop;                        /* its hop, 0 far, 1 near */
} Stage9Hopper;
OBJECT_OWN_FITS(Stage9Hopper);

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames of a step */
    uint8_t steps;                      /* its steps after it is struck */
} Stage9StruckDoor;
OBJECT_OWN_FITS(Stage9StruckDoor);

/*
 * @routine 0EBB:1EB LiftWhenRoute0EBB
 * WHAT IT DOES: Kind $4F. Its record (the stage's VRAM buffer byte 2 $14, sprite set 6, frame 5, attribute $88); once a way out is
 * asked for, sound $C8; then 2 pixels down a frame, $21 frames, and it goes.
 * WAITS: no.
 */
typedef OBJECT_OWN_VIEW {
    int8_t count;                       /* its frames left, counted down to below 0 */
} Stage9Lift;
OBJECT_OWN_FITS(Stage9Lift);

#endif
