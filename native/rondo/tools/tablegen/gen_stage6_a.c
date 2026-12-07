/*
 * gen_stage6_a.c: zStage 6's first part of the objects' tables (src/data/stage6_a_data.h), read in stage 6's context (StageLoad of
 * stage 6, the route object/loop.c objects_stage_bind binds stage6_objects for) with the extraction readers
 * (read/data/stage6_a_tables.c). The objects' overlay is read in by StageLoad's scenes (banks 8 and 9) and no scene loaded later in
 * stage 6 writes them: the only later scene that does is the boss scene (system/stage_modes.c, EVENT_BOSS, g.mode_events bit 0),
 * which only object/stage12_more.c sets, so stage 6 loads nothing after StageLoad.
 *
 * Domains (every index the code gives):
 *  - a reader that masks, or whose original indexed in a byte, is the whole range of that arithmetic;
 *  - a uint8_t start argument, frame, state or pick that no table or mask bounds is 256 entries (the type's range);
 *  - the rest are bounded by the callers (object/stage6_a*.c, stage6_b_*.c): a mask, a constant, or a field whose writers were
 *    read, each said at its array below.
 */
#include "data/stage6_a_tables.h"
#include "tablegen.h"

#define KIND_FLAME_FALL 0x31u           /* kind $31: object/stage6_b_state.c stage6_kind_31 plays the fall list and the flight speeds */
#define SPAWNED_PICK 0u                 /* a flame or shard started from the stage's list or with a cleared slot: pick 0 */
#define FLAME_FOLLOW_PICK 1u            /* stage6_move_and_spawn_kind_33 starts the kind $33 it follows with pick 1 */
#define PICKS 3u                        /* STAGE6_A_THROW_PICKS */
#define THROW_REPEATS 12u               /* STAGE6_A_THROW_REPEATS */
#define SHARD_PICKS 4u                  /* STAGE6_A_SHARD_PICKS */
#define THROW_LISTS 6u                  /* STAGE6_A_THROW_LISTS: the word offsets 0 to 10, all even, halved */
#define START_SPEEDS 2u                 /* STAGE6_A_START_SPEEDS: START_SPEEDS $B411 to $B412, the next routine starts at $B413 */
#define LIGHT_FRAMES 2u                 /* STAGE6_A_LIGHT_FRAMES: $B554 to $B555, LIGHT_WAITS starts at $B556 */
#define LIGHT_FRAME_WAITS 2u            /* STAGE6_A_LIGHT_FRAME_WAITS: read at $B555 + the argument, to $B556 */
#define LIGHT_WAITS 1u                  /* STAGE6_A_LIGHT_WAITS: $B556, LIGHT_KINDS starts at $B557 */
#define LIGHT_KINDS 1u                  /* STAGE6_A_LIGHT_KINDS: $B557, LIGHT_BOXES starts at $B558 */
#define LIGHT_BOXES 1u                  /* STAGE6_A_LIGHT_BOXES: $B558 to $B55B, the handler table of RunByStartArg0A9B starts at $B55C */
#define ARC_FRAMES 3u                   /* STAGE6_A_ARC_FRAMES: $B80F to $B811 */
#define ARC_SPEEDS 3u                   /* STAGE6_A_ARC_SPEEDS: ARC_SPEEDS_X $B812 to $B817, ARC_SPEEDS_Y $B818 to $B81D (SteerAroundSlotPoint starts at $B81E) */
#define CARRY_OFFSETS 16u               /* STAGE6_A_CARRY_OFFSETS: $D2A0 to $D2BF, 32 bytes of X,Y pairs, frames $9C to $AB */
#define DROP_KINDS 9u                   /* STAGE6_A_DROP_KINDS: $D328 to $D330 (LoadRecordAndEvent starts at $D331) */
#define FACES_PLAYER_STATES 16u         /* STAGE6_A_FACES_PLAYER_STATES: $D597 to $D5A6 (StaggerWhenHit starts at $D5A7) */
#define FOLLOW_BOXES 32u                /* STAGE6_A_FOLLOW_BOXES: $DA18 to $DA97, frames $AD to $CC (RunByState starts at $DA98) */
#define HAND_OFFSETS 32u                /* STAGE6_A_HAND_OFFSETS: $DB17 to $DB56, frames $AD to $CC (BounceToRest starts at $DB57) */
#define FLAME_PICKS 2u                  /* STAGE6_A_FLAME_PICKS */
#define SHARDS 6u                       /* a_burst_into_six: stage6_burst_shard numbers 0 to 5 */

