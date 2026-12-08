/*
 * gen_stage11.c: zStage 11's objects' tables (src/data/stage11_data.h: the two units stage11_data and stage11_more_data), read in
 * stage 11's context (StageLoad of stage 11, the route object/loop.c objects_stage_bind binds stage11_objects for) with the extraction
 * readers (read/data/stage11_tables.c and stage11_more_tables.c). All of them lie in the objects' overlay ($A000 to $DFFF, banks 8
 * and 9) or, for the leaper and the thrower, in the stage's bank four at $8000 (the first build of the stage overlay, the one stages
 * 0, 2 and 4 to 11 have: nothing here is read through the long build's moved places), and all of them come from StageLoad's own scenes:
 * no scene is loaded later in stage 11 (the one later scene a stage loads, the boss's scene $5E, is asked for only by stage 12's rush,
 * object/stage12_more.c).
 *
 * The old readers give a pointer; each table's domain is the arithmetic the callers do on it, which is here: a byte index as the
 * original's byte arithmetic gave it (a byte, a word table by twice the index in a byte, four bytes a row in a byte), or the values
 * the code bounds it to (a mask, a held row, a constant, a loop). Each count says which in a comment.
 */
#include "data/stage11_more_tables.h"
#include "data/stage11_tables.h"
#include "tablegen.h"

#define STAGE 11u

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, false, character, fill);
}

/* ---- printing ---- */

static unsigned word_at(const uint8_t *p)
{
    return (unsigned)(p[0] | p[1] << 8);
}

static void item(unsigned i, unsigned per_line)
{
    tg_print(i % per_line == 0 ? "\n        " : " ");
}

static void u8s(const char *field, const uint8_t *p, unsigned count)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        item(i, 16);
        tg_print("0x%02X,", p[i]);
    }
    tg_print("\n    },\n");
}

static void u16s(const char *field, const uint8_t *p, unsigned count)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        item(i, 8);
        tg_print("0x%04X,", word_at(p + 2u * i));
    }
    tg_print("\n    },\n");
}

static void i16s(const char *field, const uint8_t *p, unsigned count)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        item(i, 8);
        tg_print("%d,", (int)(int16_t)word_at(p + 2u * i));
    }
    tg_print("\n    },\n");
}

/* A table of bytes that are the high bytes of 8.8 speeds (their low byte 0 at every site that uses them: see src/object/stage11*.c):
   printed as the whole speeds. */
static void high_speeds(const char *field, const uint8_t *p, unsigned count)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        item(i, 8);
        tg_print("%d,", (int)(int16_t)(uint16_t)(p[i] << 8));
    }
    tg_print("\n    },\n");
}

/* Pairs of bytes that are the high bytes of an X and a Y speed: printed as the whole speeds. */
static void high_speed_pairs(const char *field, const uint8_t *p, unsigned count)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        item(i, 4);
        tg_print("{ %d, %d },", (int)(int16_t)(uint16_t)(p[2u * i] << 8), (int)(int16_t)(uint16_t)(p[2u * i + 1u] << 8));
    }
    tg_print("\n    },\n");
}

/* Rows of four bytes: a hitbox each. */
static void boxes(const char *field, const uint8_t *p, unsigned count)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        item(i, 4);
        tg_print("{ %u, %u, %u, %u },", p[4u * i], p[4u * i + 1u], p[4u * i + 2u], p[4u * i + 3u]);
    }
    tg_print("\n    },\n");
}

/* A hitbox by a frame: the row the first table gives by it, then that row's four bytes. */
static void boxes_by_row_table(const char *field, const uint8_t *rows, const uint8_t *table, unsigned count)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        const uint8_t *box = table + (uint8_t)((unsigned)rows[i] << 2);

        item(i, 4);
        tg_print("{ %u, %u, %u, %u },", box[0], box[1], box[2], box[3]);
    }
    tg_print("\n    },\n");
}

/* Pairs of words (a pair of speeds: X then Y). */
static void speed_pairs(const char *field, const uint8_t *p, unsigned count)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        item(i, 4);
        tg_print("{ %d, %d },", (int)(int16_t)word_at(p + 4u * i), (int)(int16_t)word_at(p + 4u * i + 2u));
    }
    tg_print("\n    },\n");
}

