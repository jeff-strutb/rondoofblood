/*
 * gen_stage5.c: zStage 5's objects' tables (src/data/stage5_data.h), read in stage 5's context (StageLoad of stage 5, not the
 * secret route: the route object/loop.c objects_stage_bind binds stage5_objects for) with the extraction readers
 * (read/data/stage5_a_tables.c, _b1, _b2, _c, _d, _e, _extra, _more, _shared). The objects' overlay is in the banks StageLoad
 * leaves; no scene loads after it.
 *
 * Each table's domain is the reason beside it: the reader's own index in a byte where the original indexed one in a byte, or
 * the values the callers (object/stage5_*.c) and the game's own tables can pass.
 */
#include "data/stage5_a_tables.h"
#include "data/stage5_b1_tables.h"
#include "data/stage5_b2_tables.h"
#include "data/stage5_c_tables.h"
#include "data/stage5_d_tables.h"
#include "data/stage5_e_tables.h"
#include "data/stage5_extra_tables.h"
#include "data/stage5_more_tables.h"
#include "data/stage5_shared_tables.h"
#include "data/object_tables.h"
#include "tablegen.h"

#define STAGE 5u

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, false, character, fill);
}

/* ---- the sizes of the schema (src/data/stage5_data.h), checked against it by _Static_assert at the end of the text ---- */
#define TILE_RECORDS 3u                 /* STAGE5_TILE_RECORDS: TILE_RECORDS $B3A7 to $B3D6, sixteen bytes each */
#define TILE_RECORD_BYTES 16u
#define TILE_SPEED_PAIRS 5u             /* STAGE5_TILE_SPEEDS: a record's bytes 6 to 15 */
#define TILE_ENTRIES 32u                /* STAGE5_TILE_ENTRIES: $B3B7 to $B3D6 */
#define WALL_BROKEN_FRAMES 7u           /* STAGE5_WALL_BROKEN_FRAMES: $AF3E to $AF44 */
#define STONES 6u                       /* STAGE5_STONES: $B208 to $B219, six bytes each of three tables */
#define B2_FACES_STATES 10u             /* STAGE5_B2_FACES_STATES: $C80D to $C816 */
#define B2_GRAB_STATES 10u              /* STAGE5_B2_GRAB_STATES: $C842 to $C84B */
#define B2_BOX_FRAMES 23u               /* STAGE5_B2_BOX_FRAMES: $CF4A to $CF60 */
#define C_HEAD_STATES 16u               /* STAGE5_C_HEAD_STATES: $CFDA to $CFE9 */
#define C_BODY_FRAMES 37u               /* STAGE5_C_BODY_FRAMES: $D56F to $D5B8, a pair a frame */
#define E_SPLASH_FRAMES 4u              /* STAGE5_E_SPLASH_FRAMES: $D925 to $D928 */
#define E_DRIFT_ENDS 2u                 /* STAGE5_E_DRIFT_ENDS: $DB1E to $DB1F */
#define BANNERS 2u
#define GLYPH_PLACES 16u
#define COLUMN_PLACES 3u               /* the entries the stream's columns reach (column_entries_check) */
#define KIND_COLUMN 0x22u               /* stage 5's crumbling column (object/stage5.c dispatch) */
#define KIND_PICTURE 0x20u              /* takes its start argument as a frame (stage5_a.c stage5_kind_20), not a kind */
#define STREAM_SECTIONS_MAX 16u
#define STREAM_RECORDS_MAX 1024u
#define STREAM_LOW 0xA000u
#define STREAM_HIGH 0xE000u
#define WAVE_RUNS 12u
#define WAVE_PHASES 8u
#define EXPIRE_PICKS 2u                 /* STAGE5_EXPIRE_PICKS: the two words of EXPIRE_LISTS $BDF8 to $BDFB (the first list starts at $BDFC) */
#define FACE_FRAMES 5u
#define TOSS_PHASES 3u
#define B2_HITBOX_ROWS 8u               /* STAGE5_B2_HITBOX_ROWS: $CF61 to $CF80 */
#define C_CHOICE_ROWS 2u
#define C_BURST_BOXES 6u
#define C_FLAME_SPREADS 7u
#define C_HEAD_BOXES 35u
#define D_STRIP_PLACES 10u
#define D_DAGGER_BOXES 10u              /* STAGE5_D_DAGGER_BOXES: $D71D to $D744 */
#define D_SHIELD_BOXES 35u
#define D_ARGUMENTS 8u
#define E_TRAIL_ROWS 8u                 /* STAGE5_E_TRAIL_ROWS: $D98C to $D99B */
#define EXTRA_THROWS 2u
#define EXTRA_BOXES 20u
#define SHARED_PHASE_WAITS 12u
#define SHARED_STEP_LISTS 6u
#define SHARED_BOXES 7u
#define PHASES_SEEN 3u

#define BANNER_TEXTS_AT 0xAFC3u         /* where stage5_a_tables.c puts the banners' table of words */
#define BANNER_LONGEST 64u              /* a text longer than this has no end the generator can believe */

/* ---- the _Static_assert lines: each array's length, as the schema has it ---- */
#define CHECKS_MAX 160u
static struct { const char *field; unsigned count; } checks[CHECKS_MAX];
static unsigned check_count;

static void size_is(const char *field, unsigned count)
{
    if (check_count == CHECKS_MAX)
        tg_fail("more size checks than CHECKS_MAX");
    checks[check_count].field = field;
    checks[check_count].count = count;
    check_count++;
}

/* A speed the original wrote as its high byte alone (the whole part): the whole 8.8 value, its fraction 0 (object/stage5*.c give the
   proof at each writer). */
static int16_t whole(uint8_t high) { return (int16_t)((uint16_t)high << 8); }

