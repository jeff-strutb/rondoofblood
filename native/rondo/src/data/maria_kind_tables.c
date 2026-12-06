/*
 * maria_kind_tables.c: the readers of the tables of Maria's objects of kinds 2, 10, 12, 17, 23 and 24 (maria_kind_tables.h), over
 * the tables as the game holds them (maria_kind_data.h, written by tools/tablegen/gen_maria_kind.c). An index past a table's
 * domain ends the run with a message.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/maria_kind_data.h"
#include "data/maria_kind_tables.h"

static int8_t ahead_at(const char *name, const int8_t *at, unsigned count, unsigned index)
{
    if (index >= count) {
        fprintf(stderr, "rondo: Maria's table %s has no element %u\n", name, index);
        exit(1);
    }
    return at[index];
}

#define AHEAD(field) ahead_at(#field, maria_kind_data.field, sizeof maria_kind_data.field / sizeof maria_kind_data.field[0], facing)

int8_t maria_kind2_wall_ahead(unsigned facing) { return AHEAD(kind2_wall_ahead); }
int8_t maria_kind2_drop_ahead(unsigned facing) { return AHEAD(kind2_drop_ahead); }
int8_t maria_kind2_floor_ahead(unsigned facing) { return AHEAD(kind2_floor_ahead); }
int8_t maria_kind2_step_ahead(unsigned facing) { return AHEAD(kind2_step_ahead); }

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
