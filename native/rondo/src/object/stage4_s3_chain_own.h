/*
 * stage4_s3_chain_own.h: the own-state view of object/stage4_s3_chain.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE4_S3_CHAIN_OWN_H
#define RONDO_OBJECT_STAGE4_S3_CHAIN_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $37, the emitter. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames between emissions, counted down */
    uint8_t count;                      /* the emissions made: its low three bits pick the kind */
} ChainEmitter;
OBJECT_OWN_FITS(ChainEmitter);

#endif
