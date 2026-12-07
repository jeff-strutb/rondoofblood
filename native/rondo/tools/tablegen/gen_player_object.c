/*
 * gen_player_object.c: the tables of the objects Richter owns (src/data/player_object_data.h), read with the extraction readers
 * (read/data/player_object_tables.c, over read/data/player_tables.c).
 *
 * Context: none of the banks. The old readers load the player overlay themselves, from the assets: the first read of scene 0's
 * script, whatever character plays and whatever the banks hold. So load() loads nothing and the unit's text cannot differ by
 * character or by fill.
 *
 * Every array's length is the domain of its readers' callers (src/player/player_*.c), the reason beside each in
 * player_object_data.h. Where a length depends on the values of other tables the unit works it out from them and stops if it is
 * not the length the header gives.
 */
#include "data/player_object_tables.h"
#include "data/player_tables.h"
#include "tablegen.h"

static void load(unsigned character, uint8_t fill)
{
    (void)character;
    (void)fill;
}

/* unsigned bytes: states, frames, animations, angles, delays, attributes, sound ids, screens */
#define U8_TABLES(X) \
    X(kind3_edge_screens, POT_KIND3_EDGE_SCREENS, 2) \
    X(kind3_animations, POT_KIND3_ANIMATIONS, 16) \
    X(kind7_frames, POT_KIND7_FRAMES, 13) \
    X(kind11_wobble_steps, POT_KIND11_WOBBLE_STEPS, WOBBLE_STEPS) \
    X(kind11_angles, POT_KIND11_ANGLES, 16) \
    X(kind6_angles, POT_KIND6_ANGLES, 16) \
    X(kind8_delays, POT_KIND8_DELAYS, 16) \
    X(kind15_frames, POT_KIND15_FRAMES, 4) \
    X(kind17_attributes, POT_KIND17_ATTRIBUTES, 2) \
    X(kind18_sounds, POT_KIND18_SOUNDS, 2) \
    X(kind20_angles, POT_KIND20_ANGLES, 16)

/* signed bytes: the high byte of a speed, an angle's step (two's complement in the original's byte) */
#define I8_TABLES(X) \
    X(kind3_top_speeds, POT_KIND3_TOP_SPEEDS, 2) \
    X(kind11_wobble, POT_KIND11_WOBBLE, WOBBLES)

/* signed 16-bit: speeds (8.8) and offsets, the original's words */
#define I16_TABLES(X) \
    X(kind3_eases, POT_KIND3_EASES, 2) \
    X(kind5_speeds_y, POT_KIND5_SPEEDS_Y, 9) \
    X(bounce_speeds_x, POT_BOUNCE_SPEEDS_X, 2) \
    X(kind4_wall_reach, POT_KIND4_WALL_REACH, 2) \
    X(kind12_across, POT_KIND12_ACROSS, 2) \
    X(kind12_drops, POT_KIND12_DROPS, 11) \
    X(kind13_reach_a, POT_KIND13_REACH_A, 2) \
    X(kind13_reach_b, POT_KIND13_REACH_B, 2) \
    X(kind19_pulls, POT_KIND19_PULLS, 2)

#define WOBBLES 8u                      /* PLAYER_KIND11_WOBBLES: facing (0, 1) plus a wobble step, the steps table's largest value (6) plus 2, checked */
#define WOBBLE_STEPS 16u                /* PLAYER_KIND11_WOBBLE_STEPS: the speed's high byte 0 to 15 */
#define COMPANION_BYTES 16u             /* the pairs at ((slot less 1) << 1) plus the by-state table's offset: its largest plus 2 */
#define PIECE_BYTES 5u                  /* kind $0D's piece: Y word, X word, hitbox byte */
#define KIND13_LISTS 7u                 /* PLAYER_KIND13_LISTS: frame less $6E, 0 to 6 (kind13_frames fails on any other frame the blade shows) */

#define KIND6_TIMERS 12u                /* PLAYER_KIND6_TIMERS: two bytes by slot less 4, slots 4 to 15 */
#define COMPANION_PLACES 8u             /* the 16 bytes as eight (across, down) pairs */

