/*
 * maria_kind_tables.c: the readers of the tables of Maria's objects of kinds 2, 10, 12, 17, 23 and 24 (maria_kind_tables.h), over
 * the tables as the game holds them (maria_kind_data.h, written by tools/tablegen/gen_maria_kind.c). An index past a table's
 * domain is a fault (system/fault.h), and the reader reads the table's first entry.
 */
#include "data/maria_kind_data.h"
#include "data/maria_kind_tables.h"
#include "system/fault.h"

#define COUNT(field) (sizeof maria_kind_data.field / sizeof maria_kind_data.field[0])

/* One reader: `type name(index)` over the field's array, an index past it a fault and the first entry. */
#define TABLE(type, name, field) \
    type name(unsigned index) \
    { \
        return maria_kind_data.field[fault_index(#name, #field, index, COUNT(field))]; \
    }

TABLE(int8_t, maria_kind2_wall_ahead, kind2_wall_ahead)
TABLE(int8_t, maria_kind2_drop_ahead, kind2_drop_ahead)
TABLE(int8_t, maria_kind2_floor_ahead, kind2_floor_ahead)
TABLE(int8_t, maria_kind2_step_ahead, kind2_step_ahead)

TABLE(int16_t, maria_kind23_speed_y, kind23_speeds_y)
TABLE(int16_t, maria_kind23_speed_x, kind23_speeds_x)
TABLE(int16_t, maria_kind24_speed_x, kind24_speeds_x)
TABLE(int16_t, maria_kind24_speed_y, kind24_speeds_y)
