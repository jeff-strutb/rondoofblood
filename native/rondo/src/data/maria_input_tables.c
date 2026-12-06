/*
 * maria_input_tables.c: the readers of Maria's pad, item, animation and turn tables (maria_input_tables.h), over the tables as the
 * game holds them (maria_input_data.h, written by tools/tablegen/gen_maria_input.c). An index past a table's domain ends the run
 * with a message.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/maria_input_data.h"
#include "data/maria_input_tables.h"

typedef struct ByteTable {
    const uint8_t *at;
    unsigned count;
} ByteTable;
typedef struct WordTable {
    const uint16_t *at;
    unsigned count;
} WordTable;

#define B(table, field) [table] = { maria_input_data.field, sizeof maria_input_data.field / sizeof maria_input_data.field[0] }
#define W(table, field) \
    [table - MIT_WALK_SPEEDS] = { maria_input_data.field, sizeof maria_input_data.field / sizeof maria_input_data.field[0] }

static const ByteTable byte_tables[MIT_BYTE_TABLES] = {
    B(MIT_PAD_SEQUENCE, pad_sequence),
    B(MIT_TURN_STATES, turn_states),
    B(MIT_INVINCIBLE_SCRIPTS, invincible_scripts),
    B(MIT_INVINCIBLE_MARKS, invincible_marks),
    B(MIT_ITEM_COSTS, item_costs),
    B(MIT_ITEM_CRASH_LISTS, item_crash_lists),
    B(MIT_ITEM_CRASH_SCRIPTS, item_crash_scripts),
    B(MIT_ITEM_USE_SECOND_COSTS, item_use_second_costs),
    B(MIT_ITEM_USE_COSTS, item_use_costs),
    B(MIT_ITEM_USE_LISTS, item_use_lists),
    B(MIT_ITEM_USE_SCRIPTS, item_use_scripts),
};

static const WordTable word_tables[MIT_WORD_TABLES - MIT_WALK_SPEEDS] = {
    W(MIT_WALK_SPEEDS, walk_speeds),
    W(MIT_AIR_SPEEDS, air_speeds),
    W(MIT_OBJECT_SPEEDS_Y, object_speeds_y),
    W(MIT_OBJECT_SPEEDS_X, object_speeds_x),
};

static void no_element(unsigned table, unsigned index)
{
    fprintf(stderr, "rondo: Maria's input table %u has no element %u\n", table, index);
    exit(1);
}

uint8_t maria_input_table8(MariaInputTable table, unsigned index)
{
    if (index >= byte_tables[table].count)
        no_element(table, index);
    return byte_tables[table].at[index];
}

uint16_t maria_input_table16(MariaInputTable table, unsigned index)
{
    const WordTable *t = &word_tables[table - MIT_WALK_SPEEDS];

    if (index >= t->count)
        no_element(table, index);
    return t->at[index];
}