/* A speed the original wrote as its high byte alone (the whole part): the whole 8.8 value, its fraction 0 (object/stage6_a*.c give the
   proof at each writer). */
static int16_t whole(uint8_t high) { return (int16_t)((uint16_t)high << 8); }

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(6, false, character, fill);
}

/* ---- the readers as functions of one index, for the array helpers ---- */
static uint8_t last_part_pick(unsigned i) { return stage6_last_part_pick(i); }
static int16_t drop_speed(unsigned i) { return whole(stage6_drop_speed(i)); }
static int16_t start_speed(unsigned i) { return whole(stage6_start_speed((uint8_t)i)); }
static uint8_t light_frame(unsigned i) { return stage6_light_frame((uint8_t)i); }
static uint8_t light_frame_wait(unsigned i) { return stage6_light_frame_wait((uint8_t)i); }
static uint8_t light_wait(unsigned i) { return stage6_light_wait((uint8_t)i); }
static uint8_t light_become_kind(unsigned i) { return stage6_light_become_kind((uint8_t)i); }
static uint8_t arc_frame(unsigned i) { return stage6_arc_frame((uint8_t)i); }
static uint8_t flip_by_side(unsigned i) { return stage6_flip_by_side(i); }
static uint8_t random_kind(unsigned i) { return stage6_random_kind(i); }
static uint8_t action_by_distance(unsigned i) { return stage6_action_by_distance(i); }
static uint8_t fall_frame(unsigned i) { return stage6_fall_frame(i); }
static uint8_t throw_pick(unsigned i) { return stage6_throw_pick(i); }
static uint8_t throw_set(unsigned i) { return stage6_throw_set(i); }
static int16_t shot_speed(unsigned i) { return whole(stage6_shot_speed(i)); }
static int8_t carry_offset_x(unsigned i) { return (int8_t)stage6_carry_offset_x((uint8_t)(i + 0x9Cu)); }
static int8_t carry_offset_y(unsigned i) { return (int8_t)stage6_carry_offset_y((uint8_t)(i + 0x9Cu)); }
static uint8_t drop_kind(unsigned i) { return stage6_drop_kind((uint8_t)i); }
static uint8_t faces_player_in_state(unsigned i) { return stage6_faces_player_in_state((uint8_t)i); }
static int16_t bounce_speed(unsigned i) { return whole(stage6_bounce_speed_high(i)); }
static uint8_t round_wait(unsigned i) { return stage6_round_wait(i); }
static int16_t leap_facing_speed(unsigned i) { return whole(stage6_leap_facing_speed(i)); }
static int16_t hop_first_speed(unsigned i) { return whole(stage6_hop_first_speed(i)); }
static int16_t hand_offset_x(unsigned i) { return whole(stage6_hand_offset_x((uint8_t)(i + 0xADu))); }
static int16_t hand_offset_y(unsigned i) { return whole(stage6_hand_offset_y((uint8_t)(i + 0xADu))); }
static uint8_t direction_round(unsigned i) { return stage6_direction_round(i); }

/* The speeds are read at the direction doubled in a byte, so the direction's bit 7 is lost: 128 entries. */
static int16_t direction_speed_x(unsigned i) { return stage6_direction_speed_x((uint8_t)i); }
static int16_t direction_speed_y(unsigned i) { return stage6_direction_speed_y((uint8_t)i); }
static int16_t arc_speed_x(unsigned i) { return stage6_arc_speed_x((uint8_t)i); }
static int16_t arc_speed_y(unsigned i) { return stage6_arc_speed_y((uint8_t)i); }
static int16_t leap_speed(unsigned i) { return stage6_leap_speed(i); }
static int16_t hop_speed(unsigned i) { return stage6_hop_speed(i); }
static int16_t bounce_rest_speed(unsigned i) { return stage6_bounce_rest_speed(i); }
static uint16_t level_y_step(unsigned i) { return stage6_level_y_step(i); }

/* The picks the thrower of knives (kind $30) gives: 0, as its state starts with its own bytes cleared, and the values of its table
   of picks (stage6_pick_move_at_random: one of sixteen by four random bits). */
