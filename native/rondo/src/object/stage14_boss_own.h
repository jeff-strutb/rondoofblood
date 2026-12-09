/*
 * stage14_boss_own.h: the own-state views of object/stage14_boss.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE14_BOSS_OWN_H
#define RONDO_OBJECT_STAGE14_BOSS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $4A's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames of what it is doing */
    uint8_t frames;                     /* place 1 (work_e): counts every frame */
    uint8_t angle;                      /* place 2 (work_f): the heading it flies on */
    uint16_t speed;                     /* 8.8 */
    uint8_t flight;                     /* place 7 (work_k): frames of its flight before it dives */
    uint8_t near;                       /* place 8 (work_l): the slot of the strike it has found near it */
    uint8_t attacks;                    /* place 9 (work_m): attacks begun */
    uint8_t holding;                    /* place 10 (work_n): 1 once it holds the player */
    int8_t held_dx;                     /* the player's offset from it in X while it holds him: the difference of the low bytes (stage0e_objects_c.c:1078-1081) */
    int8_t held_dy;                     /* and in Y */
} Stage14DragonOwn;
OBJECT_OWN_FITS(Stage14DragonOwn);

/* Kind $4C's own state: the shot that curves toward the player. */
typedef OBJECT_OWN_VIEW {
    uint8_t heading;                    /* place 0 (work_d) */
    uint16_t speed;                     /* 8.8 */
    uint8_t life;                       /* place 3 (work_g): frames before it becomes kind $9C */
} Stage14ShotOwn;
OBJECT_OWN_FITS(Stage14ShotOwn);

/* Kind $4D's own state: the brute. */
typedef OBJECT_OWN_VIEW {
    uint8_t direction;                  /* place 1 (work_e): the pick of its walk's X speed: 0 right, 1 left */
    uint8_t frames;                     /* place 2 (work_f): counts every frame */
    uint8_t acts;                       /* place 3 (work_g): counts its acts: picks the count of its walk and its next act */
    uint8_t walk;                       /* place 4 (work_h): frames of its walk before it turns to the other state */
} Stage14BruteOwn;
OBJECT_OWN_FITS(Stage14BruteOwn);

#endif
