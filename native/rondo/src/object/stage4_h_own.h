/*
 * stage4_h_own.h: the own-state view of object/stage4.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE4_H_OWN_H
#define RONDO_OBJECT_STAGE4_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $35, a segment of the chain (stage4_s3_chain.c), which the rider (kind $33, stage4_s2_e.c) starts: its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t delay;                      /* frames it waits, counted down, once the body is in state 3 */
    uint16_t angle;                     /* its angle, 8.8 */
    uint16_t phase;                     /* its swing's phase, 8.8 */
    uint8_t swings;                     /* the swings it has turned at an end of: its low two bits pick the pendulum's pull */
    uint16_t radius;                    /* its radius, 8.8 */
    uint8_t parent;                     /* the slot of the body it follows */
    uint8_t number;                     /* its number in the chain, from 0 (picks its frame and its place) */
} Stage4Segment;
OBJECT_OWN_FITS(Stage4Segment);

#endif