#define DEFINE_U8(field, pt, count) static uint8_t u8_##field(unsigned i) { return player_object_table8(pt, i); }
#define DEFINE_I8(field, pt, count) static int8_t i8_##field(unsigned i) { return (int8_t)player_object_table8(pt, i); }
#define DEFINE_I16(field, pt, count) static int16_t i16_##field(unsigned i) { return (int16_t)player_object_table16(pt, i); }
U8_TABLES(DEFINE_U8)
I8_TABLES(DEFINE_I8)
I16_TABLES(DEFINE_I16)

/* The by-state table's place: the original's byte offset into the pairs (0, 4, 8, $0C), held as the pair's number */
static uint8_t u8_companion_place_by_state(unsigned i)
{
    unsigned offset = player_object_table8(POT_COMPANION_PLACE_BY_STATE, i);

    if (offset % 2u != 0)
        tg_fail("a companion place offset %u is not at a pair", offset);
    return (uint8_t)(offset / 2u);
}

/* Values the original held as byte pairs, each held whole here: the original's tables are read through the extraction readers
   (POT_KIND3_DEFLECT_SPEEDS, POT_KIND6_PLACES, POT_KIND14_DROPS). */
#define KIND6_PLACES 12u                /* PLAYER_KIND6_PLACES: the place slot less 4, slots 4 to 15: four bytes (X low, X high, Y low, Y high) */
#define KIND14_PLACES 16u               /* the drop's place 0 to 15 (RAIN_PLACE is kept to $0F): four bytes (Y low, Y high, X low, X high) */
/* kind 3's X speed after a deflection: the one table byte written to both bytes of the speed */
static int16_t word_kind3_deflect_speeds(unsigned i)
{
    unsigned b = player_object_table8(POT_KIND3_DEFLECT_SPEEDS, i);

    return (int16_t)(b << 8 | b);
}
static uint16_t word_kind6_places_x(unsigned i)
{
    return (uint16_t)(player_object_table8(POT_KIND6_PLACES, 4 * i) | player_object_table8(POT_KIND6_PLACES, 4 * i + 1) << 8);
}
static uint16_t word_kind6_places_y(unsigned i)
{
    return (uint16_t)(player_object_table8(POT_KIND6_PLACES, 4 * i + 2) | player_object_table8(POT_KIND6_PLACES, 4 * i + 3) << 8);
}
static uint16_t word_kind14_drops_y(unsigned i)
{
    return (uint16_t)(player_object_table8(POT_KIND14_DROPS, 4 * i) | player_object_table8(POT_KIND14_DROPS, 4 * i + 1) << 8);
}
static uint16_t word_kind14_drops_x(unsigned i)
{
    return (uint16_t)(player_object_table8(POT_KIND14_DROPS, 4 * i + 2) | player_object_table8(POT_KIND14_DROPS, 4 * i + 3) << 8);
}

/* ---- the animations the objects start ---- */
#define ANIMATIONS_MAX 256u             /* an animation number is a byte (ANIMATION(o)) */
static bool started[ANIMATIONS_MAX];

#define start(animation) started[(uint8_t)(animation)] = true

/* The animation numbers the objects' code starts (player_object_animation_set, player_object_start_animation, ANIMATION(o) = ...
   in src/player/player_whip.c, player_objects.c, player_death.c, player_items_objects.c and player_crashes.c: nothing else
   starts one). Constants first, then the tables' values. */
