/*
 * maria_kinds_data.h: the tables of Maria's objects of kinds 15, 16, 22, 11, 18 and 19 (her flying and falling attacks) as the game
 * holds them: the schema of gen/maria_kinds_data.c, which tools/tablegen (gen_maria_kinds.c) writes from the disc.
 * data/maria_kinds_tables.c reads them.
 *
 * An array's length is every index the readers' callers (player/maria_objects_kind15.c, maria_objects_kind19.c) can give:
 * - kind 15 by slot less 5: kind 15 is made in slot 5 (the crash's object) and its three followers in slots 6 to 8
 *   (KIND15_FIRST_FOLLOWER, KIND15_FOLLOWERS), so 0 to 3; the places are a pair of bytes a slot: 8 bytes (right, and left);
 * - kind 15's ride speed by facing, 0 or 1 (data/maria_data.h);
 * - kind 15's rain places: two words at twice (count & 7): 16 words;
 * - kind 19 by slot less 5: made in slot 5 and its nine followers (SLOT_FIRST, KIND19_FOLLOWERS), so 0 to 9.
 */
#ifndef RONDO_MARIA_KINDS_DATA_H
#define RONDO_MARIA_KINDS_DATA_H

#include <stdint.h>

#include "data/maria_kinds_tables.h"

#define MARIA_KIND15_SLOTS 4
#define MARIA_KIND15_PLACE_BYTES 8
#define MARIA_KIND15_RAIN_WORDS 16
#define MARIA_KIND19_SLOTS 10

typedef struct MariaKindsData {
    uint8_t kind15_start_places[MARIA_KIND15_PLACE_BYTES];
    int16_t kind15_ride_speeds[2];                          /* the speed added each frame of the ride (8.8), by facing */
    uint8_t kind15_start_places_left[MARIA_KIND15_PLACE_BYTES];
    uint8_t kind19_targets_x[MARIA_KIND19_SLOTS];
    uint8_t kind19_targets_y[MARIA_KIND19_SLOTS];
    uint8_t kind19_animations[MARIA_KIND19_SLOTS];
    uint8_t kind19_waits[MARIA_KIND19_SLOTS];
    uint16_t kind15_start_speeds_x[MARIA_KIND15_SLOTS];
    uint16_t kind15_start_speeds_y[MARIA_KIND15_SLOTS];
    uint16_t kind15_rain_places[MARIA_KIND15_RAIN_WORDS];
} MariaKindsData;

extern const MariaKindsData maria_kinds_data;

#endif
