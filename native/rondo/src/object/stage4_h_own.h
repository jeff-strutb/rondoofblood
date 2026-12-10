/*
 * stage4_h_own.h: the own-state view of object/stage4.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE4_H_OWN_H
#define RONDO_OBJECT_STAGE4_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $35, a segment of the chain (stage4_s3_chain.c), which the rider (kind $33, stage4_s2_e.c) starts: its own state, each byte
   at the original's column (OBJ_WORK_D to OBJ_WORK_M, bytes 0 to 9). Byte 10 (OBJ_WORK_N) is the hit tests' (object_h_own.h): the
   segment's attack power, which the rider sets when the chain breaks and the swing counts down. The 8.8 values are kept as their
   two bytes, whole part first, as the original's columns hold them (stage4_s3_chain.c joins them). */
typedef OBJECT_OWN_VIEW {
    uint8_t delay;                      /* frames it waits, counted down, once the body is in state 3 */
    uint8_t angle_whole;                /* its angle, 8.8: the whole part, then the fraction */
    uint8_t angle_fraction;
    uint8_t phase_whole;                /* its swing's phase, 8.8 */
    uint8_t phase_fraction;
    uint8_t swings;                     /* the swings it has turned at an end of: its low two bits pick the pendulum's pull */
    uint8_t radius_whole;               /* its radius, 8.8 */
    uint8_t radius_fraction;
    uint8_t parent;                     /* the slot of the body it follows */
    uint8_t number;                     /* its number in the chain, from 0 (picks its frame and its place) */
} Stage4Segment;
OBJECT_OWN_FITS(Stage4Segment);
OBJECT_OWN_PLACE(Stage4Segment, delay, 0);
OBJECT_OWN_PLACE(Stage4Segment, angle_whole, 1);
OBJECT_OWN_PLACE(Stage4Segment, angle_fraction, 2);
OBJECT_OWN_PLACE(Stage4Segment, phase_whole, 3);
OBJECT_OWN_PLACE(Stage4Segment, phase_fraction, 4);
OBJECT_OWN_PLACE(Stage4Segment, swings, 5);
OBJECT_OWN_PLACE(Stage4Segment, radius_whole, 6);
OBJECT_OWN_PLACE(Stage4Segment, radius_fraction, 7);
OBJECT_OWN_PLACE(Stage4Segment, parent, 8);
OBJECT_OWN_PLACE(Stage4Segment, number, 9);

#endif
