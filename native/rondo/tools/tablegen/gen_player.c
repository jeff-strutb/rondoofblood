/*
 * gen_player.c: Richter's tables (src/data/player_data.h), read with the extraction readers (read/data/player_tables.c).
 *
 * Context: none of the banks. The old reader loads the player overlay itself, from the assets: the first read of scene 0's
 * script (eight sectors, run at $A000 to $DFFF), whatever character plays and whatever the banks hold. So load() loads nothing
 * and the unit's text cannot differ by character or by fill.
 *
 * Every array's length is the domain of its readers' callers (src/player/player_*.c), the reason beside each below and in
 * player_data.h. Where a length depends on the values of other tables the unit works it out from them and stops if it is not
 * the length the header gives.
 */
#include "data/player_tables.h"
#include "tablegen.h"

static void load(unsigned character, uint8_t fill)
{
    (void)character;
    (void)fill;
}

/* ---- the tables, by the type each holds: field, enum (the extraction reader's), length ---- */

/* unsigned bytes: frames, animations, states, ids, pad masks, flags, hearts */
#define U8_TABLES(X) \
    X(foot_y_by_state, PT_FOOT_Y_BY_STATE, 13) \
    X(hit_invulnerable_frames, PT_HIT_INVULNERABLE_FRAMES, 8) \
    X(attack_animations, PT_ATTACK_ANIMATIONS, ATTACK_KINDS) \
    X(air_step3_frames, PT_AIR_STEP3_FRAMES, 2) \
    X(air_step3_animations, PT_AIR_STEP3_ANIMATIONS, 9) \
    X(air_attack_animations, PT_AIR_ATTACK_ANIMATIONS, ATTACK_KINDS) \
    X(land_attack_animations, PT_LAND_ATTACK_ANIMATIONS, ATTACK_KINDS) \
    X(climb_land_attack_animations, PT_CLIMB_LAND_ATTACK_ANIMATIONS, 2 * ATTACK_KINDS) \
    X(climb_land_states, PT_CLIMB_LAND_STATES, 4) \
    X(climb_land_frames, PT_CLIMB_LAND_FRAMES, 4) \
    X(climb_land_animations, PT_CLIMB_LAND_ANIMATIONS, 4) \
    X(crash_frames, PT_CRASH_FRAMES, 4 + ATTACK_KINDS) \
    X(climb_pad_on, PT_CLIMB_PAD_ON, 4) \
    X(climb_pad_on_across, PT_CLIMB_PAD_ON_ACROSS, 4) \
    X(climb_pad_on_up_down, PT_CLIMB_PAD_ON_UP_DOWN, 4) \
    X(climb_pad_back, PT_CLIMB_PAD_BACK, 4) \
    X(climb_pad_back_across, PT_CLIMB_PAD_BACK_ACROSS, 4) \
    X(climb_pad_back_up_down, PT_CLIMB_PAD_BACK_UP_DOWN, 4) \
    X(climb_back_animations, PT_CLIMB_BACK_ANIMATIONS, 4) \
    X(climb_back_frames, PT_CLIMB_BACK_FRAMES, 4) \
    X(climb_back_facings, PT_CLIMB_BACK_FACINGS, 4) \
    X(climb_back_states, PT_CLIMB_BACK_STATES, 4) \
    X(climb_animations, PT_CLIMB_ANIMATIONS, 4) \
    X(climb_reach_facings, PT_CLIMB_REACH_FACINGS, 2) \
    X(climb_pull_pads, PT_CLIMB_PULL_PADS, 2) \
    X(crash_end_frames, PT_CRASH_END_FRAMES, 2) \
    X(crash_end_animations, PT_CRASH_END_ANIMATIONS, 2) \
    X(climb_steps_hurt_as_standing, PT_CLIMB_STEPS_HURT_AS_STANDING, 6) \
    X(hurt_from_air_states, PT_HURT_FROM_AIR_STATES, 13) \
    X(hurt_resume_frames, PT_HURT_RESUME_FRAMES, 2) \
    X(turn_states, PT_TURN_STATES, 13) \
    X(invincible_scripts, PT_INVINCIBLE_SCRIPTS, 6) \
    X(invincible_marks, PT_INVINCIBLE_MARKS, 6) \
    X(item_crash_lists, PT_ITEM_CRASH_LISTS, 9) \
    X(item_crash_scripts, PT_ITEM_CRASH_SCRIPTS, 9) \
    X(item_use_lists, PT_ITEM_USE_LISTS, 9) \
    X(item_use_scripts, PT_ITEM_USE_SCRIPTS, 9) \
    X(item_attacks, PT_ITEM_ATTACKS, 9) \
    X(wall_push_bits, PT_WALL_PUSH_BITS, 2) \
    X(animation_sounds, PT_ANIMATION_SOUNDS, 122) \
    X(animation_hitbox_index, PT_ANIMATION_HITBOX_INDEX, 124) \
    X(whip_animations, PT_WHIP_ANIMATIONS, 13) \
    X(flash_flags, PT_FLASH_FLAGS, 12) \
    X(frame_hitboxes, PT_FRAME_HITBOXES, 146)

