/*
 * gen_stage6_b.c: zStage 6's second part of the objects' tables (src/data/stage6_b_data.h), read in stage 6's context (StageLoad of
 * stage 6, the route object/loop.c objects_stage_bind binds stage6_objects for) with the extraction readers
 * (read/data/stage6_b_tables.c). It is the same overlay as the first part's (gen_stage6_a.c: banks 8 and 9, read in by StageLoad's
 * scenes; no scene loaded later in stage 6 writes them), so this unit loads nothing after StageLoad.
 *
 * Domains (every index the code gives):
 *  - a reader that masks, or whose original indexed in a byte, is the whole range of that arithmetic (a frame less a base, doubled or
 *    quadrupled in a byte, is 128 or 64 entries; a uint8_t state or start argument is 256);
 *  - the rest are bounded by the callers (object/stage6_b_*.c, stage6_a*.c): a mask, a constant, or a field whose writers were read,
 *    each said at its array below.
 */
#include "data/stage6_b_tables.h"
#include "tablegen.h"

#define MOVE_STATES 3u                  /* STAGE6_B_MOVE_STATES */
#define POSES 5u                        /* STAGE6_B_POSES */
#define FACING_SPEEDS 10u               /* STAGE6_B_FACING_SPEEDS */
#define LEAPER_STEPS 5u                 /* a leaper's byte D when it sets its speeds: 0 (cleared), 1 to 3 (its action) or 4 (its fourth choice): object/stage6_a3.c, stage6_b_walker.c */
#define FACES_PLAYER_STATES 16u         /* STAGE6_B_FACES_PLAYER_STATES: $C00F to $C01E */
#define FLIP_STATES 6u                  /* STAGE6_B_FLIP_STATES: $C767 to $C76C */
#define X_RANGES 2u                     /* STAGE6_B_X_RANGES: $C626 to $C62D */
#define ATTACK_WAITS 8u                 /* STAGE6_B_ATTACK_WAITS: $CA8F to $CA96 */
#define HITBOX_DX 6u                    /* STAGE6_B_HITBOX_DX: $CD39 to $CD3E */
#define HIT_BOXES_92 7u                 /* STAGE6_B_HIT_BOXES_92: $D1B9 to $D1D4 */
#define HIT_BOXES_AD 32u                /* STAGE6_B_HIT_BOXES_AD: $DC3D to $DCBC */
#define STAGGER_STATES 16u              /* STAGE6_B_STAGGER_STATES: $D5C2 to $D5D1 */
#define FIRST_BOX_92 0x92u
#define FIRST_BOX_AD 0xADu
#define PARTNER_FIRST_FRAME 1u
#define HITBOX_FIRST_FRAME 0x80u

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(6, false, character, fill);
}

/* ---- the readers as functions of one index, for the array helpers ---- */
static uint8_t faces_player(unsigned i) { return stage6_faces_player((uint8_t)i); }
static uint8_t flip_by_state(unsigned i) { return stage6_flip_by_state((uint8_t)i); }
static int16_t phase_walk_speed(unsigned i) { return stage6_phase_walk_speed(i); }
static uint8_t move_pick(unsigned i) { return stage6_move_pick((uint8_t)i); }
static uint8_t move_state(unsigned i) { return stage6_move_state((uint8_t)i); }
static uint8_t move_wait(unsigned i) { return stage6_move_wait(i); }
/* A speed the original wrote as its high byte alone (the whole part): the whole 8.8 value, its fraction 0 (object/stage6_b_*.c give the
   proof at each writer). */
static int16_t whole(int8_t high) { return (int16_t)(high * 0x100); }

