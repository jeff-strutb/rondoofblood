/*
 * stage14s_h_own.h: the own-state views of object/stage14s.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE14S_H_OWN_H
#define RONDO_OBJECT_STAGE14S_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t wait;
    uint8_t angle;                      /* its heading (and its sway's while it floats down) */
    uint16_t speed;                     /* 8.8 */
    uint8_t point;                      /* the point it flies to; counts its calls */
    uint8_t frames;                     /* counts every frame */
    uint8_t patience;                   /* flying frames before it calls */
    uint8_t second_head;                /* 1 when the next head (kind $23) started is the second kind of attack: turned over by each head */
    uint8_t smoke;                      /* frames it smokes after a strike */
    uint8_t dissolve;                   /* its dissolve's step (0 to $3F) */
    uint8_t shot_wait;                  /* frames to its next shot */
} Stage14sBoss;
OBJECT_OWN_FITS(Stage14sBoss);

/* An arm's own state: its segments (kind $24 in slots $11 to $15) and hands (kind $25 in slots $17 and $18); the head (kind $23)
   swings the segments by their angle; a hand (and the first segment) holds the player. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* a segment's swing */
    uint8_t wait;
    uint8_t holding;                    /* 1 while it holds the player */
    int8_t pull_x;                      /* its pull's X speed on him in whole pixels, easing to 0 */
    int8_t pull_y;                      /* and Y */
} Stage14sArm;
OBJECT_OWN_FITS(Stage14sArm);

#endif