/* ---- the readers as functions of one index, for the array helpers ---- */
static uint8_t a_tile_entry(unsigned i) { return stage5_tile_entry((uint8_t)i); }   /* the original's byte index, the row times 16 plus the hit */
static uint8_t a_wall_broken_frame(unsigned i) { return stage5_wall_broken_frame((uint8_t)i); }
static int8_t a_stone_x(unsigned i) { return (int8_t)stage5_stone_x_offset((uint8_t)i); }
static uint8_t a_stone_y(unsigned i) { return stage5_stone_y_offset((uint8_t)i); }
/* the stone's speed byte was the speed's low byte (its fraction) over a high byte of 0: the whole value is the byte */
static int16_t a_stone_speed(unsigned i) { return (int16_t)stage5_stone_speed((uint8_t)i); }
static uint8_t a_carry_time(unsigned i) { return stage5_carry_time((uint8_t)i); }
static int16_t a_spark_speed(unsigned i) { return whole(stage5_spark_speed((uint8_t)(i << 1))); }
static uint8_t a_face_frame(unsigned i) { return stage5_face_frame((uint8_t)i); }

static uint8_t b1_toss_kind(unsigned i) { return stage5_toss_kind((uint8_t)i); }

static uint16_t b2_pull(unsigned i) { return stage5_b2_pull(i); }
static int8_t b2_slash_speed(unsigned i) { return (int8_t)stage5_b2_slash_speed((uint8_t)i); }
static uint16_t b2_hop_speed(unsigned i) { return stage5_b2_hop_speed(i); }
static uint8_t b2_faces_player(unsigned i) { return stage5_b2_faces_player((uint8_t)i); }
static uint8_t b2_grabs(unsigned i) { return stage5_b2_grabs((uint8_t)i); }
static uint8_t b2_hitbox_row(unsigned i) { return stage5_b2_hitbox_row((uint8_t)i); }

static uint8_t c_choice_row(unsigned i) { return stage5_c_choice_row((uint8_t)i); }
static uint8_t c_choice_state(unsigned i) { return stage5_c_choice_state((uint8_t)i); }
static uint8_t c_wait(unsigned i) { return stage5_c_wait((uint8_t)i); }
static uint8_t c_turn_count(unsigned i) { return stage5_c_turn_count((uint8_t)i); }
static uint8_t c_aim_offset(unsigned i) { return stage5_c_aim_offset((uint8_t)i); }
static uint8_t c_aim_wait(unsigned i) { return stage5_c_aim_wait((uint8_t)i); }
static uint16_t c_drift_speed(unsigned i) { return stage5_c_drift_speed(i); }
static uint16_t c_dash_speed(unsigned i) { return stage5_c_dash_speed(i); }
static uint16_t c_beside_offset(unsigned i) { return stage5_c_beside_offset(i); }
static uint8_t c_edge_aim_x(unsigned i) { return stage5_c_edge_aim_x(i); }
static uint8_t c_lunge_turn(unsigned i) { return stage5_c_lunge_turn(i); }
static uint8_t c_spark_time(unsigned i) { return stage5_c_spark_time((uint8_t)i); }
static int16_t c_flame_launch_speed(unsigned i) { return whole(stage5_c_flame_launch_speed(i)); }
static uint8_t c_flame_launch_angle(unsigned i) { return stage5_c_flame_launch_angle(i); }
static uint8_t c_flame_spread(unsigned i) { return stage5_c_flame_spread((uint8_t)i); }
static uint8_t c_head_faces_player(unsigned i) { return stage5_c_head_faces_player((uint8_t)i); }
static int16_t c_body_speed(unsigned row, unsigned col) { return whole(stage5_c_body_speed((uint8_t)(row * 2u + col))); }

static int16_t d_walk_speed(unsigned i) { return whole(stage5_d_walk_speed((uint8_t)i)); }
static uint8_t d_next_attack(unsigned i) { return stage5_d_next_attack((uint8_t)i); }
static int16_t d_slash_speed(unsigned i) { return whole(stage5_d_slash_speed((uint8_t)i)); }
static int16_t d_backstep_speed(unsigned i) { return whole(stage5_d_backstep_speed((uint8_t)i)); }
static int16_t d_thrust_speed(unsigned i) { return whole(stage5_d_thrust_speed((uint8_t)i)); }
static uint8_t d_attack_pause(unsigned i) { return stage5_d_attack_pause((uint8_t)i); }
static uint8_t d_rain_count(unsigned i) { return stage5_d_rain_count((uint8_t)i); }
static int16_t d_dagger_speed(unsigned i) { return whole(stage5_d_dagger_speed((uint8_t)i)); }
static uint16_t d_hop_speed(unsigned i) { return stage5_d_hop_speed((uint8_t)i); }
static uint8_t d_wait(unsigned i) { return stage5_d_wait((uint8_t)i); }

static uint8_t e_minion_kind(unsigned i) { return stage5_minion_kind((uint8_t)i); }
static uint8_t e_splash_dx(unsigned i) { return stage5_splash_dx((uint8_t)i); }
static uint8_t e_drift_end_frame(unsigned i) { return stage5_drift_end_frame((uint8_t)i); }
static uint8_t e_fish_y(unsigned i) { return stage5_fish_y((uint8_t)i); }
static uint8_t e_fish_x(unsigned i) { return stage5_fish_x((uint8_t)i); }


static uint8_t shared_mark_dx(unsigned i) { return stage5_shared_mark_dx(i); }
static uint8_t shared_phase(unsigned i) { return stage5_shared_phase(i); }
static uint8_t shared_phase_wait(unsigned i) { return stage5_shared_phase_wait(i); }
/* The piece's pick is the original's byte offset of a word of the step lists (0 or 6, added to twice the phase): the game's reader of
   the lists takes the entry, so the pick is written as the entry it moves the phase on by (0 or 3). */
