/*
 * maria_kind_tables.c: the readers of the tables of Maria's objects of kinds 2, 10, 12, 17, 23 and 24 (maria_kind_tables.h), over
 * the tables as the game holds them (maria_kind_data.h, written by tools/tablegen/gen_maria_kind.c). An index past a table's
 * domain ends the run with a message.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/maria_kind_data.h"
#include "data/maria_kind_tables.h"

typedef struct Table {
    const uint8_t *at;
    unsigned count;
} Table;

#define T(table, field) [table] = { maria_kind_data.field, sizeof maria_kind_data.field / sizeof maria_kind_data.field[0] }

static const Table tables[MKT_TABLES] = {
    T(MKT_KIND2_WALL_AHEAD, kind2_wall_ahead),
    T(MKT_KIND2_DROP_AHEAD, kind2_drop_ahead),
    T(MKT_KIND2_FLOOR_AHEAD, kind2_floor_ahead),
    T(MKT_KIND2_STEP_AHEAD, kind2_step_ahead),
};

uint8_t maria_kind_table8(MariaKindTable table, unsigned index)
{
    if (index >= tables[table].count) {
        fprintf(stderr, "rondo: Maria's kind table %u has no element %u\n", (unsigned)table, index);
        exit(1);
    }
    return tables[table].at[index];
}

static int16_t speed_at(const char *name, const int16_t *at, unsigned count, unsigned index)
{
    if (index >= count) {
        fprintf(stderr, "rondo: Maria's table %s has no element %u\n", name, index);
        exit(1);
    }
    return at[index];
}

#define SPEED(field) speed_at(#field, maria_kind_data.field, sizeof maria_kind_data.field / sizeof maria_kind_data.field[0], index)

int16_t maria_kind23_speed_y(unsigned index) { return SPEED(kind23_speeds_y); }
int16_t maria_kind23_speed_x(unsigned index) { return SPEED(kind23_speeds_x); }
int16_t maria_kind24_speed_x(unsigned index) { return SPEED(kind24_speeds_x); }
int16_t maria_kind24_speed_y(unsigned index) { return SPEED(kind24_speeds_y); }
