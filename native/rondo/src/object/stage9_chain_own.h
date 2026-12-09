/*
 * stage9_chain_own.h: the own-state views of object/stage9_chain.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE9_CHAIN_OWN_H
#define RONDO_OBJECT_STAGE9_CHAIN_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint16_t anchor_y;                  /* 18 pixels above the slot before's Y */
    uint16_t anchor_x;                  /* the slot before's X */
    int32_t offset_y : 24;              /* its Y from the anchor, while it falls, signed 16.8 */
    int32_t offset_x : 24;              /* its X from the anchor, as it swings, signed 16.8 */
    uint8_t wait;                       /* frames before it sets off */
} Stage9Chain;
OBJECT_OWN_FITS(Stage9Chain);

typedef OBJECT_OWN_VIEW {
    uint8_t choice;                     /* its frame by stage9_shard_frame */
    uint8_t life;                       /* its frames before it becomes debris */
} Stage9ShardOwn;
OBJECT_OWN_FITS(Stage9ShardOwn);

#endif