static void list_ref(const char *field, const char *name)
{
    tg_print("    .%s = %s,\n", field, name);
}

/* ---- stage11_data: stage11_tables.c's tables ---- */

#define BAT_LIST_ENTRIES 5u             /* the entries 0 to 4 of the bat's list words */

/* The bat's list numbers the code names (object/stage11_bat.c step_facing_player: 0, 2, 4 and 8, the offset into the words), as entries. */
static bool bat_entry_reached(unsigned entry)
{
    return entry == 0 || entry == 1 || entry == 2 || entry == 4;
}

#define FOLLOW_ROWS 0x14u               /* kind $2C: the row is held to $13 (object/stage11_misc.c) */
#define ARM_ROWS 0x23u                  /* the row is held to $22 */
#define SHIELD_ROWS 0x2Du               /* the frame less 1 is below $2D */

static void emit_stage11(void)
{
    char name[48];
    const uint8_t *p;

    for (unsigned entry = 0; entry < BAT_LIST_ENTRIES; entry++)
        if (bat_entry_reached(entry)) {
            snprintf(name, sizeof name, "bat_list_%u", entry);
            tg_frame_list(name, stage11_list_by_word(S11_BAT_LISTS, entry));
        }
    tg_frame_list("spin_list", stage11_bytes(S11_SPIN_LIST));
    tg_frame_list("launch_list", stage11_bytes(S11_LAUNCH_LIST));
    tg_frame_list("pass_list", stage11_bytes(S11_PASS_LIST));

    tg_print("\nconst Stage11Data stage11_data = {\n");
    tg_print("    .bat_lists = {");
    for (unsigned entry = 0; entry < BAT_LIST_ENTRIES; entry++)
        if (bat_entry_reached(entry))
            tg_print("\n        [%u] = bat_list_%u,", entry, entry);
    tg_print("\n    },\n");
    high_speeds("bat_charge_x", stage11_bytes(S11_BAT_CHARGE_X), 2);                  /* by facing, a byte */
    u8s("bat_state_by_distance", stage11_bytes(S11_BAT_STATE_BY_DISTANCE), 16); /* the low nibble of a sum */
    p = stage11_bytes(S11_BAT_PICK_SPEEDS);                                     /* a row of four: 16 rows (X low, X high, Y low, Y high) */
    tg_print("    .bat_pick_speeds = {");
    for (unsigned row = 0; row < 16u; row++) {
        item(row, 4);
        tg_print("{ %d, %d },", (int)(int16_t)word_at(p + 4u * row), (int)(int16_t)word_at(p + 4u * row + 2u));
    }
    tg_print("\n    },\n");
    i16s("bat_pulls", stage11_bytes(S11_BAT_PULLS), 2);                          /* by side & 1 */
    /* the walk's speeds are (high, low) by side & 1: the word's high byte first */
    p = stage11_bytes(S11_BAT_WALK_SPEEDS);
    tg_print("    .bat_walk_speeds = { %d, %d },\n", (int)(int16_t)(p[0] << 8 | p[1]), (int)(int16_t)(p[2] << 8 | p[3]));
    u8s("bat_walk_timers", stage11_bytes(S11_BAT_WALK_TIMERS), 8);               /* three random bits */
    p = stage11_bytes(S11_BAT_SIX_PIECES);                                       /* six pieces: the loop's count */
    tg_print("    .bat_pieces = {");
    for (unsigned i = 0; i < 6u; i++) {
        item(i, 2);
        tg_print("{ %u, %u, %d, %d },", p[4u * i], p[4u * i + 1u], (int)(int16_t)(uint16_t)(p[4u * i + 2u] << 8),
                 (int)(int16_t)(uint16_t)(p[4u * i + 3u] << 8));    /* the piece's speeds, whole (the bytes are their high bytes) */
    }
    tg_print("\n    },\n");
    boxes("follow_boxes", stage11_bytes(S11_FOLLOW_BOXES), FOLLOW_ROWS);
    u8s("fall_frames", stage11_bytes(S11_FALL_FRAMES), 5);                     /* by work_d, a byte */
    high_speeds("spin_speeds", stage11_bytes(S11_SPIN_SPEEDS), 2);                     /* by facing, a byte */
    list_ref("spin_list", "spin_list");
    /* the table's own rows: frames $2C to $33 (@routine 117F:780, rondoofblood stage0b_objects_c.c:2062-2064: "for each frame from $2C to $33"),
       $D966 to $D986; then the part the list's last two frames read, $D986 to $D98E, where FrameByStartArg1180's code begins (stage0b_objects_c.c:2142) */
    boxes("spin_boxes", stage11_bytes(S11_SPIN_BOXES), 8);
    boxes("spin_boxes_past", stage11_bytes(S11_SPIN_BOXES) + 4u * 8u, 2);   /* frames $34 and $35 of the list at $D7B2: A0 88 00 00 each */
    boxes("arm_boxes", stage11_bytes(S11_ARM_BOXES), ARM_ROWS);
    u8s("copy_rows", stage11_bytes(S11_COPY_ROWS), 0xF0u);
    i16s("launch_speeds", stage11_bytes(S11_LAUNCH_SPEEDS), 2);                  /* facing */
    list_ref("launch_list", "launch_list");
    list_ref("pass_list", "pass_list");
    boxes("shield_boxes", stage11_bytes(S11_SHIELD_BOXES), SHIELD_ROWS);
    tg_print("};\n");
}

