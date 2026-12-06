/*
 * gen_maria_input.c: the tables of Maria's overlay that her pad, item, animation and turn routines read
 * (src/data/maria_input_data.h), read with the extraction readers (read/data/maria_input_tables.c). Context: none to load: the
 * tables lie in Maria's overlay (scene 1's first read), which the extraction reader loads itself from the scene's assets. The
 * domains are written in the header.
 */
#include <string.h>

#include "data/maria_d4_tables.h"
#include "data/maria_input_tables.h"
#include "tablegen.h"

#define STATES 18u                      /* her state, 0 to 17 */
#define ITEMS 9u                        /* the item in hand, 0 to 8 */
#define MARKS 6u                        /* INVINCIBLE_MARKS (player/maria_twins.c) */
#define SEQUENCE_BYTES 8u
#define SPEEDS_Y 17u
#define SPEEDS_X 16u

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
                                   "_Static_assert(sizeof maria_input_data.%s / sizeof maria_input_data.%s[0] == %u, \"%s\");\n",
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

#define T8(name, table) static uint8_t name(unsigned i) { return maria_input_table8(table, i); }
/* The item costs are held as the numbers the original's packed decimal bytes stand for (hearts are a native number). The byte $FF
   (a cost no hearts reach: item 0's, and the second-use cost of items 3, 4, 6, 7 and 8) is decimal_number's 165, above any hearts 0 to 99. */
static uint8_t decimal_cost(uint8_t bcd)
{
    return (uint8_t)((bcd >> 4) * 10u + (bcd & 0x0Fu));
}
#define C8(name, table) static uint8_t name(unsigned i) { return decimal_cost(maria_input_table8(table, i)); }
#define T16(name, table) static uint16_t name(unsigned i) { return maria_input_table16(table, i); }
T8(pad_sequence, MIT_PAD_SEQUENCE)
T8(turn_states, MIT_TURN_STATES)
T8(invincible_scripts, MIT_INVINCIBLE_SCRIPTS)
T8(invincible_marks, MIT_INVINCIBLE_MARKS)
C8(item_costs, MIT_ITEM_COSTS)
T8(item_crash_lists, MIT_ITEM_CRASH_LISTS)
T8(item_crash_scripts, MIT_ITEM_CRASH_SCRIPTS)
C8(item_use_second_costs, MIT_ITEM_USE_SECOND_COSTS)
C8(item_use_costs, MIT_ITEM_USE_COSTS)
T8(item_use_lists, MIT_ITEM_USE_LISTS)
T8(item_use_scripts, MIT_ITEM_USE_SCRIPTS)
T16(walk_speeds, MIT_WALK_SPEEDS)
T16(air_speeds, MIT_AIR_SPEEDS)
T16(object_speeds_y, MIT_OBJECT_SPEEDS_Y)
T16(object_speeds_x, MIT_OBJECT_SPEEDS_X)

/* The pad sequence (maria_input.c maria_pad_sequence): step s, facing f reads byte 2s+f; the step goes on from s only when the pad's
   direction (held & $F0, nonzero) equals that byte, so a byte that is zero or has a low nibble can never be matched and the step
   stays there. For each facing the step reaches the first s whose byte no direction equals, and reads it there. */
static unsigned sequence_bytes(void)
{
    unsigned most = 0;

    for (unsigned facing = 0; facing < 2u; facing++) {
        unsigned step = 0;

        while (maria_input_table8(MIT_PAD_SEQUENCE, 2u * step + facing) != 0 &&
               (maria_input_table8(MIT_PAD_SEQUENCE, 2u * step + facing) & 0x0Fu) == 0) {
            if (++step > 127u)
                tg_fail("the pad sequence has no end within 127 steps");
        }
        if (2u * step + facing + 1u > most)
            most = 2u * step + facing + 1u;
    }
    return most;
}