static int8_t lunge_speed(unsigned i) { return stage6_lunge_speed(i); }
static uint8_t shout_wait(unsigned i) { return stage6_shout_wait(i); }
static uint8_t arrow_cue(unsigned i) { return stage6_arrow_cue(i); }
static int16_t walk_way_speed(unsigned i) { return whole(stage6_walk_way_speed(i)); }
static int16_t jump_speed(unsigned i) { return whole(stage6_jump_speed(i)); }
static uint8_t hitbox_dx(unsigned i) { return stage6_hitbox_dx((uint8_t)(i + HITBOX_FIRST_FRAME)); }
static int16_t throw_speed(unsigned i) { return whole(stage6_throw_speed(i)); }
static uint8_t drop_wait(unsigned i) { return stage6_drop_wait(i); }
static uint8_t staggers_in_state(unsigned i) { return stage6_staggers_in_state((uint8_t)i); }
static uint8_t pattern_substate(unsigned i) { return stage6_pattern_substate(i); }
static uint8_t pattern_pose(unsigned i) { return stage6_pattern_pose((uint8_t)i); }
static int16_t lunge_frames_speed(unsigned i) { return whole(stage6_lunge_frames_speed(i)); }
static uint16_t scroll_drift_step(unsigned i) { return stage6_scroll_drift_step(i); }
static uint8_t attack_wait(unsigned at) { return stage6_attack_wait(at >> 2, at & 3u); }

static void check(const char *what, unsigned got, unsigned want)
{
    if (got != want)
        tg_fail("stage 6's %s has %u, the schema (data/stage6_b_data.h) %u", what, got, want);
}

/* The entries of the move table (stage6_choose_next_move: the counter's low three bits) and the largest the state table is read at. */
static unsigned move_entries(void)
{
    unsigned n = 0;

    for (unsigned i = 0; i < 8u; i++)
        if (stage6_move_pick((uint8_t)i) + 1u > n)
            n = stage6_move_pick((uint8_t)i) + 1u;
    return n;
}

/* The poses the pattern gives (stage6_pattern_pose is read at the substate stage6_pattern_substate just gave, in eight steps). */
static unsigned pose_entries(void)
{
    unsigned n = 0;

    for (unsigned i = 0; i < 8u; i++)
        if (stage6_pattern_substate(i) + 1u > n)
            n = stage6_pattern_substate(i) + 1u;
    return n;
}

static void box_array(const char *field, unsigned count, Stage6Box (*at)(unsigned i))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        Stage6Box b = at(i);

        tg_print("%s{ %u, %u, %u, %u },", i % 4 == 0 ? "\n        " : " ", b.dx, b.dy, b.half_w, b.half_h);
    }
    tg_print("\n    },\n");
}

static Stage6Box partner_box(unsigned i) { return stage6_partner_box((uint8_t)(i + PARTNER_FIRST_FRAME)); }
static Stage6Box hit_box_92(unsigned i) { return stage6_hit_box_92((uint8_t)(i + FIRST_BOX_92)); }
static Stage6Box hit_box_ad(unsigned i) { return stage6_hit_box_ad((uint8_t)(i + FIRST_BOX_AD)); }

/* ---- the lists, first, as static arrays the struct points at ---- */

static void lists(void)
{
    char name[48];

    for (unsigned i = 0; i < 4u; i++) {
        snprintf(name, sizeof name, "walk_list_%u", i);
        tg_frame_list(name, stage6_walk_list(i));
    }
    for (unsigned i = 0; i < 2u; i++) {
        snprintf(name, sizeof name, "shout_list_%u", i);
        tg_frame_list(name, stage6_shout_list((uint8_t)i));
    }
    tg_frame_list("lunge_list", stage6_lunge_list());
    tg_frame_list("armor_list", stage6_armor_list());
    tg_frame_list("pounce_list", stage6_pounce_list());
    tg_frame_list("flash_list", stage6_flash_list());
    tg_frame_list("lunge_frames_list", stage6_lunge_frames_list());
}

static void list_refs(const char *field, const char *prefix, unsigned count)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++)
        tg_print(" %s_%u,", prefix, i);
    tg_print(" },\n");
}

/* A 16-bit value the original held as two bytes (the first the low byte, the second the high): the whole value. */
static void word_array(const char *field, unsigned count, uint8_t (*at)(unsigned pair, unsigned k))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++)
        tg_print(" 0x%04X,", (unsigned)(at(i, 1) << 8 | at(i, 0)));
    tg_print(" },\n");
}