static uint8_t shared_piece_pick(unsigned i)
{
    unsigned pick = stage5_shared_piece_pick(i);

    if ((pick & 1u) != 0)
        tg_fail("stage 5's piece pick %u is %u, not the even byte offset of a word", i, pick);
    return (uint8_t)(pick / 2u);
}
static int16_t shared_throw_speed(unsigned i) { return whole(stage5_shared_throw_speed(i)); }
static int16_t shared_sideways_speed(unsigned i) { return whole(stage5_shared_sideways_speed(i)); }
static uint8_t shared_distance_state(unsigned i) { return stage5_shared_distance_state(i); }
static uint8_t shared_beat_wait(unsigned i) { return stage5_shared_beat_wait(i); }
static uint8_t shared_faces_player(unsigned i) { return stage5_shared_faces_player(i); }
static int8_t shared_walk_speed(unsigned i) { return (int8_t)stage5_shared_walk_speed(i); }
static int16_t shared_hop_speed(unsigned i) { return whole(stage5_shared_hop_speed(i)); }
static uint8_t shared_phase_timer(unsigned i) { return stage5_shared_phase_timer(i); }
static uint16_t shared_leap_speed(unsigned i) { return stage5_shared_leap_speed(i); }
static uint8_t shared_box_row(unsigned i) { return stage5_shared_box_row(i); }

/* ---- printing helpers: arrays that remember their size ---- */

static void u8s(const char *field, unsigned count, uint8_t (*at)(unsigned i))
{
    tg_u8_array(field, count, at);
    size_is(field, count);
}

static void i8s(const char *field, unsigned count, int8_t (*at)(unsigned i))
{
    tg_i8_array(field, count, at);
    size_is(field, count);
}

static void i16s(const char *field, unsigned count, int16_t (*at)(unsigned i))
{
    tg_i16_array(field, count, at);
    size_is(field, count);
}

static void u16s(const char *field, unsigned count, uint16_t (*at)(unsigned i))
{
    tg_u16_array(field, count, at);
    size_is(field, count);
}

/* rows of `cols` whole speeds */
static void i16_rows(const char *field, unsigned rows, unsigned cols, int16_t (*at)(unsigned row, unsigned col))
{
    tg_print("    .%s = {", field);
    for (unsigned r = 0; r < rows; r++) {
        tg_print("\n        {");
        for (unsigned c = 0; c < cols; c++)
            tg_print(" %d,", at(r, c));
        tg_print(" },");
    }
    tg_print("\n    },\n");
    size_is(field, rows);
}

/* rows of `cols` bytes: the reader of a row and a column */
static void u8_rows(const char *field, unsigned rows, unsigned cols, uint8_t (*at)(unsigned row, unsigned col))
{
    tg_print("    .%s = {", field);
    for (unsigned r = 0; r < rows; r++) {
        tg_print("\n        {");
        for (unsigned c = 0; c < cols; c++)
            tg_print(" 0x%02X,", at(r, c));
        tg_print(" },");
    }
    tg_print("\n    },\n");
    size_is(field, rows);
}

static void tile_word_array(const char *field, unsigned count, TileWord (*at)(unsigned i))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        TileWord t = at(i);

        tg_print("%s{ %u, %u },", i % 4 == 0 ? "\n        " : " ", t.tile, t.word);
    }
    tg_print("\n    },\n");
    size_is(field, count);
}

/* ---- the lists, first, as static arrays the struct points at ---- */

static void list_refs(const char *field, const char *prefix, unsigned count)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++)
        tg_print(" %s_%u,", prefix, i);
    tg_print(" },\n");
    size_is(field, count);
}

static void list_one(const char *field, const char *name)
{
    tg_print("    .%s = %s,\n", field, name);
}

/* ---- a ---- */


static TileWord glyph_place(unsigned i) { return stage5_glyph_place((uint8_t)(i << 1)); }
static TileWord wave_destination(unsigned i) { return stage5_wave_destination((uint8_t)(i << 1)); }

static unsigned banner_longest;

/* Kind $33 is started in one place, the lift platform's (object/stage5_e.c elevator_wait_for_rider): in a cleared slot, its start
   argument 0, or 1 when the platform's start argument is odd. Two banners; the table of their two words ends where the first text
   begins ($AFC3 + 2 x 2 = the first word's value), and the second text follows the first. A text ends at the first code whose
   first byte is 0 (BannerSpelledOut093A). */
static void banner_texts(void)
{
    uint16_t place[BANNERS];

    if (stage5_banner_text(0) != BANNER_TEXTS_AT + 2u * BANNERS)
        tg_fail("stage 5's first banner text is not where a table of %u words ends", BANNERS);
    for (unsigned n = 0; n < BANNERS; n++) {
        place[n] = stage5_banner_text((uint8_t)(n << 1));
        if (n > 0 && place[n] <= place[n - 1u])
            tg_fail("stage 5's banner texts are not in order");
    }
    for (unsigned n = 0; n < BANNERS; n++) {
        uint16_t at = place[n];
        unsigned count = 0;

        tg_print("static const uint16_t banner_text_%u[] = {", n);
        for (;;) {
            uint16_t code = stage5_text_code(at);

            if ((code >> 8) == 0)
                break;
            tg_print("%s0x%04X,", count % 8 == 0 ? "\n    " : " ", code);
            at = stage5_text_next(at);
            if (++count == BANNER_LONGEST)
                tg_fail("stage 5's banner text %u has no end within %u codes", n, BANNER_LONGEST);
        }
        if (count == 0)
            tg_fail("stage 5's banner text %u is empty", n);
        tg_print("\n};\n");
        if (n + 1u < BANNERS && at != place[n + 1u] - 1u)       /* the end code's first byte is the last before the next text */
            tg_fail("stage 5's banner text %u does not end where the next begins", n);
        if (count > banner_longest)
            banner_longest = count;
    }
}

/* ---- the lists ---- */