/* The entries of the objects' speed tables the callers pass (all constants of player/maria_*.c unless said):
   Y: K13_RISE_SPEED 8, K13_HOVER_SPEED 9, PIECE_SPEED_Y $0B, K13_LEAVE_SPEED $0A (maria_crashes.c); I6_SPEED_Y 7, I6_LAND_SPEED_Y
   $0E, entry 0 of kind 9's even pieces (maria_items.c); K23_SPEED_Y_THROWN $10 (maria_kind23.c); SPEED_Y_TURN 3, _LEAP 3, _DROP 3,
   _RAISED $0E, _FALL 0 (maria_kind2.c); KIND19_FALL_ENTRY $0F (maria_objects_kind19.c); KIND16_ENTRY_VY $0D (maria_objects_kind15.c);
   SEQ_SPEED_Y_FLY 3 (maria_kind10.c); ATTACK_VY_ENTRY 1, TURN_VY_ENTRY 2, ITEM5_VY_ENTRY 5 (maria_objects_attack.c).
   X: PIECE_SPEED_X 4, K14_SPEED_X 8 (maria_crashes.c); I6_SPEED_X 9, I8_SPEED_X $0F (maria_items.c), and the six bytes of item 6's
   pieces' table (MariaPieceVx); K23_SPEED_X_THROWN 0; SPEED_X_TURN 2, _LEAP $0A, _STEP 6, _WALK 1, _DROP 7 (maria_kind2.c);
   KIND16_ENTRY_VX $0E (maria_objects_kind15.c); SEQ_SPEED_X_START 3, SEQ_SPEED_X_FLY 5 (maria_kind10.c); ATTACK_VX_ENTRY 0,
   ITEM5_VX_ENTRY 4 (maria_objects_attack.c). */
static unsigned speeds_y_count(void)
{
    static const uint8_t entries[] = { 8, 9, 0x0B, 0x0A, 7, 0x0E, 0, 0x10, 3, 0x0F, 0x0D, 1, 2, 5 };
    unsigned most = 0;

    for (unsigned i = 0; i < sizeof entries; i++)
        if (entries[i] > most)
            most = entries[i];
    return most + 1u;
}

static unsigned speeds_x_count(void)
{
    static const uint8_t entries[] = { 4, 8, 9, 0x0F, 0, 2, 0x0A, 6, 1, 7, 0x0E, 3, 5 };
    unsigned most = 0;

    for (unsigned i = 0; i < sizeof entries; i++)
        if (entries[i] > most)
            most = entries[i];
    for (unsigned i = 0; i < 6u; i++)
        if (maria_d4_table8(MD4_PIECE_VX, i) > most)
            most = maria_d4_table8(MD4_PIECE_VX, i);
    return most + 1u;
}

static void emit(void)
{
    if (sequence_bytes() != SEQUENCE_BYTES)
        tg_fail("the pad sequence reads %u bytes, not the header's %u", sequence_bytes(), SEQUENCE_BYTES);
    if (speeds_y_count() != SPEEDS_Y)
        tg_fail("the objects' Y speeds reach %u entries, not the header's %u", speeds_y_count(), SPEEDS_Y);
    if (speeds_x_count() != SPEEDS_X)
        tg_fail("the objects' X speeds reach %u entries, not the header's %u", speeds_x_count(), SPEEDS_X);
    checks_len = 0;
    checks[0] = '\0';
    tg_print("\nconst MariaInputData maria_input_data = {\n");
    u8("pad_sequence", SEQUENCE_BYTES, pad_sequence);
    u8("turn_states", STATES, turn_states);
    u8("invincible_scripts", MARKS, invincible_scripts);
    u8("invincible_marks", MARKS, invincible_marks);
    u8("item_costs", ITEMS, item_costs);
    u8("item_crash_lists", ITEMS, item_crash_lists);
    u8("item_crash_scripts", ITEMS, item_crash_scripts);
    u8("item_use_second_costs", ITEMS, item_use_second_costs);
    u8("item_use_costs", ITEMS, item_use_costs);
    u8("item_use_lists", ITEMS, item_use_lists);
    u8("item_use_scripts", ITEMS, item_use_scripts);
    u16("walk_speeds", 2, walk_speeds);
    u16("air_speeds", 2, air_speeds);
    u16("object_speeds_y", SPEEDS_Y, object_speeds_y);
    u16("object_speeds_x", SPEEDS_X, object_speeds_x);
    tg_print("};\n\n%s", checks);
}

TG_UNIT(tg_maria_input, "maria_input_data", "data/maria_input_data.h", load, emit, false);
