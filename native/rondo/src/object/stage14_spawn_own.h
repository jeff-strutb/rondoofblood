/*
 * stage14_spawn_own.h: the own-state views of object/stage14_spawn.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE14_SPAWN_OWN_H
#define RONDO_OBJECT_STAGE14_SPAWN_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $2B's own state: the frames it waits before the next, and the number it gives the next it starts. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d) */
    uint8_t count;                      /* place 1 (work_e): counts the objects of kind $2C it has started */
} Stage14SpawnerOwn;
OBJECT_OWN_FITS(Stage14SpawnerOwn);

/* Kind $2C's own state: the flier that comes in from a side. Its rider (kind $2D) is started with its owner's slot at place 0. */
typedef OBJECT_OWN_VIEW {
    uint8_t phase;                      /* the angle of its bob, 2 more a frame */
    uint8_t wait;                       /* frames it bobs before it goes on */
} Stage14FlierOwn;
OBJECT_OWN_FITS(Stage14FlierOwn);

typedef OBJECT_OWN_VIEW {
    uint8_t owner;                      /* place 0 (work_d): the slot of the flier it rides */
} Stage14RiderOwn;
OBJECT_OWN_FITS(Stage14RiderOwn);

/* Kind $2E's own state: the flying pest that heads for points, spits and drops. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames of the spit's rest, then of its spit */
    uint8_t frames;                     /* place 1 (work_e): counts every frame */
    uint8_t angle;                      /* place 2 (work_f): the heading it flies on */
    uint16_t speed;                     /* 8.8 */
    uint8_t point;                      /* the point it heads for (0 to 7) */
    uint8_t point_wait;                 /* place 6 (work_j): frames before it picks another point */
    uint8_t flight;                     /* place 7 (work_k): frames before it spits */
} Stage14PestOwn;
OBJECT_OWN_FITS(Stage14PestOwn);

/* Kind $31's own state: its wait, one 16-bit count. */
typedef OBJECT_OWN_VIEW {
    uint16_t wait;
} Stage14DripOwn;
OBJECT_OWN_FITS(Stage14DripOwn);

/* Kind $32's own state: the drip that becomes a homing head (the kind $2C, $2E and $34 fall about it). */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* the heading it homes on */
    uint16_t speed;                     /* 8.8 */
    uint8_t wait;                       /* frames it is shown or held */
    uint8_t frames;                     /* counts every frame */
} Stage14HeadOwn;
OBJECT_OWN_FITS(Stage14HeadOwn);

#endif