/* signed bytes: pixel offsets and steps (the original's byte holds them as two's complement) */
#define I8_TABLES(X) \
    X(ledge_nudge, PT_LEDGE_NUDGE, 2) \
    X(ledge_nudge_b, PT_LEDGE_NUDGE_B, 2) \
    X(climb_land_steps_right, PT_CLIMB_LAND_STEPS_RIGHT, 8) \
    X(climb_land_steps_left, PT_CLIMB_LAND_STEPS_LEFT, 8) \
    X(climb_pull_steps, PT_CLIMB_PULL_STEPS, 2) \
    X(column_offsets, PT_COLUMN_OFFSETS, 10) \
    X(wall_reach, PT_WALL_REACH, 2) \
    X(death_piece_x_offset, PT_DEATH_PIECE_X_OFFSET, 16) \
    X(death_piece_y_offset, PT_DEATH_PIECE_Y_OFFSET, 16) \
    X(companion_place_y, PT_COMPANION_PLACE_Y, 4) \
    X(companion_place_x, PT_COMPANION_PLACE_X, 4)

/* The item costs: the original's packed decimal bytes, held here as the numbers they are (hearts are a native number) */
#define COST_TABLES(X) \
    X(item_costs, PT_ITEM_COSTS, 9) \
    X(item_third_costs, PT_ITEM_THIRD_COSTS, 9) \
    X(item_second_costs, PT_ITEM_SECOND_COSTS, 9) \
    X(item_use_costs, PT_ITEM_USE_COSTS, 9)

/* signed 16-bit speeds (8.8): the original's words */
#define I16_TABLES(X) \
    X(walk_speeds, PT_WALK_SPEEDS, 2) \
    X(backstep_speeds, PT_BACKSTEP_SPEEDS, 2) \
    X(jump_speeds, PT_JUMP_SPEEDS, 2) \
    X(knock_speeds, PT_KNOCK_SPEEDS, 2) \
    X(fall_drift_speeds, PT_FALL_DRIFT_SPEEDS, 2) \
    X(air_turn_speeds, PT_AIR_TURN_SPEEDS, 2) \
    X(throw_speeds_x, PT_THROW_SPEEDS_X, 2) \
    X(thrown_land_speeds_x, PT_THROWN_LAND_SPEEDS_X, 2) \
    X(knock_speeds_x, PT_KNOCK_SPEEDS_X, 2) \
    X(leap_speeds, PT_LEAP_SPEEDS, 2) \
    X(object_speeds_y, PT_OBJECT_SPEEDS_Y, 9) \
    X(object_speeds_x, PT_OBJECT_SPEEDS_X, 8) \
    X(death_piece_x_speed, PT_DEATH_PIECE_X_SPEED, 16)

/* The wall lift: the original's low-byte and high-byte tables (PT_WALL_LIFT, PT_WALL_LIFT_HIGH), held as one signed 16-bit lift by column */
static int16_t i16_wall_lifts(unsigned i) { return (int16_t)(player_table8(PT_WALL_LIFT_HIGH, i) << 8 | player_table8(PT_WALL_LIFT, i)); }