TG_UNIT(tg_stage11, "stage11_data", "data/stage11_data.h", load, emit_stage11, false);

/* ---- stage11_more_data: stage11_more_tables.c's tables ---- */

#define M(t) stage11_more_bytes(S11M_##t)

#define GUARD_WALKS 4u                  /* the kinds of walk the code names: 0, 1, 2 and 3 (object/stage11_more_boss.c) */

static void flyer_and_bank_four(void)
{
    tg_frame_list("flyer_weave_list", M(FLYER_WEAVE_LIST));
    tg_frame_list("flyer_rise_list", M(FLYER_RISE_LIST));
    tg_frame_list("flyer_walk_list", M(FLYER_WALK_LIST));
    tg_frame_list("flyer_spit_list", M(FLYER_SPIT_LIST));
    tg_frame_list("flyer_fall_list", M(FLYER_FALL_LIST));
    /* The leaper's list (bank four $9346): four pairs and the end mark, so its count is 5. Only the leaper (kind $26,
       object/stage11_bank4.c) plays it, and plays nothing else while it is kind $26: it is put in an emptied slot (the stream's
       object_clear, stream.c:81, or object_find_free's, which object_clear empties), so its step starts at 0, goes on one a play and
       is set back at the end mark (pair 4); its knock-up sets it to 0 and the state to 3, which plays the flyer's fall list
       (stage11_flash_fall_then_remove). So the highest step it reaches is 4, the mark. */
    tg_frame_list("leaper_list", M(LEAPER_LIST));
}

static void emit_more_lists(void)
{
    char name[48];

    flyer_and_bank_four();
    for (unsigned side = 0; side < 2u; side++) {
        snprintf(name, sizeof name, "touch_list_%u", side);
        tg_frame_list(name, stage11_more_list_by_word(S11M_TOUCH_LISTS, side));    /* side & 1, set before state 3 */
        snprintf(name, sizeof name, "walker_list_%u", side);
        tg_frame_list(name, stage11_more_list_by_word(S11M_WALKER_LISTS, side));   /* walk_while_frame_changes(0 or 1) */
        snprintf(name, sizeof name, "guard_stomp_list_%u", side);
        tg_frame_list(name, stage11_more_list_by_word(S11M_GUARD_STOMP_LISTS, side)); /* the side's bit 1: 0 or 1 */
    }
    tg_frame_list("leap_list", M(LEAP_LIST));
    tg_frame_list("wave_list", M(WAVE_LIST));
    tg_frame_list("home_list", M(HOME_LIST));
    tg_frame_list("walker_step_list", M(WALKER_STEP_LIST));
    tg_frame_list("walker_crouch_list", M(WALKER_CROUCH_LIST));
    tg_frame_list("walker_land_list", M(WALKER_LAND_LIST));
    for (unsigned row = 0; row < GUARD_WALKS; row++) {
        snprintf(name, sizeof name, "guard_walk_list_%u", row);
        tg_frame_list(name, stage11_more_list_at(S11M_GUARD_ROWS, row * 4u));
    }
    tg_frame_list("guard_lunge_list", M(GUARD_LUNGE_LIST));
    tg_frame_list("guard_pace_list", M(GUARD_PACE_LIST));
    tg_frame_list("guard_strike_list", M(GUARD_STRIKE_LIST));
    tg_frame_list("guard_shed_list", M(GUARD_SHED_LIST));
    tg_frame_list("keeper_walk_list", M(KEEPER_WALK_LIST));
    tg_frame_list("keeper_cast_list_0", M(KEEPER_CAST_LIST_1));
    tg_frame_list("keeper_cast_list_1", M(KEEPER_CAST_LIST_2));
    tg_frame_list("keeper_cast_list_2", M(KEEPER_CAST_LIST_3));
    tg_frame_list("keeper_step_list", M(KEEPER_STEP_LIST));
    tg_frame_list("keeper_rise_list", M(KEEPER_RISE_LIST));
    tg_frame_list("boss_walk_list", M(BOSS_WALK_LIST));
    tg_frame_list("boss_charge_list", M(BOSS_CHARGE_LIST));
    tg_frame_list("boss_run_list", M(BOSS_RUN_LIST));
    tg_frame_list("boss_ram_list", M(BOSS_RAM_LIST));
    tg_frame_list("boss_throw_list", M(BOSS_THROW_LIST));
    tg_frame_list("boss_shed_list", M(BOSS_SHED_LIST));
}

