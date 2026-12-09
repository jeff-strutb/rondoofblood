/*
 * player_crashes_own.h: the own-state views of player/player_crashes.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_PLAYER_PLAYER_CRASHES_OWN_H
#define RONDO_PLAYER_PLAYER_CRASHES_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* ---- the crash objects' own state ---- */
typedef OBJECT_OWN_VIEW {
    union {
        uint8_t flight_angle;           /* kinds 6, 8, $0B, $0D and $10: the angle its velocity is set along */
        uint8_t rain_drop;              /* kind $0E, the rain: its next drop's slot less 6, 0 to 9 */
        uint8_t pair_rows_left;         /* kind $12, the pair that crosses the screen: rows of points left to clear */
    };
    union {
        uint8_t rain_place;             /* kind $0E: its next drop's place in the table, 0 to 15 */
        uint8_t pair_progress;          /* kind $12: the progress the stage's rows keep */
    };
    uint16_t flight_speed;              /* the fliers: the speed (8.8) along the angle */
    uint8_t unused_4[4];
    uint8_t link_stop;                  /* kind $13: 1 once a link was struck (the links set it on slot 5) */
    uint8_t link_stops_done;            /* kind $13: the stops taken */
} CrashOwn;
OBJECT_OWN_FITS(CrashOwn);
OBJECT_OWN_PLACE(CrashOwn, flight_speed, 2);
OBJECT_OWN_PLACE(CrashOwn, link_stop, 8);
OBJECT_OWN_PLACE(CrashOwn, link_stops_done, 9);

/* Kinds $0B and $0D (the wobbling fliers), their own view: the angle and the speed are at CrashOwn's places, the wobble's counts after
   them. Each kind of this file reads the slot's own bytes through its own view. */
typedef OBJECT_OWN_VIEW {
    uint8_t unused[4];
    uint8_t unused_4;
    uint8_t wobble_count;               /* frames of wobble left; 0 once it has grown to speed */
    uint8_t wobble_step;                /* the table's byte for the angle's wobble, by the speed's whole part */
} WobbleOwn;
OBJECT_OWN_FITS(WobbleOwn);
OBJECT_OWN_PLACE(WobbleOwn, wobble_count, 5);
OBJECT_OWN_PLACE(WobbleOwn, wobble_step, 6);

/* Kind 8, the chain: its own view. */
typedef OBJECT_OWN_VIEW {
    uint8_t unused[4];
    uint8_t unused_4;
    uint8_t chain_delay;                /* frames it waits before it moves */
    uint8_t chain_count;                /* the lead's steps, which index the path; a link's delay, the steps back it follows */
} ChainOwn;
OBJECT_OWN_FITS(ChainOwn);
OBJECT_OWN_PLACE(ChainOwn, chain_delay, 5);
OBJECT_OWN_PLACE(ChainOwn, chain_count, 6);

/* Kind $14, the swinging links: its own view. */
typedef OBJECT_OWN_VIEW {
    uint8_t unused_0;
    uint8_t link_angle;                 /* its angle round slot 5 */
    uint16_t link_reach;                /* its reach (8.8) */
    uint16_t link_width;                /* its width (8.8) */
} LinkOwn;
OBJECT_OWN_FITS(LinkOwn);

#endif
