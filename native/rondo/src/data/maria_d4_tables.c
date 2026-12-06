/*
 * maria_d4_tables.c: the readers of the tables of Maria's crash and item objects (maria_d4_tables.h), over the tables as the game
 * holds them (maria_d4_data.h, written by tools/tablegen/gen_maria_d4.c). An index past a table's domain ends the run with a
 * message.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/maria_d4_data.h"
#include "data/maria_d4_tables.h"

typedef struct ByteTable {
    const uint8_t *at;
    unsigned count;
} ByteTable;
typedef struct WordTable {
    const uint16_t *at;
    unsigned count;
} WordTable;

#define B(table, field) [table] = { maria_d4_data.field, sizeof maria_d4_data.field / sizeof maria_d4_data.field[0] }
#define W(table, field) \
    [table - MD4_PIECE_SPEEDS_X] = { maria_d4_data.field, sizeof maria_d4_data.field / sizeof maria_d4_data.field[0] }

static const ByteTable byte_tables[MD4_BYTE_TABLES] = {
    B(MD4_CRASH0_PIECE_FRAMES, crash0_piece_frames),
    B(MD4_CRASH1_SOUNDS, crash1_sounds),
    B(MD4_ITEM3_ANGLES, item3_angles),
    B(MD4_ITEM3_TURNS, item3_turns),
    B(MD4_KIND2_WALL_AHEAD, kind2_wall_ahead),
    B(MD4_PIECE_FACINGS, piece_facings),
    B(MD4_PIECE_VX, piece_vx),
    B(MD4_ITEM8_TIMERS, item8_timers),
    B(MD4_ITEM8_ANGLES, item8_angles),
    B(MD4_ITEM8_ANIMATIONS, item8_animations),
};

static const WordTable word_tables[MD4_WORD_TABLES - MD4_PIECE_SPEEDS_X] = {
    W(MD4_PIECE_SPEEDS_X, piece_speeds_x),
    W(MD4_CRASH1_SIDES, crash1_sides),
    W(MD4_CRASH0_PIECE_PLACES, crash0_piece_places),
};

static void no_element(unsigned table, unsigned index)
{
    fprintf(stderr, "rondo: Maria's crash and item table %u has no element %u\n", table, index);
    exit(1);
}

uint8_t maria_d4_table8(MariaD4Table table, unsigned index)
{
    if (index >= byte_tables[table].count)
        no_element(table, index);
    return byte_tables[table].at[index];
}

uint16_t maria_d4_table16(MariaD4Table table, unsigned index)
{
    const WordTable *t = &word_tables[table - MD4_PIECE_SPEEDS_X];

    if (index >= t->count)
        no_element(table, index);
    return t->at[index];
}

int16_t maria_d4_piece_vy(unsigned index)
{
    if (index >= sizeof maria_d4_data.piece_vy / sizeof maria_d4_data.piece_vy[0])
        no_element(MD4_PIECE_FACINGS, index);
    return maria_d4_data.piece_vy[index];
}