static void started_animations(void)
{
    /* player_objects.c: COMPANION_ANIMATION $11, COMPANION_ANIMATION_CRASH $1B; player_whip.c: SPARK_ANIMATION $1A;
       player_death.c: PIECE_ANIMATION $14 */
    static const uint8_t companions[] = { 0x11, 0x1B, 0x1A, 0x14 };
    /* player_crashes.c: KIND6_ANIMATION $16, _SPUN $0E, _END $0F, _FADE $10; KIND8_TAIL_ANIMATION 6, _LEAD $19; KIND11_ANIMATION 8;
       KIND13_ANIMATION_GROW $17, KIND13_ANIMATION $15; KIND18_ANIMATION $18 */
    static const uint8_t crashes[] = { 0x16, 0x0E, 0x0F, 0x10, 0x06, 0x19, 0x08, 0x17, 0x15, 0x18 };
    /* player_items_objects.c: KIND2_ANIMATION 7, _FLYING 8, _DEFLECTED $1C; KIND3_ANIMATION 9, KIND3_BACK_ANIMATION $0A;
       KIND9_ANIMATION $0C; KIND5_ANIMATION 6, KIND5_DEFLECT_ANIMATION $0D; KIND4_ANIMATION_RUN $12, _SPLASH $13 */
    static const uint8_t items[] = { 0x07, 0x08, 0x1C, 0x09, 0x0A, 0x0C, 0x06, 0x0D, 0x12, 0x13 };

    for (unsigned i = 0; i < sizeof companions; i++)
        start(companions[i]);
    for (unsigned i = 0; i < sizeof crashes; i++)
        start(crashes[i]);
    for (unsigned i = 0; i < sizeof items; i++)
        start(items[i]);
    /* the tables: kind 3's animation by its count's high nibble (player_items_objects.c kind3_count), and the whip's by his state
       ($FF: none, the whip is emptied; player_whip.c) */
    for (unsigned i = 0; i < 16u; i++)
        start(player_object_table8(POT_KIND3_ANIMATIONS, i));
    for (unsigned state = 0; state < 13u; state++)
        if (player_table8(PT_WHIP_ANIMATIONS, state) != 0xFFu)
            start(player_table8(PT_WHIP_ANIMATIONS, state));
}

/* A list as the walk reads it (player_object_util.c read_entry): steps of (hold, frame) to and with the first whose hold is $FF
   (stops) or $FE (starts over). The step's index is a byte (ANIMATION_AT), so up to 256 steps. */
static unsigned list_steps(const uint8_t *bytes)
{
    for (unsigned n = 0; n < ANIMATIONS_MAX; n++)
        if (bytes[2u * n] >= 0xFEu)
            return n + 1u;
    tg_fail("an object animation list has no end mark within %u steps", ANIMATIONS_MAX);
    return 0;
}

/* The steps of a list the walk can read: the original pointed at the list and read its step at twice the step, in a byte
   (RichterAnimationPoint, RichterObjectAnimationList: OBJ_ANIMATION_AT doubled into Y), so 128 steps from the list's start,
   whatever its end mark says. A step carried over from a longer list (an animation changed without its step set back, as the
   attack's parallel lists are) reads on past the end mark, as the original did; these are the bytes it read there. */
#define ANIMATION_STEPS 128u
#define PLAYER_OVERLAY_BYTES (8u * 2048u)       /* read/data/player_tables.c: the player overlay's image, one read */

static void window_check(const uint8_t *bytes, unsigned animation)
{
    unsigned base;
    const uint8_t *image = player_overlay_image(&base);

    (void)base;
    if (bytes < image || (size_t)(bytes - image) + 2u * ANIMATION_STEPS > PLAYER_OVERLAY_BYTES)
        tg_fail("%s list %u's 128 steps run past the player overlay", "an object animation", animation);
}

static void lists(void)
{
    for (unsigned a = 0; a < ANIMATIONS_MAX; a++) {
        const uint8_t *bytes;
        unsigned n;

        if (!started[a])
            continue;
        bytes = player_object_animation_list(a);
        n = list_steps(bytes);                  /* checks the list has its end mark */
        (void)n;
        window_check(bytes, a);
        tg_print("static const PlayerAnimStep animation_%02X[] = {", a);
        for (unsigned i = 0; i < ANIMATION_STEPS; i++)
            tg_print("%s{ 0x%02X, 0x%02X },", i % 8 == 0 ? "\n    " : " ", bytes[2u * i], bytes[2u * i + 1u]);
        tg_print("\n};\n");
    }
}