/* The death pieces' Y speeds: the original's byte table holds each speed's low byte, the high byte is always $FF (flung up): held as
   the one negative 16-bit speed (RichterDeathPieceStart wrote $FF high and the table byte low) */
static int16_t i16_death_piece_y_speed(unsigned i) { return (int16_t)(0xFF00u | player_table8(PT_DEATH_PIECE_Y_SPEED, i)); }

/* The climb's step speeds: the original's byte is the speed's whole part in pixels (two's complement), its fraction 0 (RichterClimbStepSpeed
   wrote it as the high byte of the 8.8 speed, the low byte 0): held as the 8.8 speed, whole part times 256 */
static int16_t i16_climb_step_speeds(unsigned i) { return (int16_t)((int8_t)player_table8(PT_CLIMB_STEP_SPEEDS, i) * 256); }

/* The lengths the header gives that are worked out from other tables (checked in emit): */
#define ATTACK_KINDS 4u                 /* 0 (the whip) and the item attack table's values 0 to 3 */
#define PROBE_BYTES 8u                  /* the offsets 0, 2, 4 and 6, each a pair (player_read_at_offset reads offset and offset + 1) */
#define PROBES 4u                       /* those four pairs, held as four records */
#define ANIMATION_HITBOXES 12u          /* PLAYER_ANIMATION_HITBOXES: the numbers the animation hitbox index table gives, 0 to 11 */
#define OBJECT_HITBOXES 31u             /* PLAYER_OBJECT_HITBOXES: the numbers the frame hitbox table gives, 0 to 30 */
#define ITEMS 9u                        /* item_in_hand 0 to 8 */
#define CLIMB_FIRST_STATE 5u            /* the climb's states are 5 to 8 */
#define CLIMB_LAST_STATE 8u

#define DEFINE_U8(field, pt, count) static uint8_t u8_##field(unsigned i) { return player_table8(pt, i); }
#define DEFINE_I8(field, pt, count) static int8_t i8_##field(unsigned i) { return (int8_t)player_table8(pt, i); }
#define DEFINE_I16(field, pt, count) static int16_t i16_##field(unsigned i) { return (int16_t)player_table16(pt, i); }
static uint8_t decimal_cost(uint8_t bcd)
{
    if ((bcd & 0x0Fu) > 9u || (bcd >> 4) > 9u)
        tg_fail("an item cost byte $%02X is not packed decimal", bcd);
    return (uint8_t)((bcd >> 4) * 10u + (bcd & 0x0Fu));
}
#define DEFINE_COST(field, pt, count) static uint8_t u8_##field(unsigned i) { return decimal_cost(player_table8(pt, i)); }
U8_TABLES(DEFINE_U8)
I8_TABLES(DEFINE_I8)
COST_TABLES(DEFINE_COST)
I16_TABLES(DEFINE_I16)

/* The charge pads' table: the pads by facing (bytes 0, 1), then the charged whip's colours (the bytes from 2 on) */
static uint8_t u8_charge_pads(unsigned i) { return player_table8(PT_CHARGE_PADS, i); }
static uint8_t u8_charge_colours(unsigned i) { return player_table8(PT_CHARGE_PADS, 2u + i); }

/* The low climb's probe: the original's byte offset into the probe pairs (0 or 2), held as the pair's number (0 or 1) */
static uint8_t u8_climb_low_probes(unsigned i)
{
    unsigned offset = player_table8(PT_CLIMB_LOW_OFFSETS, i);

    if (offset % 2u != 0)
        tg_fail("a climb probe offset %u is not at a pair", offset);
    return (uint8_t)(offset / 2u);
}

/* ---- the animations the game starts ---- */
#define PLAYER_ANIMATIONS_MAX 256u      /* an animation number is a byte (ANIMATION(o)) */
static bool started[PLAYER_ANIMATIONS_MAX];

#define start(animation) started[(uint8_t)(animation)] = true

/* The animation numbers the player's code starts (player_animation_set, ANIMATION(o) = ..., player_attack_with_animation, in
   src/player/player_*.c: nothing outside it starts one; stage_flow starts 0). Constants first, then the tables' values. */