/* The picks kind $29 is started with (object/stage5_a.c stage5_kind_29): 0, as started by kind $27 (object/stage5_extra.c; its
   own state cleared) and 1, as kind $28 starts it (stage5_start_sideways_and_spawn_29b). The pick is doubled in a byte. */
static bool expire_pick(unsigned pick)
{
    return pick == 0u || pick == 1u;
}

/* The phases kind $26 picks (the phase table's values): the generator reads them from the table. */
static unsigned phase_values[STAGE5_PHASE_PICKS];
static unsigned phase_seen[PHASES_SEEN];
static unsigned phase_seen_count;

static void read_phases(void)
{
    phase_seen_count = 0;
    for (unsigned i = 0; i < STAGE5_PHASE_PICKS; i++) {
        unsigned p = stage5_shared_phase(i);
        bool known = false;

        phase_values[i] = p;
        for (unsigned k = 0; k < phase_seen_count; k++)
            known = known || phase_seen[k] == p;
        if (known)
            continue;
        if (phase_seen_count == PHASES_SEEN)
            tg_fail("stage 5's phase table has more than %u values", PHASES_SEEN);
        phase_seen[phase_seen_count++] = p;
    }
    for (unsigned k = 0; k < phase_seen_count; k++)
        if (phase_seen[k] >= TOSS_PHASES)
            tg_fail("stage 5's phase %u is beyond the toss table's %u kinds", phase_seen[k], TOSS_PHASES);
}

static bool phase_is(unsigned p)
{
    for (unsigned k = 0; k < phase_seen_count; k++)
        if (phase_seen[k] == p)
            return true;
    return false;
}

/* The word index kind $26's step list takes: twice the phase plus the side pick, halved (AnimateThenNextStep): the phases of the
   phase table with each value of the piece pick table. */
static bool step_entry_reached(unsigned entry)
{
    for (unsigned i = 0; i < STAGE5_PHASE_PICKS; i++)
        for (unsigned s = 0; s < 2u; s++)
            if (((phase_values[i] << 1) + stage5_shared_piece_pick(s)) >> 1 == entry)
                return true;
    return false;
}

/* The entries of the facing-list table the callers name: stage5_shared.c LIST_FACING_FIRST 0, _WAIT 1, _SET_UP 2 and
   stage5_b2.c LIST_FACING_CHASE 2 and LIST_FACING_BECOME 4. */
static bool facing_entry_reached(unsigned entry)
{
    return entry == 0u || entry == 1u || entry == 2u || entry == 4u;
}

/* The kinds of throw kind $27 has: 0 (a record's own state cleared) and the phases kind $26's toss gives a kind $27: the phases
   whose toss kind is $27 (object/stage5_b1.c toss_object_by_count stores the phase in the piece's first own byte). */
#define KIND_THROWER 0x27u
static bool throw_kind_reached(unsigned kind)
{
    if (kind == 0u)
        return true;
    return phase_is(kind) && stage5_toss_kind((uint8_t)kind) == KIND_THROWER;
}

static void lists(void)
{
    char name[48];

    for (unsigned pick = 0; pick < EXPIRE_PICKS; pick++)
        if (expire_pick(pick)) {
            snprintf(name, sizeof name, "expire_list_%u", pick);
            tg_frame_list(name, stage5_expire_list((uint8_t)(pick << 1)));
        }
    tg_frame_list("b2_slash_list", stage5_b2_slash_list());
    tg_frame_list("b2_land_list", stage5_b2_land_list());
    for (unsigned i = 0; i < 12u; i++) {
        snprintf(name, sizeof name, "c_list_%u", i);
        tg_frame_list(name, stage5_c_list((Stage5CList)i));
    }
    tg_frame_list("d_walk_list", stage5_d_walk_list());
    tg_frame_list("d_slash_list", stage5_d_slash_list());
    tg_frame_list("d_backstep_list", stage5_d_backstep_list());
    tg_frame_list("d_thrust_list", stage5_d_thrust_list());
    tg_frame_list("d_throw_list", stage5_d_throw_list());
    tg_frame_list("d_rain_list", stage5_d_rain_list());
    tg_frame_list("d_dagger_list", stage5_d_dagger_list());
    for (unsigned i = 0; i < D_ARGUMENTS; i++) {
        snprintf(name, sizeof name, "d_walk_pause_list_%u", i);
        tg_frame_list(name, stage5_d_walk_pause_list((uint8_t)i));
    }
    tg_frame_list("e_splash_list", stage5_splash_list());
    tg_frame_list("e_trail_list", stage5_trail_list());
    tg_frame_list("e_drift_list", stage5_drift_list());
    tg_frame_list("e_fish_flight_list", stage5_fish_flight_list());
    tg_frame_list("e_fish_sink_list", stage5_fish_sink_list());
    for (unsigned kind = 0; kind < EXTRA_THROWS; kind++)
        if (throw_kind_reached(kind)) {
            snprintf(name, sizeof name, "extra_throw_list_%u", kind);
            tg_frame_list(name, stage5_throw_list(kind));
        }
    for (unsigned i = 0; i < 2u; i++) {
        snprintf(name, sizeof name, "shared_group_list_%u", i);
        tg_frame_list(name, stage5_shared_group_list(i));
        snprintf(name, sizeof name, "shared_number_list_%u", i);
        tg_frame_list(name, stage5_shared_number_list(i));
        snprintf(name, sizeof name, "shared_walk_list_%u", i);
        tg_frame_list(name, stage5_shared_walk_list(i));
    }
    for (unsigned entry = 0; entry < SHARED_STEP_LISTS; entry++)
        if (step_entry_reached(entry)) {
            snprintf(name, sizeof name, "shared_step_list_%u", entry);
            tg_frame_list(name, stage5_shared_step_list(entry));
        }
    tg_frame_list("shared_expire_list", stage5_shared_expire_list());
    for (unsigned entry = 0; entry < STAGE5_FACING_LISTS; entry++)
        if (facing_entry_reached(entry)) {
            snprintf(name, sizeof name, "shared_facing_list_%u", entry);
            tg_frame_list(name, stage5_shared_facing_list(entry));
        }
    tg_frame_list("shared_next_step_list_b", stage5_shared_next_step_list_b());
}

