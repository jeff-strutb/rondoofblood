/*
 * stage6s_h_own.h: the own-state views of object/stage6s.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE6S_H_OWN_H
#define RONDO_OBJECT_STAGE6S_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $24, the secret route's boss (slot $10): its own state, which its hitbox follower (kind $26) reads. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;
    uint8_t count;
    uint8_t walk_dir;
    uint8_t walks;                      /* walks made: picks the next walk's length */
    uint8_t frames;                     /* counts every frame */
    uint8_t shows_hitbox;               /* 0 while its hitbox does not show: its frames start lists, and its hitbox follower shows */
    uint8_t wake_step;
    uint8_t struck;                     /* times struck (and, dying, its bounces) */
} Stage6sBoss;
OBJECT_OWN_FITS(Stage6sBoss);

/* Kind $27, a leaper the boss's slam sends: its number, 0 to 4, which picks its speeds. */
typedef OBJECT_OWN_VIEW { uint8_t number; } Stage6sLeaper;
OBJECT_OWN_FITS(Stage6sLeaper);

#endif