/* The frames the blade (kind $0D) shows when it places its pieces (player_crashes.c kind13_place, from kind13_hold and
   kind13_swing only): hold starts animation KIND13_ANIMATION ($15), whose first frame shows, and swing runs it, each step's
   frame showing until the animation ends. The list of a frame is the word at twice (frame less $6E) & $7F. */
#define KIND13_ANIMATION 0x15u
#define KIND13_FIRST_FRAME 0x6Eu

static bool kind13_shown[KIND13_LISTS];

static void kind13_frames(void)
{
    const uint8_t *bytes = player_object_animation_list(KIND13_ANIMATION);
    unsigned n = list_steps(bytes);

    for (unsigned i = 0; i < KIND13_LISTS; i++)
        kind13_shown[i] = false;
    for (unsigned i = 0; i < n; i++)
        if (bytes[2u * i] < 0xFEu) {
            unsigned index = (uint8_t)(bytes[2u * i + 1u] - KIND13_FIRST_FRAME) & 0x7Fu;

            if (index >= KIND13_LISTS)
                tg_fail("the blade shows frame %u, past the table's %u lists", (unsigned)bytes[2u * i + 1u], KIND13_LISTS);
            kind13_shown[index] = true;
        }
}

/* A list: a count, then each piece's Y word, X word and hitbox byte (kind13_pieces walks it do-while, so a count of 0 is not one). */
static void kind13_lists(void)
{
    for (unsigned index = 0; index < KIND13_LISTS; index++) {
        const uint8_t *list;
        unsigned count;

        if (!kind13_shown[index])
            continue;
        list = player_object_kind13_list(index);
        count = list[0];
        if (count == 0 || count > 16u)
            tg_fail("kind $0D's list %u has %u pieces", index, count);
        tg_print("static const Kind13Piece kind13_list_%02X[] = {", index);
        for (unsigned p = 0; p < count; p++) {
            const uint8_t *piece = list + 1u + PIECE_BYTES * p;

            tg_print("\n    { 0x%04X, 0x%04X, 0x%02X },", piece[0] | piece[1] << 8, piece[2] | piece[3] << 8, piece[4]);
        }
        tg_print("\n};\n");
    }
}

/* The domains the header gives from other tables: checked here. */
static void check_domains(void)
{
    unsigned wobble_max = 0, place_max = 0;

    /* the by-slot tables cover slots 0 to 15: no slot is past it (player_objects.c: slots 1 to 15 only) */
    /* kind $0B's wobble: indexed by facing plus the wobble step, which is a value of the steps table at the speed's high byte */
    for (unsigned h = 0; h < WOBBLE_STEPS; h++)
        if (player_object_table8(POT_KIND11_WOBBLE_STEPS, h) > wobble_max)
            wobble_max = player_object_table8(POT_KIND11_WOBBLE_STEPS, h);
    if (wobble_max + 2u != WOBBLES)
        tg_fail("kind $0B's wobble steps reach %u, the header says %u wobbles", wobble_max, WOBBLES);
    /* kind $0E's drops: the wobble (the wave counter's low three bits, 0 to 7) is added to the X low byte alone in the original, so its
       carry never reached the X high byte; the native adds it to the whole X, which is the same while no place's X low byte is within 7
       of $100 (player_crashes.c kind14_rain) */
    for (unsigned place = 0; place < KIND14_PLACES; place++)
        if (player_object_table8(POT_KIND14_DROPS, 4 * place + 2) > 0xFFu - 7u)
            tg_fail("kind $0E's place %u has an X low byte the wobble would carry out of", place);
    /* kind 4's companion: the pair at ((slot less 1) << 1) of slots 1, 2 plus the by-state table's value for each state */
    for (unsigned slot = 1; slot <= 2u; slot++)
        for (unsigned state = 0; state < 13u; state++) {
            unsigned at = ((slot - 1u) << 1) + player_object_table8(POT_COMPANION_PLACE_BY_STATE, state);

            if (at > place_max)
                place_max = at;
        }
    if (place_max + 2u != COMPANION_BYTES)
        tg_fail("kind 4's places reach byte %u, the header says %u bytes", place_max + 1u, COMPANION_BYTES);
}