/* Every index of a table the generator is given the size of must be reached: the tables the reached entries of check that no
   value outruns the schema. */
static void check_domains(void)
{
    /* The step lists: no reached entry lies beyond the schema's. */
    for (unsigned entry = SHARED_STEP_LISTS; entry < 2u * 256u + 1u; entry++)
        if (step_entry_reached(entry))
            tg_fail("stage 5's step list %u is beyond the schema's %u", entry, SHARED_STEP_LISTS);
    /* The throw kinds likewise (phases are below TOSS_PHASES, read_phases). */
    for (unsigned kind = EXTRA_THROWS; kind < TOSS_PHASES; kind++)
        if (throw_kind_reached(kind))
            tg_fail("stage 5's throw kind %u is beyond the schema's %u", kind, EXTRA_THROWS);
    /* The wait's index: four waits a phase. */
    for (unsigned i = 0; i < STAGE5_PHASE_PICKS; i++)
        if ((phase_values[i] << 2) + 3u >= SHARED_PHASE_WAITS)
            tg_fail("stage 5's phase %u reads a wait beyond the schema's %u", phase_values[i], SHARED_PHASE_WAITS);
    /* The faces a burst's pieces pick: the first byte of each of the eight rows. */
    for (unsigned piece = 0; piece < STAGE5_BURST_PIECES; piece++)
        if (stage5_shared_burst_byte(piece, 0) >= FACE_FRAMES)
            tg_fail("stage 5's burst piece %u has a face beyond the schema's %u", piece, FACE_FRAMES);
    /* The rows the choice's table names. */
    for (unsigned pick = 0; pick < 16u; pick++)
        if (stage5_c_choice_row((uint8_t)pick) >= C_CHOICE_ROWS)
            tg_fail("stage 5's choice pick %u names a row beyond the schema's %u", pick, C_CHOICE_ROWS);
    /* The rows the walker's box rows name. */
    for (unsigned i = 0; i < STAGE5_INDIRECT_BOX_FRAMES; i++)
        if (stage5_shared_box_row(i) >= SHARED_BOXES)
            tg_fail("stage 5's box row %u is beyond the schema's %u", stage5_shared_box_row(i), SHARED_BOXES);
    if (banner_longest > GLYPH_PLACES)
        tg_fail("stage 5's longest banner text, %u codes, outruns the %u glyph places", banner_longest, GLYPH_PLACES);
}

/* ---- the two-dimensional readers ---- */
static uint8_t b1_scatter(unsigned r, unsigned c) { return stage5_scatter_byte((uint8_t)r, c); }
/* the scatter pieces' speeds: the table's third and fourth bytes, X and Y whole parts */
static int16_t b1_scatter_vx(unsigned i) { return whole(stage5_scatter_byte((uint8_t)i, 2)); }
static int16_t b1_scatter_vy(unsigned i) { return whole(stage5_scatter_byte((uint8_t)i, 3)); }
static uint8_t b2_hitbox_byte(unsigned r, unsigned c) { return stage5_b2_hitbox_byte((uint8_t)(r << 2), c); }
static uint8_t c_flame_burst_box(unsigned r, unsigned c) { return stage5_c_flame_burst_box((uint8_t)r, c); }
static uint8_t c_head_box(unsigned r, unsigned c) { return stage5_c_head_box((uint8_t)r, c); }
static int16_t d_rain_speed(unsigned r, unsigned c) { return whole(stage5_d_rain_speed((uint8_t)r, c)); }
static uint8_t d_dagger_box(unsigned r, unsigned c) { return stage5_d_dagger_box((uint8_t)r, c); }
static uint8_t d_shield_box(unsigned r, unsigned c) { return stage5_d_shield_box((uint8_t)r, c); }
static uint8_t e_trail_offset(unsigned r, unsigned c) { return stage5_trail_offset((uint8_t)(r << 1), c); }
static uint8_t shared_expire_box(unsigned r, unsigned c) { return stage5_shared_expire_box(r, c); }
/* Values the original held as two bytes, put together as the original's code did: a timer and an angle wait (low byte first), a walker's two
   speeds (low byte first), a beat's speed and a burst piece's speeds (high byte first). */
static uint16_t shared_timer(unsigned i) { return (uint16_t)(stage5_shared_timer_pair(i, 1) << 8 | stage5_shared_timer_pair(i, 0)); }
static uint16_t shared_angle(unsigned i) { return (uint16_t)(stage5_shared_angle_pair(i, 1) << 8 | stage5_shared_angle_pair(i, 0)); }
static int16_t shared_speed_x(unsigned i) { return (int16_t)(stage5_shared_speed_byte(i, 1) << 8 | stage5_shared_speed_byte(i, 0)); }
static int16_t shared_speed_y(unsigned i) { return (int16_t)(stage5_shared_speed_byte(i, 3) << 8 | stage5_shared_speed_byte(i, 2)); }
static int16_t shared_beat_speed(unsigned i) { return (int16_t)(stage5_shared_beat_speed(i, 0) << 8 | stage5_shared_beat_speed(i, 1)); }
static int16_t shared_burst_vx(unsigned i) { return (int16_t)(stage5_shared_burst_byte(i, 2) << 8 | stage5_shared_burst_byte(i, 3)); }
static int16_t shared_burst_vy(unsigned i) { return (int16_t)(stage5_shared_burst_byte(i, 4) << 8 | stage5_shared_burst_byte(i, 5)); }
static uint8_t shared_burst_byte(unsigned r, unsigned c) { return stage5_shared_burst_byte(r, c); }
static uint8_t shared_box_byte(unsigned r, unsigned c) { return stage5_shared_box_byte(r, c); }
static uint8_t more_marks(unsigned r, unsigned c) { return stage5_more_mark_beat(r, c); }