static void started_animations(void)
{
    /* player_moves.c: ANIM_WALK 0, STAND 1, AIR_MOVING 2, AIR $0A, CROUCH $0C, FALL $10, KNOCK $31, CRASH_FIVE $2A, HURT_AIR $23, LEDGE_CRASH_A $2B and _B $2C */
    static const uint8_t moves[] = { 0x00, 0x01, 0x02, 0x0A, 0x0C, 0x10, 0x31, 0x2A, 0x23, 0x2B, 0x2C };
    /* player_stand.c: ANIM_WALK 0, WALK_BACK $32, CROUCH_ATTACK 6, RISE $0D, ATTACK_CROUCH_ANIMATION 6, ATTACK_STAND_ANIMATION 3 */
    static const uint8_t stand[] = { 0x00, 0x32, 0x06, 0x0D, 0x03 };
    /* player_air.c: ANIMATION_CROUCH_ATTACK_LAND 6, ANIMATION_LAND_CROUCH 7; player_hurt.c: ANIM_DOWN $1E, THROWN $1F,
       THROWN_LAND_STOPPED $20, THROWN_LAND $21; player_climb.c: HIGH_REACH 8, PULL_UP 4; player_start.c: LEAP $22 */
    static const uint8_t others[] = { 0x06, 0x07, 0x1E, 0x1F, 0x20, 0x21, 0x08, 0x04, 0x22 };

    for (unsigned i = 0; i < sizeof moves; i++)
        start(moves[i]);
    for (unsigned i = 0; i < sizeof stand; i++)
        start(stand[i]);
    for (unsigned i = 0; i < sizeof others; i++)
        start(others[i]);
    start(0);                           /* stage_flow.c: stage_player_animation_set(0) */
    /* The tables that give an animation (the counts are the tables' lengths above): */
    for (unsigned i = 0; i < ATTACK_KINDS; i++) {
        start(player_table8(PT_ATTACK_ANIMATIONS, i));          /* player_stand.c player_attack */
        start(player_table8(PT_AIR_ATTACK_ANIMATIONS, i));      /* player_air.c player_air_attack, player_fall_attacking */
        start(player_table8(PT_LAND_ATTACK_ANIMATIONS, i));     /* player_air.c */
    }
    for (unsigned i = 0; i < 2u * ATTACK_KINDS; i++)
        start(player_table8(PT_CLIMB_LAND_ATTACK_ANIMATIONS, i));   /* player_air.c climb_land_attacking */
    for (unsigned i = 0; i < 4u + ATTACK_KINDS; i++)
        start(player_table8(PT_CRASH_FRAMES, i));               /* player_moves.c player_crash_frame, given as an animation */
    for (unsigned i = 0; i < 4u; i++) {
        start(player_table8(PT_CLIMB_LAND_ANIMATIONS, i));      /* player_air.c climb_land_set */
        start(player_table8(PT_CLIMB_BACK_ANIMATIONS, i));      /* player_climb.c climb_back */
        start(player_table8(PT_CLIMB_ANIMATIONS, i));           /* player_climb.c climb_on: the table's, or the next ((animation + 1) & 1 added) */
        start(player_table8(PT_CLIMB_ANIMATIONS, i) + 1u);
    }
    for (unsigned i = 0; i < 2u; i++)
        start(player_table8(PT_CRASH_END_ANIMATIONS, i));       /* player_moves.c player_end_item_crash */
    for (unsigned i = 0; i < ITEMS; i++)
        start(player_table8(PT_AIR_STEP3_ANIMATIONS, i));       /* player_air.c: by item in hand */
}

/* A list as the walk reads it (player_input.c read_entry, object_util's likewise): steps of (hold, frame) to and with the first
   whose hold is $FF (stops) or $FE (starts over). The step's index is a byte (ANIMATION_AT), so up to 256 steps. */
#define LIST_STEPS_MAX 256u
static unsigned list_steps(const uint8_t *bytes)
{
    for (unsigned n = 0; n < LIST_STEPS_MAX; n++)
        if (bytes[2u * n] >= 0xFEu)
            return n + 1u;
    tg_fail("an animation list has no end mark within %u steps", LIST_STEPS_MAX);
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
        tg_fail("%s list %u's 128 steps run past the player overlay", "an animation", animation);
}

