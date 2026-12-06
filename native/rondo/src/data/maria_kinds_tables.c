/*
 * maria_kinds_tables.c: the readers of the tables of Maria's kinds 15, 16, 22, 11, 18 and 19 objects (maria_kinds_tables.h), over
 * the tables as the game holds them (maria_kinds_data.h, written by tools/tablegen/gen_maria_kinds.c). An index past a table's
 * domain ends the run with a message.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/maria_kinds_data.h"
#include "data/maria_kinds_tables.h"

typedef struct ByteTable {
    const uint8_t *at;
    unsigned count;
} ByteTable;
typedef struct WordTable {
    const uint16_t *at;
    unsigned count;
} WordTable;

#define B(table, field) [table] = { maria_kinds_data.field, sizeof maria_kinds_data.field / sizeof maria_kinds_data.field[0] }
#define W(table, field) \
    [table - MKT_KIND15_START_SPEEDS_X] = { maria_kinds_data.field, sizeof maria_kinds_data.field / sizeof maria_kinds_data.field[0] }

static const ByteTable byte_tables[MKT_BYTE_TABLES] = {
    B(MKT_KIND15_START_PLACES, kind15_start_places),
    B(MKT_KIND15_START_PLACES_LEFT, kind15_start_places_left),
    B(MKT_KIND19_TARGETS_X, kind19_targets_x),
    B(MKT_KIND19_TARGETS_Y, kind19_targets_y),
    B(MKT_KIND19_ANIMATIONS, kind19_animations),
    B(MKT_KIND19_WAITS, kind19_waits),
};

static const WordTable word_tables[MKT_WORD_TABLES - MKT_KIND15_START_SPEEDS_X] = {
    W(MKT_KIND15_START_SPEEDS_X, kind15_start_speeds_x),
    W(MKT_KIND15_START_SPEEDS_Y, kind15_start_speeds_y),
    W(MKT_KIND15_RAIN_PLACES, kind15_rain_places),
};

static void no_element(unsigned table, unsigned index)
{
    fprintf(stderr, "rondo: Maria's kinds table %u has no element %u\n", table, index);
    exit(1);
}

uint8_t maria_kinds_table8(MariaKindsTable table, unsigned index)
{
    if (index >= byte_tables[table].count)
        no_element(table, index);
    return byte_tables[table].at[index];
}

uint16_t maria_kinds_table16(MariaKindsTable table, unsigned index)
{
    const WordTable *t = &word_tables[table - MKT_KIND15_START_SPEEDS_X];

    if (index >= t->count)
        no_element(table, index);
    return t->at[index];
}

int16_t maria_kind15_ride_speed(unsigned facing)
{
    if (facing >= sizeof maria_kinds_data.kind15_ride_speeds / sizeof maria_kinds_data.kind15_ride_speeds[0]) {
        fprintf(stderr, "rondo: Maria's kind 15 ride speed has no element %u\n", facing);
        exit(1);
    }
    return maria_kinds_data.kind15_ride_speeds[facing];
}
