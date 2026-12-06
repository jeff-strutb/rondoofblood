/*
 * gen_maria_d4.c: the tables of Maria's crash and item objects (src/data/maria_d4_data.h), read with the extraction readers
 * (read/data/maria_d4_tables.c). Context: none to load: the tables lie in Maria's overlay (scene 1's first read), which the
 * extraction reader loads itself from the scene's assets. The domains are written in the header.
 */
#include <string.h>

#include "data/maria_d4_tables.h"
#include "tablegen.h"

#define FACINGS 2u                      /* by facing, 0 or 1 */
#define PIECE6_SLOTS 6u                 /* slots 6 to 11 less 6 */
#define ITEM8_SLOTS 8u                  /* slots 5 to 12 less 5 */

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
                                   "_Static_assert(sizeof maria_d4_data.%s / sizeof maria_d4_data.%s[0] == %u, \"%s\");\n", field,
                                   field, count, field);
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

static void i8(const char *field, unsigned count, int8_t (*at)(unsigned i))
{
    tg_i8_array(field, count, at);
    check(field, count);
}

static void i16(const char *field, unsigned count, int16_t (*at)(unsigned i))
{
    tg_i16_array(field, count, at);
    check(field, count);
}

#define T8(name, table) static uint8_t name(unsigned i) { return maria_d4_table8(table, i); }
#define T16(name, table) static uint16_t name(unsigned i) { return maria_d4_table16(table, i); }
/* signed values: the reader's byte or word, reinterpreted */
#define S8(name, table) static int8_t name(unsigned i) { return (int8_t)maria_d4_table8(table, i); }
#define S16(name, table) static int16_t name(unsigned i) { return (int16_t)maria_d4_table16(table, i); }
T8(crash0_piece_frames, MD4_CRASH0_PIECE_FRAMES)
T8(crash1_sounds, MD4_CRASH1_SOUNDS)
T8(item3_angles, MD4_ITEM3_ANGLES)
S8(item3_turns, MD4_ITEM3_TURNS)
S8(kind2_wall_ahead, MD4_KIND2_WALL_AHEAD)
T8(piece_facings, MD4_PIECE_FACINGS)
/* the Y speed: the original's low-byte and high-byte tables (MD4_PIECE_VY_LO, MD4_PIECE_VY_HI) held as one signed 8.8 speed */
static int16_t piece_vy(unsigned i) { return (int16_t)(maria_d4_table8(MD4_PIECE_VY_HI, i) << 8 | maria_d4_table8(MD4_PIECE_VY_LO, i)); }
T8(piece_vx, MD4_PIECE_VX)
T8(item8_timers, MD4_ITEM8_TIMERS)
T8(item8_angles, MD4_ITEM8_ANGLES)
T8(item8_animations, MD4_ITEM8_ANIMATIONS)
S16(piece_speeds_x, MD4_PIECE_SPEEDS_X)
T16(crash1_sides, MD4_CRASH1_SIDES)

/* the places: a Y word then an X word each (the reader's words 2p and 2p+1) */
static void places(void)
{
    tg_print("    .crash0_piece_places = {");
    for (unsigned p = 0; p < 16u; p++)
        tg_print("%s{ .y = 0x%04X, .x = 0x%04X },", p % 2 == 0 ? "\n        " : " ", maria_d4_table16(MD4_CRASH0_PIECE_PLACES, 2u * p),
                 maria_d4_table16(MD4_CRASH0_PIECE_PLACES, 2u * p + 1u));
    tg_print("\n    },\n");
    check("crash0_piece_places", 16);
}

static void emit(void)
{
    checks_len = 0;
    checks[0] = '\0';
    tg_print("\nconst MariaD4Data maria_d4_data = {\n");
    u8("crash0_piece_frames", 4, crash0_piece_frames);                  /* ((slot & 1) ^ wave counter) & 3 */
    u8("crash1_sounds", 2, crash1_sounds);                              /* the X speed's sign bit */
    u8("item3_angles", FACINGS, item3_angles);
    i8("item3_turns", 4, item3_turns);                                  /* facing, and facing plus 2 */
    i8("kind2_wall_ahead", FACINGS, kind2_wall_ahead);
    u8("piece_facings", PIECE6_SLOTS, piece_facings);
    tg_i16_array("piece_vy", PIECE6_SLOTS, piece_vy);                   /* slots 6 to 11 less 6 */
    check("piece_vy", PIECE6_SLOTS);
    u8("piece_vx", PIECE6_SLOTS, piece_vx);
    u8("item8_timers", ITEM8_SLOTS, item8_timers);
    u8("item8_angles", ITEM8_SLOTS, item8_angles);
    u8("item8_animations", ITEM8_SLOTS, item8_animations);
    i16("piece_speeds_x", 4, piece_speeds_x);                           /* slots 5 to 8 less 5 */
    u16("crash1_sides", FACINGS, crash1_sides);
    places();                                                           /* a place is 0 to 15 */
    tg_print("};\n\n%s", checks);
}

TG_UNIT(tg_maria_d4, "maria_d4_data", "data/maria_d4_data.h", load, emit, false);