static void check_length(const char *field, unsigned count)
{
    tg_print("_Static_assert(sizeof player_object_data.%s / sizeof player_object_data.%s[0] == %u, \"%s\");\n", field, field, count,
             field);
}

static void emit(void)
{
    for (unsigned i = 0; i < ANIMATIONS_MAX; i++)
        started[i] = false;
    check_domains();
    started_animations();
    kind13_frames();
    lists();
    kind13_lists();
    tg_print("\nstatic const PlayerAnimEntry animations[] = {");
    for (unsigned a = 0; a < ANIMATIONS_MAX; a++)
        if (started[a])
            tg_print("\n    { 0x%02X, { animation_%02X, sizeof animation_%02X / sizeof animation_%02X[0] } },", a, a, a, a);
    tg_print("\n};\n");
    tg_print("\nconst PlayerObjectData player_object_data = {\n");
#define EMIT_U8(field, pt, count) tg_u8_array(#field, count, u8_##field);
#define EMIT_I8(field, pt, count) tg_i8_array(#field, count, i8_##field);
#define EMIT_I16(field, pt, count) tg_i16_array(#field, count, i16_##field);
    U8_TABLES(EMIT_U8)
    I8_TABLES(EMIT_I8)
    I16_TABLES(EMIT_I16)
    tg_u8_array("companion_place_by_state", 13, u8_companion_place_by_state);
    tg_print("    .companion_places = {");
    for (unsigned r = 0; r < COMPANION_PLACES; r++)
        tg_print("\n        { %d, %d },", (int)(int8_t)player_object_table8(POT_COMPANION_PLACES, 2u * r),
                 (int)(int8_t)player_object_table8(POT_COMPANION_PLACES, 2u * r + 1u));
    tg_print("\n    },\n    .kind6_timers = {");
    for (unsigned r = 0; r < KIND6_TIMERS; r++)
        tg_print("\n        { %u, %u },", (unsigned)player_object_table8(POT_KIND6_TIMERS, 2u * r),
                 (unsigned)player_object_table8(POT_KIND6_TIMERS, 2u * r + 1u));
    tg_print("\n    },\n");
    tg_i16_array("kind3_deflect_speeds", 2, word_kind3_deflect_speeds);
    tg_u16_array("kind6_places_x", KIND6_PLACES, word_kind6_places_x);
    tg_u16_array("kind6_places_y", KIND6_PLACES, word_kind6_places_y);
    tg_u16_array("kind14_drops_y", KIND14_PLACES, word_kind14_drops_y);
    tg_u16_array("kind14_drops_x", KIND14_PLACES, word_kind14_drops_x);
    tg_print("    .animations = animations,\n    .animation_count = sizeof animations / sizeof animations[0],\n    .kind13_lists = {");
    for (unsigned i = 0; i < KIND13_LISTS; i++)
        if (kind13_shown[i])
            tg_print("\n        [0x%02X] = { kind13_list_%02X, sizeof kind13_list_%02X / sizeof kind13_list_%02X[0] },", i, i, i, i);
    tg_print("\n    },\n};\n");
#define CHECK(field, pt, count) check_length(#field, count);
    U8_TABLES(CHECK)
    I8_TABLES(CHECK)
    I16_TABLES(CHECK)
    check_length("companion_place_by_state", 13);
    check_length("companion_places", COMPANION_PLACES);
    check_length("kind6_timers", KIND6_TIMERS);
    check_length("kind3_deflect_speeds", 2);
    check_length("kind6_places_x", KIND6_PLACES);
    check_length("kind6_places_y", KIND6_PLACES);
    check_length("kind14_drops_y", KIND14_PLACES);
    check_length("kind14_drops_x", KIND14_PLACES);
}

TG_UNIT(tg_player_object, "player_object_data", "data/player_object_data.h", load, emit, false);