static void emit_more(void)
{
    const uint8_t *p;

    emit_more_lists();
    tg_print("\nconst Stage11MoreData stage11_more_data = {\n");

    /* kind $25: the flyer */
    u8s("flyer_waits", M(FLYER_WAITS), 4);                                      /* two random bits */
    p = M(FLYER_EDGE_X);                                                        /* row 0, $10 or $20 plus three random bits doubled */
    tg_print("    .flyer_edge_x = {");
    for (unsigned row = 0; row < 3u; row++) {
        tg_print("\n        {");
        for (unsigned i = 0; i < 8u; i++)
            tg_print(" 0x%04X,", word_at(p + 0x10u * row + 2u * i));
        tg_print(" },");
    }
    tg_print("\n    },\n");
    u8s("flyer_edge_y", M(FLYER_EDGE_Y), 4);
    u16s("flyer_weave_waits", M(FLYER_WEAVE_WAITS), 8);                         /* a random byte & $0E, as a byte offset */
    list_ref("flyer_weave_list", "flyer_weave_list");
    list_ref("flyer_rise_list", "flyer_rise_list");
    list_ref("flyer_walk_list", "flyer_walk_list");
    i16s("flyer_walk_speeds", M(FLYER_WALK_SPEEDS), 2);                         /* facing */
    u8s("flyer_choices", M(FLYER_CHOICES), 16);                                 /* a random byte's high nibble */
    i16s("flyer_facing_speeds", M(FLYER_FACING_SPEEDS), 2);
    list_ref("flyer_spit_list", "flyer_spit_list");
    i16s("flyer_bounce_speeds", M(FLYER_BOUNCE_SPEEDS), 2);                     /* bounces below 2 */
    i16s("flyer_slide_steps", M(FLYER_SLIDE_STEPS), 2);
    list_ref("flyer_fall_list", "flyer_fall_list");

    /* kinds $26 and $28: the stage's bank four */
    u8s("thrower_pieces", M(THROWER_PIECES), 8);                                /* the low three bits of a count */
    u8s("thrower_waits", M(THROWER_WAITS), 2);                                  /* start arguments 2 and 3 only reach the throw */
    p = M(LEAPER_STARTS);                                                       /* the low bit of the angle: two rows (X speed, X place) */
    tg_print("    .leaper_starts = {");
    for (unsigned i = 0; i < 2u; i++)
        tg_print("\n        { %d, 0x%04X },", (int)(int16_t)word_at(p + 4u * i), word_at(p + 4u * i + 2u));
    tg_print("\n    },\n");
    u8s("leaper_y", M(LEAPER_Y), 4);
    list_ref("leaper_list", "leaper_list");
    speed_pairs("leaper_leaps", M(LEAPER_LEAPS), 8);                            /* three random bits */

    /* kind $29: the carrier (a start argument 0 to 7 and a direction 0 or 1) */
    u16s("carrier_ranges", M(CARRIER_RANGES), 8);                               /* $B112 to $B122: the code begins at $B132 after the paces */
    u16s("carrier_paces", M(CARRIER_PACES), 8);
    u16s("carrier_targets", M(CARRIER_TARGETS), 2);
    i16s("carrier_steps", M(CARRIER_STEPS), 2);

    /* kind $3A: its side, 0 or 1 */
    tg_print("    .touch_lists = { touch_list_0, touch_list_1, },\n");

    /* kind $32 */
    i16s("leap_speeds", M(LEAP_SPEEDS), 3);                                     /* the kind 0 to 2 */
    i16s("leap_reaches", M(LEAP_REACHES), 8);                                   /* a distance (a byte) over 32 */
    high_speed_pairs("leap_steps", M(LEAP_SPEEDS_HIGH), 3);
    list_ref("leap_list", "leap_list");
    p = M(LEAP_ACCEL);                                                          /* rows of (step word, target word), four bytes a row in a byte */
    tg_print("    .leap_accels = {");
    for (unsigned row = 0; row < 2u; row++) {
        item(row, 4);
        tg_print("{ %d, 0x%04X },", (int)(int16_t)word_at(p + 4u * row), word_at(p + 4u * row + 2u));
    }
    tg_print("\n    },\n");

    /* kinds $33 and $35 */
    high_speeds("held_speeds", M(HELD_SPEEDS), 2);
    i16s("arm_speeds", M(ARM_SPEEDS), 2);

    /* kinds $38, $3C, $3E */
    list_ref("wave_list", "wave_list");
    u8s("piece_waits", M(PIECE_WAITS), 6);                                      /* the six pieces: the loop's count */
    list_ref("home_list", "home_list");
    u8s("segment_frames", M(SEGMENT_FRAMES), 6);                                /* by its number 0 to 5 */
    u16s("segment_rates", M(SEGMENT_RATES), 4);                                 /* the low two bits of its rate */

    /* kind $2B: the walker */
    u8s("walker_faces", M(WALKER_FACES), 8);                                    /* by its state 0 to 7 */
    tg_print("    .walker_lists = { walker_list_0, walker_list_1, },\n");
    high_speeds("walker_speeds", M(WALKER_SPEEDS), 2);
    high_speeds("walker_hop_speeds", M(WALKER_HOP_SPEEDS), 2);
    u8s("walker_counts", M(WALKER_COUNTS), 4);
    high_speeds("walker_step_speeds", M(WALKER_STEP_SPEEDS), 2);
    list_ref("walker_step_list", "walker_step_list");
    i16s("walker_leaps", M(WALKER_LEAPS), 8);                                   /* a distance (a byte) over 32 */
    list_ref("walker_crouch_list", "walker_crouch_list");
    list_ref("walker_land_list", "walker_land_list");
    i16s("walker_side_speeds", M(WALKER_SIDE_SPEEDS), 2);                       /* the player's side & 1 */
    p = M(WALKER_PIECES);                                                       /* eight rows of six (picture, life, X high, X low, Y high, Y low) */
    tg_print("    .walker_pieces = {");
    for (unsigned i = 0; i < 8u; i++) {
        const uint8_t *row = p + 6u * i;

        tg_print("\n        { %u, %u, %d, %d },", row[0], row[1], (int)(int16_t)(row[2] << 8 | row[3]), (int)(int16_t)(row[4] << 8 | row[5]));
    }
    tg_print("\n    },\n");
    boxes_by_row_table("walker_boxes", M(WALKER_BOX_ROWS), M(WALKER_BOXES), 25u);   /* frames $29 to $41: the 25 row bytes $C2B9 to $C2D2 */

    /* kind $2F: the guard */
    u8s("guard_faces", M(GUARD_FACES), 12);                                      /* by its state 0 to $0B */
    tg_print("    .guard_walks = {");
    for (unsigned row = 0; row < GUARD_WALKS; row++)
        tg_print("\n        { guard_walk_list_%u, %d },", row, (int)(int16_t)word_at(M(GUARD_ROWS) + row * 4u + 2u));
    tg_print("\n    },\n");
    tg_print("    .guard_next_states = {");                                      /* the pick the low three bits of its picks give, as the state it is */
    for (unsigned i = 0; i < 8u; i++)
        tg_print(" 0x%02X,", M(GUARD_STATES)[M(GUARD_PICKS)[i]]);
    tg_print(" },\n");
    u8s("guard_waits", M(GUARD_WAITS), 4);
    high_speeds("guard_lunges", M(GUARD_LUNGES), 2);
    list_ref("guard_lunge_list", "guard_lunge_list");
    u8s("guard_stomp_waits", M(GUARD_STOMP_WAITS), 4);
    tg_print("    .guard_stomp_lists = { guard_stomp_list_0, guard_stomp_list_1, },\n");
    list_ref("guard_pace_list", "guard_pace_list");
    i16s("guard_strike_speeds", M(GUARD_STRIKE_SPEEDS), 4);
    list_ref("guard_strike_list", "guard_strike_list");
    list_ref("guard_shed_list", "guard_shed_list");
    u8s("guard_shed_counts", M(GUARD_SHED_COUNTS), 8);
    high_speed_pairs("guard_shed_speeds", M(GUARD_SHED_SPEEDS), 8);

    /* kind $31: the keeper */
    u8s("keeper_faces", M(KEEPER_FACES), 6);                                     /* by its state 0 to 5 */
    high_speed_pairs("keeper_hold_offsets", M(KEEPER_HOLD_OFFSETS), 23);          /* frames $42 to $58: the pairs $C95B to $C989, where code begins */
    i16s("keeper_walk_speeds", M(KEEPER_WALK_SPEEDS), 2);
    list_ref("keeper_walk_list", "keeper_walk_list");
    u8s("keeper_waits", M(KEEPER_WAITS), 8);
    u8s("keeper_cycles", M(KEEPER_CYCLES), 48);                                /* three rows of 16: start arguments 0 to 2, $C638 to $C668 */
    tg_print("    .keeper_cast_lists = { keeper_cast_list_0, keeper_cast_list_1, keeper_cast_list_2, },\n");
    list_ref("keeper_step_list", "keeper_step_list");
    i16s("keeper_step_speeds", M(KEEPER_STEP_SPEEDS), 2);
    i16s("keeper_hops", M(KEEPER_HOPS), 7);
    list_ref("keeper_rise_list", "keeper_rise_list");
    u8s("keeper_throw_counts", M(KEEPER_THROW_COUNTS), 8);
    high_speed_pairs("keeper_throw_speeds", M(KEEPER_THROW_SPEEDS), 8);

    /* kind $34: the boss */
    u8s("boss_faces", M(BOSS_FACES), 6);                                        /* by its state 0 to 5 */
    boxes_by_row_table("boss_boxes", M(BOSS_BOX_ROWS), M(BOSS_BOXES), 43u);        /* frames 2 to $2C: the 43 row bytes $D2FD to $D328, where code begins */
    high_speed_pairs("boss_hold_offsets", M(BOSS_HOLD_OFFSETS), 37);              /* frames 2 to $26: the pairs $D810 to $D85A, where code begins */
    u8s("boss_cycles", M(BOSS_CYCLE), 8);
    high_speeds("boss_dash_speeds", M(BOSS_DASH_SPEEDS), 2);
    list_ref("boss_walk_list", "boss_walk_list");
    list_ref("boss_charge_list", "boss_charge_list");
    high_speeds("boss_charge_speeds", M(BOSS_CHARGE_SPEEDS), 2);
    list_ref("boss_run_list", "boss_run_list");
    high_speeds("boss_run_speeds", M(BOSS_RUN_SPEEDS), 2);
    high_speeds("boss_ram_speeds", M(BOSS_RAM_SPEEDS), 2);
    list_ref("boss_ram_list", "boss_ram_list");
    list_ref("boss_throw_list", "boss_throw_list");
    u8s("boss_waits", M(BOSS_WAITS), 4);
    list_ref("boss_shed_list", "boss_shed_list");
    u8s("boss_shed_counts", M(BOSS_SHED_COUNTS), 8);
    high_speed_pairs("boss_shed_speeds", M(BOSS_SHED_SPEEDS), 8);
    tg_print("};\n");
}

TG_UNIT(tg_stage11_more, "stage11_more_data", "data/stage11_data.h", load, emit_more, false);
