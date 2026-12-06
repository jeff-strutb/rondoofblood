/*
 * gen_maria_kinds.c: the tables of Maria's kinds 15, 16, 22, 11, 18 and 19 objects (src/data/maria_kinds_data.h), read with the
 * extraction readers (read/data/maria_kinds_tables.c). Context: none to load: the tables lie in Maria's overlay (scene 1's first
 * read), which the extraction reader loads itself from the scene's assets. The domains are written in the header.
 */
#include <string.h>

#include "data/maria_kinds_tables.h"
#include "tablegen.h"

#define KIND15_SLOTS 4u                 /* slots 5 to 8 less 5 */
#define KIND15_PLACE_BYTES 8u           /* a pair of bytes a slot */
#define KIND15_RAIN_WORDS 16u           /* two words at twice (count & 7) */
#define KIND19_SLOTS 10u                /* slots 5 to 14 less 5 */

static void load(unsigned character, uint8_t fill)
{
    (void)character;
    (void)fill;
}

static char checks[4096];
static size_t checks_len;

static void check(const char *field, unsigned count)
{
    checks_len += (size_t)snprintf(checks + checks_len, sizeof checks - checks_len,
                                   "_Static_assert(sizeof maria_kinds_data.%s / sizeof maria_kinds_data.%s[0] == %u, \"%s\");\n",
                                   field, field, count, field);
    if (checks_len >= sizeof checks)
        tg_fail("the checks do not fit");
}

static void u8(const char *field, unsigned count, uint8_t (*at)(unsigned i))
{
    tg_u8_array(field, count, at);
    check(field, count);
}

static void u16(const char *field, unsigned count, uint16_t (*at)(unsigned i))
{
    tg_u16_array(field, count, at);
    check(field, count);
}

#define T8(name, table) static uint8_t name(unsigned i) { return maria_kinds_table8(table, i); }
#define T16(name, table) static uint16_t name(unsigned i) { return maria_kinds_table16(table, i); }
T8(kind15_start_places, MKT_KIND15_START_PLACES)
/* the ride's speed step: the original's high-byte table (MKT_KIND15_RIDE_SPEEDS_HI), held as the 8.8 speed it is (the byte, no fraction) */
static int16_t kind15_ride_speeds(unsigned i) { return (int16_t)(maria_kinds_table8(MKT_KIND15_RIDE_SPEEDS_HI, i) << 8); }
T8(kind15_start_places_left, MKT_KIND15_START_PLACES_LEFT)
T8(kind19_targets_x, MKT_KIND19_TARGETS_X)
T8(kind19_targets_y, MKT_KIND19_TARGETS_Y)
T8(kind19_animations, MKT_KIND19_ANIMATIONS)
T8(kind19_waits, MKT_KIND19_WAITS)
T16(kind15_start_speeds_x, MKT_KIND15_START_SPEEDS_X)
T16(kind15_start_speeds_y, MKT_KIND15_START_SPEEDS_Y)
T16(kind15_rain_places, MKT_KIND15_RAIN_PLACES)

static void emit(void)
{
    checks_len = 0;
    checks[0] = '\0';
    tg_print("\nconst MariaKindsData maria_kinds_data = {\n");
    u8("kind15_start_places", KIND15_PLACE_BYTES, kind15_start_places);
    tg_i16_array("kind15_ride_speeds", 2, kind15_ride_speeds);          /* by facing */
    check("kind15_ride_speeds", 2);
    u8("kind15_start_places_left", KIND15_PLACE_BYTES, kind15_start_places_left);
    u8("kind19_targets_x", KIND19_SLOTS, kind19_targets_x);
    u8("kind19_targets_y", KIND19_SLOTS, kind19_targets_y);
    u8("kind19_animations", KIND19_SLOTS, kind19_animations);
    u8("kind19_waits", KIND19_SLOTS, kind19_waits);
    u16("kind15_start_speeds_x", KIND15_SLOTS, kind15_start_speeds_x);
    u16("kind15_start_speeds_y", KIND15_SLOTS, kind15_start_speeds_y);
    u16("kind15_rain_places", KIND15_RAIN_WORDS, kind15_rain_places);
    tg_print("};\n\n%s", checks);
}

TG_UNIT(tg_maria_kinds, "maria_kinds_data", "data/maria_kinds_data.h", load, emit, false);
