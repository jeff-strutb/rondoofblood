/*
 * stage6_b_platform_own.h: the own-state views of object/stage6_b_platform.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE6_B_PLATFORM_OWN_H
#define RONDO_OBJECT_STAGE6_B_PLATFORM_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $3F, the platforms (and their partner pair, whose slot a pair keeps in its start argument), and the rise that sounds with
   them: their own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t freed;                      /* set once the pair may sink (the first pair's at its start; the other's by kind $43) */
    uint8_t dipped;                     /* 1 once it has dipped under the player's landing */
    uint8_t sound_on;                   /* 1 while the platform's sound plays (kinds $3F and the rise) */
} Platform;
OBJECT_OWN_FITS(Platform);

/* Kind $43, the block: */
typedef OBJECT_OWN_VIEW {
    uint8_t shake;                      /* frames it shakes before it drops */
    uint8_t dropping;                   /* 1 once it falls */
} DroppingBlock;
OBJECT_OWN_FITS(DroppingBlock);

/* Kind $44: */
typedef OBJECT_OWN_VIEW { uint8_t voice_stopped; /* 1 once the voice has been stopped */ } FallVoice;
OBJECT_OWN_FITS(FallVoice);

#endif