static bool thrower_pick(unsigned pick)
{
    if (pick == SPAWNED_PICK)
        return true;
    for (unsigned i = 0; i < 16u; i++)
        if (stage6_throw_pick(i) == pick)
            return true;
    return false;
}

static unsigned pick_count(void)
{
    unsigned n = 0;

    for (unsigned pick = 0; pick < 256u; pick++)
        if (thrower_pick(pick))
            n = pick + 1u;
    return n;
}

/* The picks a shard (kind $2E) has: 0, and the picks of the six records of the burst (stage6_burst_into_six_kind_2e). */
static bool shard_pick(unsigned pick)
{
    if (pick == SPAWNED_PICK)
        return true;
    for (unsigned i = 0; i < SHARDS; i++)
        if (stage6_burst_shard(i).pick == pick)
            return true;
    return false;
}

/* The picks kind $31 (a flame thrown by pick: stage6_set_flight_and_spawn_kind_33, stage6_play_list_move_fall) has: 0, and each
   pick of the thrower whose thrown kind is $31. */
static bool fall_pick(unsigned pick)
{
    return pick == SPAWNED_PICK || (thrower_pick(pick) && stage6_thrown_kind(pick) == KIND_FLAME_FALL);
}

/* The byte offsets of the throw lists a pick and a set reach: twice the pick plus the set, in a byte (stage6_throw_list); the table
   holds the word at each, so the array is by the offset halved. */
static bool throw_reached(unsigned at)
{
    for (unsigned pick = 0; pick < 256u; pick++)
        if (thrower_pick(pick))
            for (unsigned s = 0; s < 2u; s++)
                if ((uint8_t)((pick << 1) + stage6_throw_set(s)) == at)
                    return true;
    return false;
}

static void check(const char *what, unsigned got, unsigned want)
{
    if (got != want)
        tg_fail("stage 6's %s has %u, the schema (data/stage6_a_data.h) %u", what, got, want);
}

/* ---- the lists, first, as static arrays the struct points at ---- */

static void lists(void)
{
    char name[48];
    unsigned flame_picks = 0, shard_picks = 0, throw_words = 0;
    bool seen[256] = { false };

    for (unsigned i = 0; i < 24u; i++) {
        snprintf(name, sizeof name, "list_%u", i);
        tg_frame_list(name, stage6_a_list((Stage6AList)i));
    }
    for (unsigned i = 0; i < 2u; i++) {
        snprintf(name, sizeof name, "side_list_%u", i);
        tg_frame_list(name, stage6_side_list(i));
        snprintf(name, sizeof name, "alternate_list_%u", i);
        tg_frame_list(name, stage6_alternate_list(i));
        snprintf(name, sizeof name, "group_list_%u", i);
        tg_frame_list(name, stage6_group_list(i));
    }
    for (unsigned i = 0; i < 4u; i++) {
        snprintf(name, sizeof name, "face_list_%u", i);
        tg_frame_list(name, stage6_face_list(i));
    }
    for (unsigned pick = 0; pick < 256u; pick++) {
        if (shard_pick(pick)) {
            snprintf(name, sizeof name, "shard_list_%u", pick);
            tg_frame_list(name, stage6_shard_list(pick));
            shard_picks = pick + 1u;
        }
        if (fall_pick(pick)) {
            snprintf(name, sizeof name, "fall_list_%u", pick);
            tg_frame_list(name, stage6_fall_list(pick));
            flame_picks = pick + 1u;
        }
    }
    for (unsigned pick = 0; pick < 256u; pick++) {
        if (!thrower_pick(pick))
            continue;
        for (unsigned s = 0; s < 2u; s++) {
            unsigned at = (uint8_t)((pick << 1) + stage6_throw_set(s));

            if (seen[at])
                tg_fail("stage 6's throw lists: pick %u and set %u meet another pick and set at offset %u", pick, s, at);
            seen[at] = true;
            snprintf(name, sizeof name, "throw_list_%02X", at);
            tg_frame_list(name, stage6_throw_list((uint8_t)pick, stage6_throw_set(s)));
            if (at & 1u)
                tg_fail("stage 6's throw lists: pick %u and set %u are at the odd offset %u", pick, s, at);
            throw_words = (at >> 1) + 1u > throw_words ? (at >> 1) + 1u : throw_words;
        }
    }
    for (unsigned i = 0; i < FLAME_PICKS; i++) {
        snprintf(name, sizeof name, "timed_list_%u", i);
        tg_frame_list(name, stage6_timed_list(i));
    }
    check("shard picks", shard_picks, SHARD_PICKS);
    check("flame picks", flame_picks, FLAME_PICKS);
    check("throw list words", throw_words, THROW_LISTS);
}

