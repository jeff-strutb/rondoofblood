/*
 * maria_input_tables.c: the readers of Maria's pad, item, animation and turn tables (maria_input_tables.h), over the tables as the
 * game holds them (maria_input_data.h, written by tools/tablegen/gen_maria_input.c). An index past a table's domain ends the run
 * with the table's name.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/maria_input_data.h"
#include "data/maria_input_tables.h"

static void no_element(const char *table, unsigned index)
{
    fprintf(stderr, "rondo: Maria's input table %s has no element %u\n", table, index);
    exit(1);
}

#define TABLE(type, name, field) \
    type name(unsigned index) \
    { \
        if (index >= sizeof maria_input_data.field / sizeof maria_input_data.field[0]) \
            no_element(#field, index); \
        return maria_input_data.field[index]; \
    }

TABLE(uint8_t, maria_pad_sequence_direction, pad_sequence)
TABLE(uint8_t, maria_turn_state_ready, turn_states)
TABLE(uint8_t, maria_invincible_script, invincible_scripts)
TABLE(uint8_t, maria_invincible_mark, invincible_marks)
TABLE(uint8_t, maria_item_cost, item_costs)
TABLE(uint8_t, maria_item_crash_list, item_crash_lists)
TABLE(uint8_t, maria_item_crash_script, item_crash_scripts)
TABLE(uint8_t, maria_item_second_cost, item_use_second_costs)
TABLE(uint8_t, maria_item_use_list, item_use_lists)
TABLE(uint8_t, maria_item_use_script, item_use_scripts)
TABLE(int16_t, maria_turn_walk_speed, walk_speeds)
TABLE(int16_t, maria_air_speed, air_speeds)
TABLE(int16_t, maria_object_speed_y, object_speeds_y)
TABLE(int16_t, maria_object_speed_x, object_speeds_x)
