/*
 * stage5_e_own.h: the own-state views of object/stage5_e.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE5_E_OWN_H
#define RONDO_OBJECT_STAGE5_E_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The summoner (kind $3C) and its minions. */
typedef OBJECT_OWN_VIEW {
    uint8_t summoner;                   /* a minion: the slot of the summoner that started it */
    uint8_t pick;                       /* the summoner: which of two minions it summons */
    uint8_t minion;                     /* the summoner: the slot of the minion it started */
} Summoning;
OBJECT_OWN_FITS(Summoning);

/* Kind $3F, the drip emitter, and kind $45, the fish spawner: frames to the next; kinds $3D and $3E: the slot of the drop they
   follow. */
typedef OBJECT_OWN_VIEW { uint8_t first; } Stage5OneByte;
OBJECT_OWN_FITS(Stage5OneByte);

/* Kind $30, the platform. */
typedef OBJECT_OWN_VIEW {
    uint8_t stood_on;                   /* 1 while the player has been on it */
    uint8_t wait;                       /* frames it floats before it carries the player */
    uint8_t turns;                      /* the turns its drift has made */
} FloatingPlatform;
OBJECT_OWN_FITS(FloatingPlatform);

/* Kind $46, the fish. */
typedef OBJECT_OWN_VIEW {
    uint8_t paling;                     /* frames its paling has left (only this file reads or writes it; the fish's state 0 sets it) */
} Fish;
OBJECT_OWN_FITS(Fish);

#endif
