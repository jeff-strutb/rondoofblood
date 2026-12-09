/*
 * stage9_h_own.h: the own-state views of object/stage9.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE9_H_OWN_H
#define RONDO_OBJECT_STAGE9_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t ridden;                     /* place 0 (work_d): a bit a frame, newest in bit 0, of whether the player rides it */
    uint8_t unused_1_to_3[3];
    uint8_t wave;                       /* place 4 (work_h): its wave's step */
    uint8_t path;                       /* place 5 (work_i): the plank it is on (0 to $13), the path's entry */
    uint8_t loops;                      /* place 6 (work_j): the times the path has looped back to screen 3 */
    uint8_t bounce;                     /* place 7 (work_k): set by kind $2E as it passes under it: it bounces up */
    uint8_t barrel_hold;                /* place 8 (work_l): counted down as barrels roll; $30 set by the chain's shatter */
} Stage9Bell;
OBJECT_OWN_FITS(Stage9Bell);

/* The hanging bell (kinds $2A and $AA): the rolling bell sets its place on the rope as it starts; kind $2E makes it bounce. */
typedef OBJECT_OWN_VIEW {
    uint8_t rope_offset;                /* place 0 (work_d): its place along the rope from the rolling bell, signed across */
    uint8_t swing;                      /* place 1 (work_e): its swing's angle */
    uint8_t unused_2_3[2];
    uint8_t wave;                       /* place 4 (work_h): its wave's step */
    uint8_t unused_5_6[2];
    uint8_t bounce;                     /* place 7 (work_k): set by kind $2E as it passes it: it bounces up */
    uint8_t drop[3];                    /* places 8 to 10 (work_l the fraction, work_m, work_n): its Y from the rope while it bounces, 16.8 (object_own_24) */
    uint8_t ridden;                     /* place 11 (work_o): a bit a frame, newest in bit 0, of whether the player stands on it */
} Stage9HangingBell;
OBJECT_OWN_FITS(Stage9HangingBell);
OBJECT_OWN_PLACE(Stage9HangingBell, drop, 8);
OBJECT_OWN_PLACE(Stage9HangingBell, ridden, 11);

/* A count at place 0 (work_d), which several kinds keep; kind $44 sets kind $45's in the slot before it as it ambushes. */
typedef OBJECT_OWN_VIEW {
    uint8_t count;                      /* place 0 (work_d) */
} Stage9Count;
OBJECT_OWN_FITS(Stage9Count);

/* Kind $3A, a tossed piece: the diver (kind $38) sets its list and frames as it bursts. */
typedef OBJECT_OWN_VIEW {
    uint8_t list;                       /* place 0 (work_d): its frame list (stage9_toss_list) */
    uint8_t frames;                     /* place 1 (work_e): its frames before it becomes debris */
} Stage9Toss;
OBJECT_OWN_FITS(Stage9Toss);

/* Kind $3E, a spark: the swooper (kind $3D) sets its wait and its life as it bursts. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames before it orbits */
    uint8_t life;                       /* place 1 (work_e): frames before it becomes debris */
    uint8_t angle;                      /* place 2 (work_f): its orbit's angle */
} Stage9Spark3E;
OBJECT_OWN_FITS(Stage9Spark3E);

/* Kind $49, which comes in from the side: kind $2B sets its wait's and its first rise's entries as it starts four of them. */
typedef OBJECT_OWN_VIEW {
    uint8_t phase;                      /* place 0 (work_d): the angle of its bob, 2 more a frame */
    uint8_t unused_1;
    uint8_t comings;                    /* place 2 (work_f): counted on each time it comes in */
    uint8_t wait_pick;                  /* place 3 (work_g): its wait's entry */
    uint8_t wait;                       /* place 4 (work_h): frames before it moves */
    uint8_t rise_pick;                  /* place 5 (work_i): its first Y speed's entry */
} Stage9Side;
OBJECT_OWN_FITS(Stage9Side);

#endif