static void emit(void)
{
    check("move states", move_entries(), MOVE_STATES);
    check("poses", pose_entries(), POSES);
    lists();

    tg_print("\nconst Stage6BData stage6_b_data = {\n");
    tg_u16_array("scroll_drift_steps", 2, scroll_drift_step);   /* the scroll speed's sign: bit 7 */
    tg_u8_array("faces_player", FACES_PLAYER_STATES, faces_player);
    tg_u8_array("flip_by_state", FLIP_STATES, flip_by_state);
    list_refs("walk_lists", "walk_list", 4);                    /* stage6_walk_by_phase's phases 0 to 3, constants of object/stage6_b_cave.c */
    tg_i16_array("phase_walk_speeds", 4, phase_walk_speed);
    tg_u8_array("move_picks", 8, move_pick);                    /* the move counter's low three bits */
    tg_u8_array("move_states", MOVE_STATES, move_state);
    tg_u8_array("move_waits", 4, move_wait);
    tg_print("    .lunge_list = lunge_list,\n");
    tg_i8_array("lunge_speeds", 2, lunge_speed);                /* a facing: every writer of it in the stage's files stores 0 or 1 */
    list_refs("shout_lists", "shout_list", 2);                  /* the side byte shifted right: 0 or 1 */
    tg_u8_array("shout_waits", 4, shout_wait);
    tg_print("    .armor_list = armor_list,\n    .pounce_list = pounce_list,\n");
    tg_print("    .pounce_speeds = {");                         /* the frames $0C and $0D (a constant, POUNCE_FRAMES 2) and a facing */
    for (unsigned e = 0; e < 4u; e++)
        tg_print(" %d,", stage6_pounce_speed(e >> 1, e & 1u));
    tg_print(" },\n    .flash_list = flash_list,\n");
    tg_u8_array("arrow_cues", 8, arrow_cue);                    /* ARROW_CUES 8, a constant of object/stage6_b_cave.c */
    tg_print("    .arrow_speeds = {");
    for (unsigned cue = 0; cue < 8u; cue++)
        tg_print(" { %d, %d },", whole(stage6_arrow_speed(cue, 0)), whole(stage6_arrow_speed(cue, 1)));
    tg_print(" },\n");
    box_array("partner_boxes", 64, partner_box);
    tg_print("    .x_ranges = {");
    for (unsigned i = 0; i < X_RANGES; i++) {
        Stage6XRange r = stage6_x_range((uint8_t)i);

        tg_print("%s{ 0x%04X, 0x%04X },", i % 4 == 0 ? "\n        " : " ", r.from, r.to);
    }
    tg_print("\n    },\n");
    tg_i16_array("walk_way_speeds", 2, walk_way_speed);          /* the player's side or its complement: 0 or 1 */
    tg_u8_array("attack_waits", ATTACK_WAITS, attack_wait);
    tg_i16_array("jump_speeds", 2, jump_speed);                  /* stage6_jump_after_list's way: a bit */
    tg_print("    .facing_speeds = {");
    for (unsigned e = 0; e < FACING_SPEEDS; e++) {
        Stage6Velocity v = stage6_facing_speed(e / LEAPER_STEPS, (uint8_t)(e % LEAPER_STEPS));

        tg_print("%s{ %d, %d },", e % 5 == 0 ? "\n        " : " ", v.vx, v.vy);
    }
    tg_print("\n    },\n");
    tg_u8_array("hitbox_dx", HITBOX_DX, hitbox_dx);
    tg_i16_array("throw_speeds", 2, throw_speed);                /* bit 0 of the start argument */
    word_array("timers", 4, stage6_timer_pair);            /* two random bits */
    word_array("angles", 4, stage6_angle_pair);
    tg_u8_array("drop_waits", 4, drop_wait);
    box_array("hit_boxes_92", HIT_BOXES_92, hit_box_92);
    box_array("hit_boxes_ad", HIT_BOXES_AD, hit_box_ad);
    tg_u8_array("staggers_in_state", STAGGER_STATES, staggers_in_state);
    tg_u8_array("pattern_substates", 8, pattern_substate);
    tg_u8_array("pattern_poses", POSES, pattern_pose);
    tg_print("    .lunge_frames_list = lunge_frames_list,\n");
    tg_i16_array("lunge_frames_speeds", 2, lunge_frames_speed);
    tg_print("};\n");
}

TG_UNIT(tg_stage6_b, "stage6_b_data", "data/stage6_b_data.h", load, emit, false);
