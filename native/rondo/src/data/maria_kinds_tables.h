/*
 * maria_kinds_tables.h: the tables of Maria's objects of kinds 15, 16, 22, 11, 18 and 19 (her flying and falling attacks), as
 * typed readers.
 *
 * They are written at build time as typed arrays (data/maria_kinds_data.h, from tools/tablegen/gen_maria_kinds.c) and read by
 * maria_kinds_tables.c; an index past a table's domain ends the run with a message. Each table's comment names the record's
 * symbol (src/rondo/include/ram.h).
 */
#ifndef RONDO_MARIA_KINDS_TABLES_H
#define RONDO_MARIA_KINDS_TABLES_H

#include <stdint.h>

typedef enum MariaKindsTable {
    /* bytes */
    MKT_KIND15_START_PLACES,            /* MariaKind15StartPlaces: kind 15's X low and Y low at its start facing right, a pair by slot less 5 */
    MKT_KIND15_START_PLACES_LEFT,       /* MariaKind15StartPlacesLeft: the same pairs facing left */
    MKT_KIND19_TARGETS_X,               /* MariaKind19TargetsX: the X low byte each kind 19 object aims at, by slot less 5 */
    MKT_KIND19_TARGETS_Y,               /* MariaKind19TargetsY: the Y low byte each kind 19 object aims at and stops past */
    MKT_KIND19_ANIMATIONS,              /* MariaKind19Animations: each kind 19 object's animation at its start */
    MKT_KIND19_WAITS,                   /* MariaKind19Waits: each kind 19 object's wait once it has arrived */
    MKT_BYTE_TABLES,
    /* words (low byte first; an element is two bytes) */
    MKT_KIND15_START_SPEEDS_X = 0x100,  /* MariaKind15StartSpeedsX: kind 15's X speed at its start, by slot less 5 */
    MKT_KIND15_START_SPEEDS_Y,          /* MariaKind15StartSpeedsY: kind 15's Y speed at its start, by slot less 5 */
    MKT_KIND15_RAIN_PLACES,             /* MariaKind15RainPlaces: a kind 11 piece's place from kind 15: X then Y, two words by (count and 7) */
    MKT_WORD_TABLES
} MariaKindsTable;

/* Element `index` of a table of bytes or of words (the enum says which). */
uint8_t maria_kinds_table8(MariaKindsTable table, unsigned index);
uint16_t maria_kinds_table16(MariaKindsTable table, unsigned index);

/* Kind 15's X speed step added each frame of its ride (8.8, signed), by facing (MariaKind15RideSpeedsHi as the whole speed). */
int16_t maria_kind15_ride_speed(unsigned facing);

#endif