static unsigned dispatch_entry(unsigned kind)
{
    return kind == 0 ? 0u : ((kind - 1u) & 0x7Fu) + 1u;
}

/* Kind $22, the crumbling column, is started only by the stream: no code of stage 5's main route starts it (the one
   object_start_at_place of $22, object/stage5s_boss.c, is the secret route's, whose $22 is another kind), and no record's start
   argument becomes it but kind $20's, which takes the argument as a frame. Every column the stream places must reach an entry
   below COLUMN_PLACES. */
static void column_entries_check(void)
{
    object_tables_overlay(OVERLAY_SECTOR_0939);
    for (unsigned s = 0; s < STREAM_SECTIONS_MAX; s++) {
        StreamSection sec = stream_section(s);

        if (sec.pointer < STREAM_LOW || sec.pointer >= STREAM_HIGH)
            continue;
        for (unsigned n = 0;; n++) {
            StreamRecord r;

            if (n == STREAM_RECORDS_MAX)
                tg_fail("stage 5's stream section %u has no end within %u records", s, STREAM_RECORDS_MAX);
            r = stream_record((uint16_t)(sec.pointer + 10u * n));
            if (r.position == 0xFFFFu)
                break;
            if (r.handler != 0 && r.handler != 5)               /* the handlers that put an object in (object/stream.c) */
                continue;
            if (dispatch_entry(r.kind) == KIND_COLUMN && (((unsigned)r.start_arg >> 1) & 6u) >> 1 >= COLUMN_PLACES)
                tg_fail("stage 5's column at section %u record %u has start argument $%02X, entry %u past the table's %u", s, n,
                        r.start_arg, (((unsigned)r.start_arg >> 1) & 6u) >> 1, COLUMN_PLACES);
            if (dispatch_entry(r.kind) != KIND_COLUMN && dispatch_entry(r.kind) != KIND_PICTURE
                && dispatch_entry(r.start_arg) == KIND_COLUMN)
                tg_fail("stage 5's kind $%02X at section %u record %u carries start argument $22: does it become the column?",
                        r.kind, s, n);
        }
    }
}

