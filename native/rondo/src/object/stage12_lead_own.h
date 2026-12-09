/*
 * stage12_lead_own.h: the own-state views of object/stage12_lead.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE12_LEAD_OWN_H
#define RONDO_OBJECT_STAGE12_LEAD_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

#pragma pack(push, 1)              /* its 16-bit fields keep the original's odd column places */
/* The lead's own state (kind $2C in slot $10); the streamers read its angle and its mode. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0 (work_d): the angle it points; the trail's source */
    uint16_t bob;                       /* places 1 and 2 (work_e high, work_f low): its bob, 8.8; the whole part joins the angle in the trail */
    uint8_t phase;                      /* place 3 (work_g): the angle its bob's cosine is taken of */
    uint8_t frames;                     /* place 4 (work_h): counts every frame */
    uint8_t way;                        /* place 5 (work_i): which of the two walk speeds */
    uint8_t unused_6;                   /* place 6 (work_j) */
    uint8_t count;                      /* place 7 (work_k): frames to the next turn; halved by a charge */
    uint8_t steps;                      /* place 8 (work_l): a count of the turn's moves, then of its death */
    uint8_t mode;                       /* place 9 (work_m): 1 while it aims, 0 otherwise: the streamers go on by it */
    uint8_t moves;                      /* place 10 (work_n): the moves its turns have made: picks the next */
    uint8_t dissolve;                   /* place 11 (work_o): its dissolve's step */
    uint8_t hits;                       /* place 12 (work_p): the charges it has made */
} Stage12Lead;
#pragma pack(pop)
OBJECT_OWN_FITS(Stage12Lead);

/* A streamer's own state (kind $2D). */
typedef OBJECT_OWN_VIEW {
    uint8_t index;                      /* place 0 (work_d): its number, 0 to 7 */
    uint8_t angle;                      /* place 1 (work_e): the angle it flies along */
    uint8_t unused_2_3[2];              /* places 2 and 3 (work_f, work_g) */
    uint8_t count;                      /* place 4 (work_h): frames of its turn */
    uint16_t speed;                     /* place 5 (work_i): its speed in pixels a frame, 8.8 (wraps at 256 pixels as the original's byte did) */
} Stage12Streamer;
OBJECT_OWN_FITS(Stage12Streamer);

#endif