static void lists(void)
{
    for (unsigned a = 0; a < PLAYER_ANIMATIONS_MAX; a++) {
        const uint8_t *bytes;
        unsigned n;

        if (!started[a])
            continue;
        bytes = player_animation_list(a);
        n = list_steps(bytes);                  /* checks the list has its end mark */
        (void)n;
        window_check(bytes, a);
        tg_print("static const PlayerAnimStep animation_%02X[] = {", a);
        for (unsigned i = 0; i < ANIMATION_STEPS; i++)
            tg_print("%s{ 0x%02X, 0x%02X },", i % 8 == 0 ? "\n    " : " ", bytes[2u * i], bytes[2u * i + 1u]);
        tg_print("\n};\n");
    }
}

/* The domains the header gives from other tables: checked here. */
static void check_domains(void)
{
    unsigned max_attack = 0, probe_max = 0;

    /* attack kind: 0, or the item attack table's value for an item in hand, 0 to 8 */
    for (unsigned item = 0; item < ITEMS; item++)
        if (player_table8(PT_ITEM_ATTACKS, item) > max_attack)
            max_attack = player_table8(PT_ITEM_ATTACKS, item);
    if (max_attack + 1u != ATTACK_KINDS)
        tg_fail("the item attacks reach kind %u, the header says %u kinds", max_attack, ATTACK_KINDS);
    /* the climb states a landing sets and a turn back gives: 5 to 8, so (state less 5) >> 1 is 0 or 1 and the way 0 to 3 */
    for (unsigned i = 0; i < 4u; i++) {
        unsigned land = player_table8(PT_CLIMB_LAND_STATES, i), back = player_table8(PT_CLIMB_BACK_STATES, i);

        if (land < CLIMB_FIRST_STATE || land > CLIMB_LAST_STATE || back < CLIMB_FIRST_STATE || back > CLIMB_LAST_STATE)
            tg_fail("a climb state of the tables is outside 5 to 8");
    }
    /* the facings the climb tables write */
    for (unsigned i = 0; i < 4u; i++)
        if (player_table8(PT_CLIMB_BACK_FACINGS, i) > 1u)
            tg_fail("a climb back facing is not 0 or 1");
    for (unsigned i = 0; i < 2u; i++)
        if (player_table8(PT_CLIMB_REACH_FACINGS, i) > 1u)
            tg_fail("a climb reach facing is not 0 or 1");
    /* the item in hand's writers: 0 and the item change table, which the header gives as 2 to 8 */
    /* player_read_at_offset: the low climb's offsets (by way 0, 1), and (way << 1) + 4 for the high climb's way 0, 1 */
    for (unsigned way = 0; way < 2u; way++) {
        unsigned low = player_table8(PT_CLIMB_LOW_OFFSETS, way), high = (way << 1) + 4u;

        if (low > probe_max)
            probe_max = low;
        if (high > probe_max)
            probe_max = high;
    }
    if (probe_max + 2u != PROBE_BYTES)
        tg_fail("the probe offsets reach byte %u, the header says %u bytes", probe_max + 1u, PROBE_BYTES);
}

/* The hitbox tables' own entries are those the game reads (player_data.h): the animation hitbox index table gives numbers 0 to 11 and the
   frame hitbox table 0 to 30 (the kind $0D pieces' own hitbox numbers, 17 to 20, are inside it). */
static void check_hitboxes(void)
{
    for (unsigned i = 0; i < 124u; i++)
        if (player_table8(PT_ANIMATION_HITBOX_INDEX, i) >= ANIMATION_HITBOXES)
            tg_fail("the animation hitbox index %u gives hitbox %u, past the table's %u", i, (unsigned)player_table8(PT_ANIMATION_HITBOX_INDEX, i),
                    ANIMATION_HITBOXES);
    for (unsigned i = 0; i < 146u; i++)
        if (player_table8(PT_FRAME_HITBOXES, i) >= OBJECT_HITBOXES)
            tg_fail("the frame hitbox %u gives hitbox %u, past the table's %u", i, (unsigned)player_table8(PT_FRAME_HITBOXES, i), OBJECT_HITBOXES);
}

