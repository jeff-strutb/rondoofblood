/*
 * gen_maria_kinds.c: the tables of Maria's kinds 15, 16, 22, 11, 18 and 19 objects (src/data/maria_kinds_data.h), read with the
 * extraction readers (read/data/maria_kinds_tables.c). Context: none to load: the tables lie in Maria's overlay (scene 1's first
 * read), which the extraction reader loads itself from the scene's assets. The domains are written in the header.
 */
#include <string.h>

#include "data/maria_kinds_tables.h"
#include "tablegen.h"

#define KIND15_SLOTS 4u                 /* slots 5 to 8 less 5 */
#define KIND15_RAIN_PLACES 8u           /* an X and a Y word at (count & 7) */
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

static void i16(const char *field, unsigned count, int16_t (*at)(unsigned i))
{
    tg_i16_array(field, count, at);
    check(field, count);
}

#define T8(name, table) static uint8_t name(unsigned i) { return maria_kinds_table8(table, i); }
/* signed values: the reader's word, reinterpreted */
#define S16(name, table) static int16_t name(unsigned i) { return (int16_t)maria_kinds_table16(table, i); }
/* the ride's speed step: the original's high-byte table (MKT_KIND15_RIDE_SPEEDS_HI), held as the 8.8 speed it is (the byte, no fraction) */
static int16_t kind15_ride_speeds(unsigned i) { return (int16_t)(maria_kinds_table8(MKT_KIND15_RIDE_SPEEDS_HI, i) << 8); }
T8(kind19_animations, MKT_KIND19_ANIMATIONS)
T8(kind19_waits, MKT_KIND19_WAITS)
S16(kind15_start_speeds_x, MKT_KIND15_START_SPEEDS_X)
S16(kind15_start_speeds_y, MKT_KIND15_START_SPEEDS_Y)

/* the places: an X byte and a Y byte (the reader's pair of bytes 2s and 2s+1, or two tables of the same slot) */
static void places(const char *field, unsigned count, MariaKindsTable table)
{
    tg_print("    .%s = {", field);
    for (unsigned s = 0; s < count; s++)
        tg_print("%s{ .x = 0x%02X, .y = 0x%02X },", s % 2 == 0 ? "\n        " : " ", maria_kinds_table8(table, 2u * s),
                 maria_kinds_table8(table, 2u * s + 1u));
    tg_print("\n    },\n");
    check(field, count);
}

static void targets(void)
{
    tg_print("    .kind19_targets = {");
    for (unsigned s = 0; s < KIND19_SLOTS; s++)
        tg_print("%s{ .x = 0x%02X, .y = 0x%02X },", s % 2 == 0 ? "\n        " : " ", maria_kinds_table8(MKT_KIND19_TARGETS_X, s),
                 maria_kinds_table8(MKT_KIND19_TARGETS_Y, s));
    tg_print("\n    },\n");
    check("kind19_targets", KIND19_SLOTS);
}

/* the rain offsets: an X word then a Y word (signed), at twice the place */
static void rain(void)
{
    tg_print("    .kind15_rain_places = {");
    for (unsigned p = 0; p < KIND15_RAIN_PLACES; p++)
        tg_print("%s{ .x = %d, .y = %d },", p % 2 == 0 ? "\n        " : " ", (int)(int16_t)maria_kinds_table16(MKT_KIND15_RAIN_PLACES, 2u * p),
                 (int)(int16_t)maria_kinds_table16(MKT_KIND15_RAIN_PLACES, 2u * p + 1u));
    tg_print("\n    },\n");
    check("kind15_rain_places", KIND15_RAIN_PLACES);
}

static void emit(void)
{
    checks_len = 0;
    checks[0] = '\0';
    tg_print("\nconst MariaKindsData maria_kinds_data = {\n");
    places("kind15_start_places", KIND15_SLOTS, MKT_KIND15_START_PLACES);
    tg_i16_array("kind15_ride_speeds", 2, kind15_ride_speeds);          /* by facing */
    check("kind15_ride_speeds", 2);
    places("kind15_start_places_left", KIND15_SLOTS, MKT_KIND15_START_PLACES_LEFT);
    targets();
    u8("kind19_animations", KIND19_SLOTS, kind19_animations);
    u8("kind19_waits", KIND19_SLOTS, kind19_waits);
    i16("kind15_start_speeds_x", KIND15_SLOTS, kind15_start_speeds_x);
    i16("kind15_start_speeds_y", KIND15_SLOTS, kind15_start_speeds_y);
    rain();
    tg_print("};\n\n%s", checks);
}

TG_UNIT(tg_maria_kinds, "maria_kinds_data", "data/maria_kinds_data.h", load, emit, false);
