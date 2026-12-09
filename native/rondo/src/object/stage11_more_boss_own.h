/*
 * stage11_more_boss_own.h: the own-state views of object/stage11_more_boss.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE11_MORE_BOSS_OWN_H
#define RONDO_OBJECT_STAGE11_MORE_BOSS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The guard's own state, at the original's places (work_d to work_m). */
typedef OBJECT_OWN_VIEW {
    uint8_t ticks;                      /* place 0 (work_d): frames it has run (counted on; nothing reads it) */
    uint8_t patrol;                     /* place 1 (work_e): frames left of its patrol leg ($B0 a leg) */
    uint8_t wait;                       /* place 2 (work_f): frames before it picks what it does next (or before its turn ends) */
    uint8_t unused_3;
    uint8_t heading;                    /* place 4 (work_h): the way it walks (its facing kept; turned round at the end of a leg) */
    uint8_t stomp;                      /* place 5 (work_i): 1 when the player was above it when the stomp began (the list it plays) */
    uint8_t unused_6;
    uint8_t reason;                     /* place 7 (work_k): 1 when it turned to the player's height, 2 to his side (nothing in this file reads it) */
    uint8_t shed;                       /* place 8 (work_l): frames left of its end (it sheds a piece at eight of them) */
    uint8_t picks;                      /* place 9 (work_m): the picks it has made: its cycle's position */
} Stage11Guard;
OBJECT_OWN_FITS(Stage11Guard);

/* The keeper's own state, at the original's places (work_d to work_i). */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames before it changes step ($40 at the start and when hit; then the table at $C5BE's), and in state 5 before it is gone */
    uint8_t unused_1;
    uint8_t side;                       /* place 2 (work_f): the side it walks to (the index of its X speed) */
    uint8_t ticks;                      /* place 3 (work_g): frames it has run (counted on; nothing reads it) */
    uint8_t hops;                       /* place 4 (work_h): the hops it has made in state 5, to 6 */
    uint8_t pattern;                    /* place 5 (work_i): the steps of its pattern so far */
} Stage11Keeper;
OBJECT_OWN_FITS(Stage11Keeper);

/* What the keeper gives the kind $32 object it casts (stage11_more.c's view of it: only its place 1). */
typedef OBJECT_OWN_VIEW {
    uint8_t unused_0;                   /* place 0 (work_d): the object's own */
    uint8_t leap;                       /* place 1 (work_e): the kind of its leap */
} Stage11CastLeap;
OBJECT_OWN_FITS(Stage11CastLeap);

/* The boss's own state, at the original's places (work_d to work_k). */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames of the move it is in ($60 and $40 at its start) */
    uint8_t count;                      /* place 1 (work_e): frames on the first screen before it moves (state 4) */
    uint8_t heading;                    /* place 2 (work_f): the side it moves to (the index of its X speed) */
    uint8_t rounds;                     /* place 3 (work_g): the rounds it has made: the count of its next look is by its low two bits */
    uint8_t cycle;                      /* place 4 (work_h): the moves it has made (it starts at a random one): the next is by its low three bits */
    uint8_t ticks;                      /* place 5 (work_i): frames it has run (counted on; nothing reads it) */
    uint8_t released;                   /* place 6 (work_j): 1 once its health has gone below $17 and it let go of the object before it */
    uint8_t throws;                     /* place 7 (work_k): the throws it has left (a random 0 to 3 at each new move) */
} Stage11Boss;
OBJECT_OWN_FITS(Stage11Boss);

#endif
