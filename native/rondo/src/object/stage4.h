/*
 * stage4.h: stage 4's object kinds, one function for each handler its table (the objects' overlay at sector 07D9, the table at
 * $AA72) names. The files stage4_*.c hold them; stage4.c is the dispatch. A kind is added here and as a case in stage4.c.
 */
#ifndef RONDO_OBJECT_STAGE4_H
#define RONDO_OBJECT_STAGE4_H

#include <stdint.h>

#include "object/object.h"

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
#define SEGMENT_PARENT(o) (OBJECT_OWN(Stage4Segment, o)->parent)
#define SEGMENT_NUMBER(o) (OBJECT_OWN(Stage4Segment, o)->number)
#define SEGMENT_DELAY(o) (OBJECT_OWN(Stage4Segment, o)->delay)

/* wanted: the core's ExpandStageListsE (the stage 4 copy of ExpandStageLists, 07CF:277): the stage's lists expanded for the part
   section_index names; weak stand-in in object/wanted.c until the core makes it public. */
void expand_stage_lists_e(void);

#endif