static void list_refs(const char *field, const char *prefix, unsigned count)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++)
        tg_print(" %s_%u,", prefix, i);
    tg_print(" },\n");
}

static void hit_box_array(const char *field, unsigned count, Stage6HitBox (*at)(unsigned i))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        Stage6HitBox b = at(i);

        tg_print("%s{ %u, %u, %u, %u },", i % 4 == 0 ? "\n        " : " ", b.half_width, b.half_height, b.x_offset, b.y_offset);
    }
    tg_print("\n    },\n");
}

static Stage6HitBox light_box(unsigned i) { return stage6_light_box((uint8_t)i); }
static Stage6HitBox follow_box(unsigned i) { return stage6_follow_box((uint8_t)(i + 0xADu)); }

static void emit(void)
{
    unsigned picks = pick_count();
    unsigned max_repeat = 0;

    lists();
    check("thrower picks", picks, PICKS);
    for (unsigned pick = 0; pick < 256u; pick++)
        if (thrower_pick(pick))
            max_repeat = (pick << 2) + 4u;      /* four repeats a pick: the pick's row of the table, four bytes */
    check("throw repeats", max_repeat, THROW_REPEATS);

    tg_print("\nconst Stage6AData stage6_a_data = {\n");
    tg_print("    .lists = {");
    for (unsigned i = 0; i < 24u; i++)
        tg_print(" list_%u,", i);
    tg_print(" },\n");
    list_refs("side_lists", "side_list", 2);
    list_refs("face_lists", "face_list", 4);
    tg_print("    .shard_lists = {");
    for (unsigned pick = 0; pick < SHARD_PICKS; pick++)
        tg_print(" %s_%u,", "shard_list", pick);
    tg_print(" },\n");
    list_refs("alternate_lists", "alternate_list", 2);
    tg_print("    .throw_lists = {");
    for (unsigned at = 0; at < 256u; at++)
        if (throw_reached(at))
            tg_print("\n        [%u] = throw_list_%02X,", at >> 1, at);
    tg_print("\n    },\n");
    list_refs("group_lists", "group_list", 2);
    list_refs("fall_lists", "fall_list", FLAME_PICKS);
    list_refs("timed_lists", "timed_list", FLAME_PICKS);

    /* stage6_kind_2a: the place is picked by the distance sum masked with 7 */
    tg_print("    .ring_places = {");
    for (unsigned i = 0; i < 8u; i++) {
        Stage6Place p = stage6_ring_place(i);

        tg_print("\n        { 0x%04X, 0x%04X, 0x%02X },", p.x_low, p.y, p.direction);
    }
    tg_print("\n    },\n");
    tg_u8_array("last_part_picks", 4, last_part_pick);          /* the distance sum masked with 3 */
    tg_i16_array("direction_speeds_x", 128, direction_speed_x);
    tg_i16_array("direction_speeds_y", 128, direction_speed_y);
    tg_u8_array("direction_rounds", 2, direction_round);        /* bit 6 of the direction */
    tg_i16_array("drop_speeds", 2, drop_speed);                  /* a facing: every writer of it in the stage's files stores 0 or 1 */
    tg_u16_array("level_y_steps", 4, level_y_step);             /* the level kind's step 0 to 3: at 4 it clears itself */
    tg_i16_array("start_speeds", START_SPEEDS, start_speed);
    tg_u8_array("light_frames", LIGHT_FRAMES, light_frame);
    tg_u8_array("light_frame_waits", LIGHT_FRAME_WAITS, light_frame_wait);
    tg_u8_array("light_waits", LIGHT_WAITS, light_wait);
    tg_u8_array("light_become_kinds", LIGHT_KINDS, light_become_kind);
    hit_box_array("light_boxes", LIGHT_BOXES, light_box);
    tg_u8_array("arc_frames", ARC_FRAMES, arc_frame);
    tg_i16_array("arc_speeds_x", ARC_SPEEDS, arc_speed_x);
    tg_i16_array("arc_speeds_y", ARC_SPEEDS, arc_speed_y);

    /* stage6_kind_4b: one of eight points, plus eight round the player: sixteen */
    tg_print("    .steer_points = {");
    for (unsigned i = 0; i < 16u; i++) {
        Stage6Point p = stage6_steer_point(i);

        tg_print("%s{ %d, %d },", i % 4 == 0 ? "\n        " : " ", p.x_offset, p.y_offset);
    }
    tg_print("\n    },\n");
    tg_u8_array("flip_by_side", 2, flip_by_side);
    tg_u8_array("random_kinds", 8, random_kind);
    tg_u8_array("actions_by_distance", 16, action_by_distance); /* the distance in bands of 16, a byte */
    tg_u8_array("fall_frames", 2, fall_frame);
    tg_print("    .burst_shards = {");
    for (unsigned i = 0; i < SHARDS; i++) {
        Stage6Shard s = stage6_burst_shard(i);

        tg_print("\n        { 0x%02X, 0x%02X, %d, %d },", s.pick, s.life, s.vx, s.vy);
    }
    tg_print("\n    },\n");
    tg_i16_array("leap_speeds", 8, leap_speed);                 /* the distance in steps of 32 pixels, a byte */
    tg_u8_array("throw_picks", 16, throw_pick);
    tg_print("    .throw_repeats = {");
    for (unsigned i = 0; i < THROW_REPEATS; i++)
        tg_print("%s0x%02X,", i % 4 == 0 ? "\n        " : " ", stage6_throw_repeats(i));
    tg_print("\n    },\n");
    tg_u8_array("throw_sets", 2, throw_set);
    tg_print("    .thrown_kinds = {");
    for (unsigned i = 0; i < PICKS; i++)
        tg_print(" 0x%02X,", stage6_thrown_kind(i));
    tg_print(" },\n");

    /* kind $31's flight: four bytes a pick and a facing, a record each for picks 0 and 1 */
    tg_print("    .flight_speeds = {");
    for (unsigned e = 0; e < 4u; e++)
        tg_print("\n        { %d, %d },", stage6_flight_speed_x((uint8_t)(e >> 1), e & 1u), stage6_flight_speed_y((uint8_t)(e >> 1), e & 1u));
    tg_print("\n    },\n");
    tg_i16_array("shot_speeds", 2, shot_speed);
    tg_i8_array("carry_offsets_x", CARRY_OFFSETS, carry_offset_x);
    tg_i8_array("carry_offsets_y", CARRY_OFFSETS, carry_offset_y);
    tg_u8_array("drop_kinds", DROP_KINDS, drop_kind);                  /* the item in hand, a byte */
    tg_print("    .walk_speeds = {");
    for (unsigned e = 0; e < 8u; e++)
        tg_print("%s%d,", e % 8 == 0 ? "\n        " : " ", stage6_walk_speed((uint8_t)(e >> 1), e & 1u));
    tg_print("\n    },\n");
    tg_print("    .jump_speeds = {");
    for (unsigned pick = 0; pick < 4u; pick++)
        tg_print("\n        { %d, %d },", stage6_jump_speed_x(pick), stage6_jump_speed_y(pick));
    tg_print("\n    },\n");
    tg_u8_array("faces_player_in_state", FACES_PLAYER_STATES, faces_player_in_state);
    tg_i16_array("bounce_speeds", 2, bounce_speed);
    tg_u8_array("round_waits", 4, round_wait);
    tg_i16_array("leap_facing_speeds", 2, leap_facing_speed);
    tg_i16_array("hop_first_speeds", 2, hop_first_speed);
    tg_i16_array("hop_speeds", 8, hop_speed);
    hit_box_array("follow_boxes", FOLLOW_BOXES, follow_box);
    tg_i16_array("hand_offsets_x", HAND_OFFSETS, hand_offset_x);
    tg_i16_array("hand_offsets_y", HAND_OFFSETS, hand_offset_y);
    tg_i16_array("bounce_rest_speeds", 7, bounce_rest_speed);
    tg_print("    .wipe_blocks = {");
    for (unsigned b = 0; b < 10u; b++) {
        TileWord t = stage6_wipe_block(b);

        tg_print(" { %u, %u },", t.tile, t.word);
    }
    tg_print(" },\n};\n");
}

TG_UNIT(tg_stage6_a, "stage6_a_data", "data/stage6_a_data.h", load, emit, false);
