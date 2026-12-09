/*
 * maria_h_own.h: the own-state views of player/maria.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_PLAYER_MARIA_H_OWN_H
#define RONDO_PLAYER_MARIA_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* A flying or falling object of hers: the angle its velocity is set along (items 3 and 8, kinds 15, 16 and 19), the speed (8.8)
   items 3 and 8 fly along it at, and the pull (8.8) MariaObjectFallCapped adds to its Y speed each frame. */
typedef OBJECT_OWN_VIEW {
    uint8_t fly_angle;
    uint16_t fly_speed;
    uint8_t unused;
    int16_t fall_pull;
} MariaFlight;
OBJECT_OWN_FITS(MariaFlight);

/* Kinds 15 and 16 (the swoop): the same angle, and the speed (8.8) they swoop at one place on from items 3's and 8's. */
typedef OBJECT_OWN_VIEW {
    uint8_t fly_angle;
    uint8_t unused;
    uint16_t swoop_speed;
} MariaSwoop;
OBJECT_OWN_FITS(MariaSwoop);

/* The one-byte own state of her other objects, by kind. */
typedef OBJECT_OWN_VIEW {
    union {
        uint8_t wall_turns;             /* kind 2: the turns left at walls; at 0 it goes to state 4 instead of 3 */
        uint8_t piece_next;             /* crash kind 0: its next piece's slot less 6 (0 to 8) */
        uint8_t attack_slot;            /* item 7's part: the slot of the attack's object it follows */
        bool spawned;                   /* kind 17: false until it has made kind 23 */
        uint8_t burst_value;            /* a burst piece (kind $9A): the value it is given */
        uint8_t companion_rows;         /* her companions: rows */
        uint8_t item4_tiles_done;       /* item 4: the tiles done */
    };
    union {
        uint8_t held_x_offset;          /* kind 12 (item 4's extra): her X less its own while caught above her */
        uint8_t piece_place;            /* crash kind 0: its next piece's place in the places table (0 to 15) */
        uint8_t burst_number;           /* a burst piece: its number */
        uint8_t companion_index;        /* her companions: the index */
    };
    uint8_t unused[3];
    uint8_t rain_count;                 /* kind 15: the kind 11 pieces it has dropped (its low three bits pick the next place) */
} MariaObjectOwn;
OBJECT_OWN_FITS(MariaObjectOwn);
OBJECT_OWN_PLACE(MariaObjectOwn, rain_count, 5);

#endif
