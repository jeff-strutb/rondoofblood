/*
 * maria_kinds_tables.c: the readers of the tables of Maria's kinds 15, 16, 22, 11, 18 and 19 objects (maria_kinds_tables.h), over
 * the tables as the game holds them (maria_kinds_data.h, written by tools/tablegen/gen_maria_kinds.c). An index past a table's
 * domain is a fault (system/fault.h), and the reader reads the table's first entry.
 */
#include "data/maria_kinds_data.h"
#include "data/maria_kinds_tables.h"
#include "system/fault.h"

#define TABLE(type, name, field) \
    type name(unsigned index) \
    { \
        return maria_kinds_data.field[fault_index(#name, #field, index, sizeof maria_kinds_data.field / sizeof maria_kinds_data.field[0])]; \
    }

TABLE(int16_t, maria_kind15_start_speed_x, kind15_start_speeds_x)
TABLE(int16_t, maria_kind15_start_speed_y, kind15_start_speeds_y)
TABLE(MariaKindsOffset, maria_kind15_rain_place, kind15_rain_places)
TABLE(MariaKindsPlace, maria_kind19_target, kind19_targets)
TABLE(uint8_t, maria_kind19_animation, kind19_animations)
TABLE(uint8_t, maria_kind19_wait, kind19_waits)

MariaKindsPlace maria_kind15_start_place(unsigned left, unsigned index)
{
    if (left != 0) {
        index = fault_index("maria_kind15_start_place", "kind15_start_places_left", index,
                            sizeof maria_kinds_data.kind15_start_places_left / sizeof maria_kinds_data.kind15_start_places_left[0]);
        return maria_kinds_data.kind15_start_places_left[index];
    }
    index = fault_index("maria_kind15_start_place", "kind15_start_places", index,
                        sizeof maria_kinds_data.kind15_start_places / sizeof maria_kinds_data.kind15_start_places[0]);
    return maria_kinds_data.kind15_start_places[index];
}

int16_t maria_kind15_ride_speed(unsigned facing)
{
    facing = fault_index("maria_kind15_ride_speed", "kind15_ride_speeds", facing,
                         sizeof maria_kinds_data.kind15_ride_speeds / sizeof maria_kinds_data.kind15_ride_speeds[0]);
    return maria_kinds_data.kind15_ride_speeds[facing];
}
