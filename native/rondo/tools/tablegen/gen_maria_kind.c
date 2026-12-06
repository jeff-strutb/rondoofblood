/*
 * gen_maria_kind.c: the tables of Maria's objects of kinds 2, 10, 12, 17, 23 and 24 (src/data/maria_kind_data.h), read with the
 * extraction readers (read/data/maria_kind_tables.c). Context: none to load: the tables lie in Maria's overlay (scene 1's first
 * read), which the extraction reader loads itself from the scene's assets. The domains are written in the header.
 */
#include <string.h>

#include "data/maria_kind_tables.h"
#include "tablegen.h"

#define FACINGS 2u                      /* by facing, 0 or 1 */
#define KIND23_PIECES 9u                /* slots 6 to 14 less 6 */
#define KIND24_SLOTS 4u                 /* slots 11 to 14 less 11 (the original: four bytes each, an X word and a Y word) */

static void load(unsigned character, uint8_t fill)
{
    (void)character;
    (void)fill;
}

static char checks[4096];
static size_t checks_len;

static void i8(const char *field, unsigned count, int8_t (*at)(unsigned i))
{
    tg_i8_array(field, count, at);
    checks_len += (size_t)snprintf(checks + checks_len, sizeof checks - checks_len,
                                   "_Static_assert(sizeof maria_kind_data.%s / sizeof maria_kind_data.%s[0] == %u, \"%s\");\n",
                                   field, field, count, field);
    if (checks_len >= sizeof checks)
        tg_fail("the checks do not fit");
}

static void i16(const char *field, unsigned count, int16_t (*at)(unsigned i))
{
    tg_i16_array(field, count, at);
    checks_len += (size_t)snprintf(checks + checks_len, sizeof checks - checks_len,
                                   "_Static_assert(sizeof maria_kind_data.%s / sizeof maria_kind_data.%s[0] == %u, \"%s\");\n",
                                   field, field, count, field);
    if (checks_len >= sizeof checks)
        tg_fail("the checks do not fit");
}

/* How far across kind 2 reads: signed pixels ($0C, -$0C and the like; the original held the byte). */
#define T8(name, table) static int8_t name(unsigned i) { return (int8_t)maria_kind_table8(table, i); }
T8(kind2_wall_ahead, MKT_KIND2_WALL_AHEAD)
T8(kind2_drop_ahead, MKT_KIND2_DROP_AHEAD)
T8(kind2_floor_ahead, MKT_KIND2_FLOOR_AHEAD)
T8(kind2_step_ahead, MKT_KIND2_STEP_AHEAD)
/* The speeds, each held whole (8.8, signed): the original's low-byte and high-byte tables (MKT_KIND23_SPEEDS_*), and its four
   bytes a slot (X low, X high, Y low, Y high; MKT_KIND24_SPEEDS). */
static int16_t kind23_speeds_y(unsigned i) { return (int16_t)(maria_kind_table8(MKT_KIND23_SPEEDS_Y_HI, i) << 8 | maria_kind_table8(MKT_KIND23_SPEEDS_Y_LO, i)); }
static int16_t kind23_speeds_x(unsigned i) { return (int16_t)(maria_kind_table8(MKT_KIND23_SPEEDS_X_HI, i) << 8 | maria_kind_table8(MKT_KIND23_SPEEDS_X_LO, i)); }
static int16_t kind24_speeds_x(unsigned i) { return (int16_t)(maria_kind_table8(MKT_KIND24_SPEEDS, 4 * i + 1) << 8 | maria_kind_table8(MKT_KIND24_SPEEDS, 4 * i)); }
static int16_t kind24_speeds_y(unsigned i) { return (int16_t)(maria_kind_table8(MKT_KIND24_SPEEDS, 4 * i + 3) << 8 | maria_kind_table8(MKT_KIND24_SPEEDS, 4 * i + 2)); }

static void emit(void)
{
    checks_len = 0;
    checks[0] = '\0';
    tg_print("\nconst MariaKindData maria_kind_data = {\n");
    i8("kind2_wall_ahead", FACINGS, kind2_wall_ahead);
    i8("kind2_drop_ahead", FACINGS, kind2_drop_ahead);
    i8("kind2_floor_ahead", FACINGS, kind2_floor_ahead);
    i8("kind2_step_ahead", FACINGS, kind2_step_ahead);
    i16("kind23_speeds_y", KIND23_PIECES, kind23_speeds_y);
    i16("kind23_speeds_x", KIND23_PIECES, kind23_speeds_x);
    i16("kind24_speeds_x", KIND24_SLOTS, kind24_speeds_x);
    i16("kind24_speeds_y", KIND24_SLOTS, kind24_speeds_y);
    tg_print("};\n\n%s", checks);
}

TG_UNIT(tg_maria_kind, "maria_kind_data", "data/maria_kind_data.h", load, emit, false);