static void emit(void)
{
    check_count = 0;
    banner_longest = 0;
    read_phases();
    banner_texts();
    lists();
    check_domains();

    tg_print("\nconst Stage5Data stage5_data = {\n");

    /* ---- a ---- */
    /* Tile piece records (kind $17): TILE_RECORDS $B3A7 to $B3D6, three records of 16 bytes, each as the typed record: the original's byte
       of record k is stage5_tile_record(16 * k + (f & ~7), f & 7) (the original's offset is the start argument times 16, or that plus
       twice the breaks taken); the five speed pairs are its bytes 6 to 15 (whole speeds). */
    tg_print("    .a_tile_records = {");
    for (unsigned k = 0; k < TILE_RECORDS; k++) {
        uint8_t b[TILE_RECORD_BYTES];

        for (unsigned f = 0; f < TILE_RECORD_BYTES; f++)
            b[f] = stage5_tile_record((uint8_t)(k * TILE_RECORD_BYTES + (f & ~7u)), f & 7u);
        tg_print("\n        { 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, {", b[0], b[1], b[2], b[3], b[4], b[5]);
        for (unsigned m = 0; m < TILE_SPEED_PAIRS; m++)
            tg_print(" { %d, %d },", whole(b[6 + 2 * m]), whole(b[7 + 2 * m]));
        tg_print(" } },");
    }
    tg_print("\n    },\n");
    size_is("a_tile_records", TILE_RECORDS);
    /* The entries: the row times 16 plus the hit taken ($B3B7 to $B3D6). */
    u8s("a_tile_entries", TILE_ENTRIES, a_tile_entry);
    /* The broken wall's frame by start argument ($AF3E to $AF44). */
    u8s("a_wall_broken_frames", WALL_BROKEN_FRAMES, a_wall_broken_frame);
    tg_print("    .a_banners = {");
    for (unsigned n = 0; n < BANNERS; n++) {
        unsigned count = 0;
        uint16_t at = stage5_banner_text((uint8_t)(n << 1));

        while ((stage5_text_code(at) >> 8) != 0) {
            count++;
            at = stage5_text_next(at);
        }
        tg_print("\n        { banner_text_%u, %u },", n, count);
    }
    tg_print("\n    },\n");
    size_is("a_banners", BANNERS);
    /* The glyph cell of the glyphs written so far: none of the texts has more than GLYPH_PLACES codes (checked). */
    tile_word_array("a_glyph_places", GLYPH_PLACES, glyph_place);
    /* The crumbling column's entry: ((start argument >> 1) & 6) as a word offset (stage5_a.c crumble_column): those the stream's
       columns reach (column_entries_check); the table's fourth word is not a map place. */
    column_entries_check();
    tg_print("    .a_column_places = {");
    for (unsigned i = 0; i < COLUMN_PLACES; i++) {
        MapPlace p = stage5_column_place((uint8_t)(i << 1));

        tg_print(" { %u, %u },", p.column, p.row);
    }
    tg_print(" },\n");
    size_is("a_column_places", COLUMN_PLACES);
    /* The falling stone's offsets and speed by its start argument: six each. */
    i8s("a_stone_x_offsets", STONES, a_stone_x);
    u8s("a_stone_y_offsets", STONES, a_stone_y);
    i16s("a_stone_speeds", STONES, a_stone_speed);
    /* The waving backdrop: twelve runs (WAVE_RUNS in stage5_a.c) and the phase's three low bits. */
    tile_word_array("a_wave_destinations", WAVE_RUNS, wave_destination);
    tg_print("    .a_wave_sources = {");
    for (unsigned phase = 0; phase < WAVE_PHASES; phase++) {
        tg_print("\n        {");
        for (unsigned run = 0; run < WAVE_RUNS; run++) {
            TileWord t = stage5_wave_source((uint8_t)phase, (uint8_t)run);

            tg_print("%s{ %u, %u },", run % 4 == 0 ? "\n            " : " ", t.tile, t.word);
        }
        tg_print("\n        },");
    }
    tg_print("\n    },\n");
    size_is("a_wave_sources", WAVE_PHASES);
    u8s("a_carry_times", 8, a_carry_time);             /* the counts it sparks at: the loop's eight rows (stage5_a.c) */
    i16s("a_spark_speeds", 8, a_spark_speed);           /* the spark's X speed by row 0 to 7 (callers' loops) */
    tg_print("    .a_expire_lists = {");
    for (unsigned pick = 0; pick < EXPIRE_PICKS; pick++)
        if (expire_pick(pick))
            tg_print("\n        [%u] = expire_list_%u,", pick, pick);
    tg_print("\n    },\n");
    size_is("a_expire_lists", EXPIRE_PICKS);
    /* The walker's piece's frame by its face pick: the first byte of the burst's rows (0 to 4, checked). */
    u8s("a_face_frames", FACE_FRAMES, a_face_frame);

    /* ---- b1 ---- */
    /* The kind each toss count starts: the counts are the phases of the phase table (checked to be below TOSS_PHASES). */
    u8s("b1_toss_kinds", TOSS_PHASES, b1_toss_kind);
    u8_rows("b1_scatter", STAGE5_SCATTER_PIECES, 2, b1_scatter);
    i16s("b1_scatter_vxs", STAGE5_SCATTER_PIECES, b1_scatter_vx);
    i16s("b1_scatter_vys", STAGE5_SCATTER_PIECES, b1_scatter_vy);

    /* ---- b2 ---- */
    u16s("b2_pulls", 2, b2_pull);
    i8s("b2_slash_speeds", 2, b2_slash_speed);
    list_one("b2_slash_list", "b2_slash_list");
    list_one("b2_land_list", "b2_land_list");
    u16s("b2_hop_speeds", 2, b2_hop_speed);
    u8s("b2_faces_player", B2_FACES_STATES, b2_faces_player);        /* by the object's state, a byte */
    u8s("b2_grabs", B2_GRAB_STATES, b2_grabs);
    u8s("b2_hitbox_rows", B2_BOX_FRAMES, b2_hitbox_row);           /* by the frame less $59, a byte */
    u8_rows("b2_hitbox_boxes", B2_HITBOX_ROWS, 4, b2_hitbox_byte);

    /* ---- c ---- */
    list_refs("c_lists", "c_list", 12);
    u8s("c_choice_rows", 16, c_choice_row);
    u8s("c_choice_states", C_CHOICE_ROWS, c_choice_state);
    u8s("c_waits", 4, c_wait);
    u8s("c_turn_counts", 4, c_turn_count);
    u8s("c_aim_offsets", 8, c_aim_offset);
    u8s("c_aim_waits", 8, c_aim_wait);
    u16s("c_drift_speeds", 2, c_drift_speed);
    u16s("c_dash_speeds", 2, c_dash_speed);
    u16s("c_beside_offsets", 2, c_beside_offset);
    u8s("c_edge_aim_xs", 2, c_edge_aim_x);
    u8s("c_lunge_turns", 2, c_lunge_turn);
    u8s("c_spark_times", 8, c_spark_time);
    u8_rows("c_flame_burst_boxes", C_BURST_BOXES, 4, c_flame_burst_box);
    i16s("c_flame_launch_speeds", 2, c_flame_launch_speed);
    u8s("c_flame_launch_angles", 2, c_flame_launch_angle);
    u8s("c_flame_spreads", C_FLAME_SPREADS, c_flame_spread);
    u8s("c_head_faces_player", C_HEAD_STATES, c_head_faces_player);        /* by the head's state, a byte */
    u8_rows("c_head_boxes", C_HEAD_BOXES, 4, c_head_box);
    i16_rows("c_body_speeds", C_BODY_FRAMES, 2, c_body_speed);                /* by the frame less one (DriveBodyBelow093F) */

    /* ---- d ---- */
    i16s("d_walk_speeds", 2, d_walk_speed);
    list_one("d_walk_list", "d_walk_list");
    u8s("d_next_attacks", 8, d_next_attack);
    list_one("d_slash_list", "d_slash_list");
    i16s("d_slash_speeds", 2, d_slash_speed);
    list_one("d_backstep_list", "d_backstep_list");
    i16s("d_backstep_speeds", 2, d_backstep_speed);
    i16s("d_thrust_speeds", 2, d_thrust_speed);
    list_one("d_thrust_list", "d_thrust_list");
    list_one("d_throw_list", "d_throw_list");
    u8s("d_attack_pauses", 4, d_attack_pause);
    list_one("d_rain_list", "d_rain_list");
    u8s("d_rain_counts", 8, d_rain_count);
    i16_rows("d_rain_speeds", 8, 2, d_rain_speed);
    {
        tg_print("    .d_strip_places = {");
        for (unsigned i = 0; i < D_STRIP_PLACES; i++) {
            TileWord t = stage5_d_strip_place(i);

            tg_print(" { %u, %u },", t.tile, t.word);
        }
        tg_print(" },\n");
        size_is("d_strip_places", D_STRIP_PLACES);
    }
    i16s("d_dagger_speeds", 2, d_dagger_speed);
    list_one("d_dagger_list", "d_dagger_list");
    u8_rows("d_dagger_boxes", D_DAGGER_BOXES, 4, d_dagger_box);
    u16s("d_hop_speeds", 2, d_hop_speed);
    u8_rows("d_shield_boxes", D_SHIELD_BOXES, 4, d_shield_box);
    u8s("d_waits", D_ARGUMENTS, d_wait);
    list_refs("d_walk_pause_lists", "d_walk_pause_list", D_ARGUMENTS);

    /* ---- e ---- */
    u8s("e_minion_kinds", 2, e_minion_kind);
    list_one("e_splash_list", "e_splash_list");
    u8s("e_splash_dx", E_SPLASH_FRAMES, e_splash_dx);
    list_one("e_trail_list", "e_trail_list");
    u8_rows("e_trail_offsets", E_TRAIL_ROWS, 2, e_trail_offset);
    list_one("e_drift_list", "e_drift_list");
    u8s("e_drift_end_frames", E_DRIFT_ENDS, e_drift_end_frame);
    u8s("e_fish_ys", 4, e_fish_y);
    u8s("e_fish_xs", 8, e_fish_x);
    list_one("e_fish_flight_list", "e_fish_flight_list");
    list_one("e_fish_sink_list", "e_fish_sink_list");

    /* ---- extra ---- */
    tg_print("    .extra_throws = {");
    for (unsigned kind = 0; kind < EXTRA_THROWS; kind++) {
        tg_print("\n        {");
        for (unsigned facing = 0; facing < 2u; facing++)
            tg_print(" { %d, %d },", stage5_throw_vx(kind, facing), stage5_throw_vy(kind, facing));
        tg_print(" },");
    }
    tg_print("\n    },\n");
    size_is("extra_throws", EXTRA_THROWS);
    tg_print("    .extra_throw_lists = {");
    for (unsigned kind = 0; kind < EXTRA_THROWS; kind++)
        if (throw_kind_reached(kind))
            tg_print("\n        [%u] = extra_throw_list_%u,", kind, kind);
    tg_print("\n    },\n");
    size_is("extra_throw_lists", EXTRA_THROWS);
    tg_print("    .extra_follower_boxes = {");
    for (unsigned n = 0; n < EXTRA_BOXES; n++) {
        Stage5ExtraBox b = stage5_follower_box(n);

        tg_print("%s{ 0x%02X, 0x%02X, 0x%02X, 0x%02X },", n % 2 == 0 ? "\n        " : " ", b.dx, b.dy, b.half_w, b.half_h);
    }
    tg_print("\n    },\n");
    size_is("extra_follower_boxes", EXTRA_BOXES);

    /* ---- more ---- */
    u8_rows("more_mark_beats", 2, STAGE5_MARK_BEATS, more_marks);

    /* ---- shared ---- */
    u8s("shared_mark_dx", STAGE5_MARK_FRAMES, shared_mark_dx);
    list_refs("shared_group_lists", "shared_group_list", 2);
    u8s("shared_phases", STAGE5_PHASE_PICKS, shared_phase);
    u8s("shared_phase_waits", SHARED_PHASE_WAITS, shared_phase_wait);
    u8s("shared_piece_picks", 2, shared_piece_pick);
    tg_print("    .shared_step_lists = {");
    for (unsigned entry = 0; entry < SHARED_STEP_LISTS; entry++)
        if (step_entry_reached(entry))
            tg_print("\n        [%u] = shared_step_list_%u,", entry, entry);
    tg_print("\n    },\n");
    size_is("shared_step_lists", SHARED_STEP_LISTS);
    list_refs("shared_number_lists", "shared_number_list", 2);
    list_one("shared_expire_list", "shared_expire_list");
    u8_rows("shared_expire_boxes", STAGE5_EXPIRE_BOX_FRAMES, 4, shared_expire_box);
    i16s("shared_throw_speeds", 2, shared_throw_speed);
    u16s("shared_timers", 4, shared_timer);
    u16s("shared_angles", 4, shared_angle);
    i16s("shared_sideways_speeds", 2, shared_sideways_speed);
    tg_print("    .shared_facing_lists = {");
    for (unsigned entry = 0; entry < STAGE5_FACING_LISTS; entry++)
        if (facing_entry_reached(entry))
            tg_print("\n        [%u] = shared_facing_list_%u,", entry, entry);
    tg_print("\n    },\n");
    size_is("shared_facing_lists", STAGE5_FACING_LISTS);
    u8s("shared_distance_states", STAGE5_DISTANCE_STATES, shared_distance_state);
    i16s("shared_speed_xs", 16, shared_speed_x);
    i16s("shared_speed_ys", 16, shared_speed_y);
    i16s("shared_beat_speeds", 2, shared_beat_speed);
    u8s("shared_beat_waits", 8, shared_beat_wait);
    u8s("shared_faces_player", 8, shared_faces_player);
    list_refs("shared_walk_lists", "shared_walk_list", 2);
    i8s("shared_walk_speeds", 2, shared_walk_speed);
    i16s("shared_hop_speeds", 2, shared_hop_speed);
    u8s("shared_phase_timers", 4, shared_phase_timer);
    u16s("shared_leap_speeds", STAGE5_LEAP_STEPS, shared_leap_speed);
    list_one("shared_next_step_list_b", "shared_next_step_list_b");
    u8_rows("shared_burst", STAGE5_BURST_PIECES, 2, shared_burst_byte);
    i16s("shared_burst_vxs", STAGE5_BURST_PIECES, shared_burst_vx);
    i16s("shared_burst_vys", STAGE5_BURST_PIECES, shared_burst_vy);
    u8s("shared_box_rows", STAGE5_INDIRECT_BOX_FRAMES, shared_box_row);
    u8_rows("shared_boxes", SHARED_BOXES, 4, shared_box_byte);
    tg_print("};\n");

    /* The lengths the schema has for each array that was printed with a count here. */
    for (unsigned i = 0; i < check_count; i++)
        tg_print("_Static_assert(sizeof stage5_data.%s / sizeof stage5_data.%s[0] == %uu, \"%s\");\n", checks[i].field,
                 checks[i].field, checks[i].count, checks[i].field);
}

TG_UNIT(tg_stage5, "stage5_data", "data/stage5_data.h", load, emit, false);
