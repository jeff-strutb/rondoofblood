/*
 * maria_kinds_tables.h: the tables of Maria's objects of kinds 15, 16, 22, 11, 18 and 19 (her flying and falling attacks), as
 * typed readers.
 *
 * They are written at build time as typed arrays (data/maria_kinds_data.h, from tools/tablegen/gen_maria_kinds.c) and read by
 * maria_kinds_tables.c; an index past a table's domain is a fault (system/fault.h). Each table's comment names the record's
 * symbol (src/rondo/include/ram.h).
 */
#ifndef RONDO_MARIA_KINDS_TABLES_H
#define RONDO_MARIA_KINDS_TABLES_H

#include <stdint.h>

/* A place by its two bytes: the pixels across and down within the screen (an X low byte and a Y low byte). */
typedef struct MariaKindsPlace {
    uint8_t x;
    uint8_t y;
} MariaKindsPlace;

/* A place's offset in pixels (signed), added to another place. */
typedef struct MariaKindsOffset {
    int16_t x;
    int16_t y;
} MariaKindsOffset;

/* Each table by what it holds (symbols of src/rondo/include/ram.h); an index past a table's domain is a fault (system/fault.h) naming the table
   (data/maria_kinds_data.h gives the domains). */
MariaKindsPlace maria_kind15_start_place(unsigned left, unsigned index);   /* MariaKind15StartPlaces / MariaKind15StartPlacesLeft: kind 15's place at its start (facing right, or left when `left`), by slot less 5 */
int16_t maria_kind15_start_speed_x(unsigned index);     /* MariaKind15StartSpeedsX: kind 15's X speed at its start (8.8, signed), by slot less 5 */
int16_t maria_kind15_start_speed_y(unsigned index);     /* MariaKind15StartSpeedsY: kind 15's Y speed at its start (8.8, signed), by slot less 5 */
MariaKindsOffset maria_kind15_rain_place(unsigned count);   /* MariaKind15RainPlaces: a kind 11 piece's offset from kind 15, by (count and 7) */
MariaKindsPlace maria_kind19_target(unsigned index);    /* MariaKind19TargetsX and Y: the place each kind 19 object aims at (Y: and stops past), by slot less 5 */
uint8_t maria_kind19_animation(unsigned index);         /* MariaKind19Animations: each kind 19 object's animation at its start */
uint8_t maria_kind19_wait(unsigned index);              /* MariaKind19Waits: each kind 19 object's wait once it has arrived */

/* Kind 15's X speed step added each frame of its ride (8.8, signed), by facing (MariaKind15RideSpeedsHi as the whole speed). */
int16_t maria_kind15_ride_speed(unsigned facing);

#endif