static void check_length(const char *field, unsigned count)
{
    tg_print("_Static_assert(sizeof player_data.%s / sizeof player_data.%s[0] == %u, \"%s\");\n", field, field, count, field);
}

/* The probe pairs: each pair's across (signed) and down (unsigned) as one record; the pair's number is its byte offset halved */
static void emit_probes(void)
{
    tg_print("    .probe_offsets = {");
    for (unsigned r = 0; r < PROBES; r++)
        tg_print("\n        { %d, %u },", (int)(int8_t)player_table8(PT_PROBE_OFFSETS, 2u * r), (unsigned)player_table8(PT_PROBE_OFFSETS, 2u * r + 1u));
    tg_print("\n    },\n");
}

/* A table of hitboxes: four bytes each, the centre's X and Y offsets (signed) and the half width and half height */
static void emit_hitboxes(const char *field, PlayerTable table, unsigned count)
{
    tg_print("    .%s = {", field);
    for (unsigned r = 0; r < count; r++)
        tg_print("\n        { %d, %d, %u, %u },", (int)(int8_t)player_table8(table, 4u * r), (int)(int8_t)player_table8(table, 4u * r + 1u),
                 (unsigned)player_table8(table, 4u * r + 2u), (unsigned)player_table8(table, 4u * r + 3u));
    tg_print("\n    },\n");
}

static void emit(void)
{
    for (unsigned i = 0; i < PLAYER_ANIMATIONS_MAX; i++)
        started[i] = false;
    check_domains();
    check_hitboxes();
    started_animations();
    lists();
    tg_print("\nstatic const PlayerAnimEntry animations[] = {");
    for (unsigned a = 0; a < PLAYER_ANIMATIONS_MAX; a++)
        if (started[a])
            tg_print("\n    { 0x%02X, { animation_%02X, sizeof animation_%02X / sizeof animation_%02X[0] } },", a, a, a, a);
    tg_print("\n};\n");
    tg_print("\nconst PlayerData player_data = {\n");
#define EMIT_U8(field, pt, count) tg_u8_array(#field, count, u8_##field);
#define EMIT_I8(field, pt, count) tg_i8_array(#field, count, i8_##field);
#define EMIT_I16(field, pt, count) tg_i16_array(#field, count, i16_##field);
    U8_TABLES(EMIT_U8)
    COST_TABLES(EMIT_U8)
    I8_TABLES(EMIT_I8)
    I16_TABLES(EMIT_I16)
    tg_u8_array("charge_pads", 2, u8_charge_pads);
    tg_u8_array("charge_colours", 12, u8_charge_colours);
    tg_u8_array("climb_low_probes", 2, u8_climb_low_probes);
    tg_i16_array("climb_step_speeds", 8, i16_climb_step_speeds);
    tg_i16_array("wall_lifts", 6, i16_wall_lifts);
    tg_i16_array("death_piece_y_speed", 16, i16_death_piece_y_speed);
    emit_probes();
    emit_hitboxes("animation_hitbox", PT_ANIMATION_HITBOX, ANIMATION_HITBOXES);
    emit_hitboxes("object_hitboxes", PT_OBJECT_HITBOXES, OBJECT_HITBOXES);
    tg_print("    .animations = animations,\n    .animation_count = sizeof animations / sizeof animations[0],\n};\n");
    /* the header's lengths are these */
#define CHECK(field, pt, count) check_length(#field, count);
    U8_TABLES(CHECK)
    COST_TABLES(CHECK)
    I8_TABLES(CHECK)
    I16_TABLES(CHECK)
    check_length("charge_pads", 2);
    check_length("charge_colours", 12);
    check_length("climb_low_probes", 2);
    check_length("climb_step_speeds", 8);
    check_length("wall_lifts", 6);
    check_length("death_piece_y_speed", 16);
    check_length("probe_offsets", PROBES);
    check_length("animation_hitbox", ANIMATION_HITBOXES);
    check_length("object_hitboxes", OBJECT_HITBOXES);
}

TG_UNIT(tg_player, "player_data", "data/player_data.h", load, emit, false);
