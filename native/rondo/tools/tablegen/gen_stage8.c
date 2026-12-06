/*
 * gen_stage8.c: zStage 8's objects' tables (src/data/stage8_data.h), read in stage 8's context (StageLoad of stage 8, index 8, not
 * secret: the route object/loop.c objects_stage_bind binds stage8_objects for) with the extraction readers
 * (read/data/stage8_tables.c). Its tables lie in the objects' overlay and in three banks its stubs map: bank 4 (the lift's
 * program), bank $19 and bank $0C. All of them are loaded by the three scenes StageLoad loads, which the core checks by reading
 * with two fills.
 *
 * The domain of each table is every index its reader can give: the reader's own index in a byte, as the original indexed it
 * (so a table of words at `x << 1` in a byte has 128 entries), and for an index with no bound of its own the values its callers
 * can pass, said at the table. A table of list addresses has only the entries the game reaches; the others are NULL and the
 * reader stops on them.
 */
#include <stdlib.h>

#include "data/object_tables.h"
#include "data/stage8_tables.h"
#include "tablegen.h"

#define STAGE 8u
#define STAGE8_MASK_RECORDS 0x12u        /* src/data/stage8_data.h */
#define STAGE8_BLOCKS 11u                /* src/data/stage8_data.h */

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, false, character, fill);
}

/* ---- the readers as functions of one index, for the array helpers ---- */
static uint8_t leaper_choice(unsigned i) { return stage8_leaper_choice(i); }
static uint8_t leaper_frame(unsigned i) { return stage8_leaper_frame(i != 0); }
static uint8_t nest_turn_column(unsigned i) { return stage8_nest_turn_column(i); }
static int16_t nest_bounce(unsigned i) { return stage8_nest_bounce(i); }
static uint8_t nest_burst_wait(unsigned i) { return stage8_nest_burst_wait(i); }
static uint8_t whip_frame(unsigned i) { return stage8_whip_frame(i); }
static uint16_t whip_phase_step(unsigned i) { return stage8_whip_phase_step(i); }
static uint8_t grower_half_height(unsigned i) { return stage8_grower_half_height((uint8_t)(i + 3u)); }
static uint8_t thrower_faces(unsigned i) { return stage8_thrower_faces_in_state((uint8_t)i) ? 1u : 0u; }
static int16_t thrower_walk_speed(unsigned i) { return stage8_thrower_walk_speed(i); }
static int16_t thrower_stride_speed(unsigned i) { return stage8_thrower_stride_speed(i); }
/* eight times the start argument plus the count's low three bits, in a byte: the start argument i >> 3 and the count i & 7 */
static uint8_t thrower_wait(unsigned i) { return stage8_thrower_wait((uint8_t)(i >> 3), (uint8_t)(i & 7u)); }
static uint8_t thrower_move(unsigned i) { return stage8_thrower_move((uint8_t)(i >> 4), (uint8_t)(i & 15u)); }
static int16_t thrower_bounce(unsigned i) { return stage8_thrower_bounce(i); }
static uint8_t thrower_piece_count(unsigned i) { return stage8_thrower_piece_count(i); }
static int16_t axe_speed(unsigned i) { return stage8_axe_speed(i); }
static int16_t axe_lob_speed(unsigned i) { return stage8_axe_lob_speed(i); }
static int16_t part_leap_speed(unsigned i) { return (int16_t)((unsigned)stage8_part_leap_high(i) << 8); }
static uint8_t bones_first_frame(unsigned i) { return stage8_bones_first_frame(i != 0); }
/* four times the start argument's low four bits plus twice the way, in a byte: the word at i is the start argument 0, the way i */
static int16_t bones_walk_speed(unsigned i) { return stage8_bones_walk_speed(0, i); }
static uint8_t section_by_side(unsigned i) { return stage8_section_by_side(i); }
static uint16_t spawner_wait(unsigned i) { return stage8_spawner_wait((uint8_t)i); }
static uint16_t spawner_retry(unsigned i) { return stage8_spawner_retry((uint8_t)i); }
static uint8_t sender_min_x(unsigned i) { return stage8_sender_min_x((uint8_t)i); }
static uint8_t sender_min_y(unsigned i) { return stage8_sender_min_y((uint8_t)i); }
static uint8_t roamer_part_delay(unsigned i) { return stage8_roamer_part_delay(i); }
static uint8_t block_line(unsigned i) { return stage8_block_line((uint8_t)i); }
static uint8_t block_wait(unsigned i) { return stage8_block_wait((uint8_t)i); }
static uint8_t chain_wait(unsigned i) { return stage8_chain_wait(0, (uint8_t)i); }   /* the byte sum 8 * arg + link: arg 0, the link i */
static uint16_t chain_follow_speed(unsigned i) { return (uint16_t)((unsigned)stage8_chain_follow_speed((uint8_t)i) << 8); }
static uint16_t chain_swing(unsigned i) { return stage8_chain_swing((uint8_t)i); }
static int16_t chain_drop(unsigned i) { return (int16_t)((unsigned)stage8_chain_drop((uint8_t)i) << 8); }
static uint8_t hidden_key_of_item(unsigned i) { return stage8_hidden_key_of_item((uint8_t)i); }
static uint16_t scene_level_word(unsigned i) { return stage8_scene_level_word(i); }
static int16_t scene_debris_step(unsigned i) { return (int16_t)((unsigned)stage8_scene_debris_step((uint8_t)i) << 8); }
static uint8_t cart_wall_push(unsigned i) { return stage8_cart_wall_push((uint8_t)i); }
static uint8_t cart_height(unsigned i) { return stage8_cart_height(i); }
static uint8_t pillar_hit_dx(unsigned i) { return stage8_pillar_hit_dx((uint8_t)(i + 0x8Au)); }
static int16_t pillar_shift(unsigned i) { return (int16_t)((unsigned)stage8_pillar_shift(i) << 8); }
static uint16_t pillar_wait(unsigned i) { return stage8_pillar_wait(i); }
static uint16_t pillar_turn_wait(unsigned i) { return stage8_pillar_turn_wait(i); }
static uint8_t pillar_breath(unsigned i) { return stage8_pillar_breath(i); }
static uint8_t pillar_repeat(unsigned i) { return stage8_pillar_repeats((uint8_t)i); }
static uint8_t pillar_variant(unsigned i) { return stage8_pillar_variant(i); }
static uint8_t pillar_breath_kind(unsigned i) { return stage8_pillar_breath_kind((uint8_t)i); }
static int16_t burner_step(unsigned i) { return (int16_t)((unsigned)stage8_burner_step(i) << 8); }
static uint8_t lobber_first_wait(unsigned i) { return stage8_lobber_first_wait((uint8_t)i); }
static int16_t lobber_step_speed(unsigned i) { return (int16_t)((unsigned)stage8_lobber_step_speed(i) << 8); }
static uint8_t lobber_rest(unsigned i) { return stage8_lobber_rest(i); }
static int16_t lobber_leap_speed(unsigned i) { return stage8_lobber_leap_speed(i); }

/* ---- the structured arrays ---- */

static void speed_pairs(const char *field, unsigned count, Stage8Speed (*at)(unsigned i))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        Stage8Speed s = at(i);

        tg_print("%s{ %d, %d },", i % 8 == 0 ? "\n        " : " ", s.vx, s.vy);
    }
    tg_print("\n    },\n");
}

static Stage8Speed flier_speed(unsigned i) { return stage8_flier_speed((uint8_t)(i >> 1), i & 1u); }
static Stage8Speed scene_piece_speed(unsigned i) { return stage8_scene_piece_speed(i); }

static void kick_array(const char *field, unsigned count, Stage8Kick (*at)(unsigned i))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        Stage8Kick k = at(i);

        tg_print("%s{ %d, %d },", i % 8 == 0 ? "\n        " : " ", (int)k.vx_high * 256, (int)k.vy_high * 256);
    }
    tg_print("\n    },\n");
}

static Stage8Kick part_kick(unsigned i) { return stage8_thrower_part_kick((uint8_t)(i + 0x1Eu)); }
static Stage8Kick piece_kick(unsigned i) { return stage8_thrower_piece_kick(i); }
static Stage8Kick axe_first_kick(unsigned i) { return stage8_axe_first_kick(i); }

static void box_array(const char *field, unsigned count, Stage8Box (*at)(unsigned i))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        Stage8Box b = at(i);

        tg_print("%s{ 0x%02X, 0x%02X, 0x%02X, 0x%02X },", i % 4 == 0 ? "\n        " : " ", b.dx, b.dy, b.half_w, b.half_h);
    }
    tg_print("\n    },\n");
}

static Stage8Box bones_box(unsigned i) { return stage8_bones_box((uint8_t)(i + 0x5Au)); }
static Stage8Box burner_box(unsigned i) { return stage8_burner_box((uint8_t)(i + 0x9Cu)); }

/* ---- the lists ---- */

#define KIND_FLIER 0x53u
#define KIND_FLAME 0x55u
#define KIND_BONES 0x3Eu
#define KIND_BLOCK 0x5Du
#define STREAM_PLACE_HANDLER 0u         /* object/stream.c HANDLER_SPAWN_IF_FREE and HANDLER_SPAWN_IF_OTHER: the two that place an object */
#define STREAM_PLACE_IF_OTHER_HANDLER 5u
#define STREAM_SECTIONS_MAX 64u
#define STREAM_RECORDS_MAX 2000u
#define STREAM_END 0xFFFFu

/* A kind as the dispatch (object/stage8.c) sees it: the table's index is the kind less one in 7 bits, so $B9 and $39 are one. */
static unsigned dispatch_kind(unsigned kind)
{
    return kind == 0 ? 0 : ((kind - 1u) & 0x7Fu) + 1u;
}

/* The breaths the bone pillar picks (the table of sixteen) and the kind each starts: object/stage8_pillar.c start_breath. */
static bool breath_has_kind(unsigned breath, unsigned kind)
{
    return dispatch_kind(stage8_pillar_breath_kind((uint8_t)breath)) == kind;
}

static bool breath_picked(unsigned breath)
{
    for (unsigned pick = 0; pick < 16u; pick++)
        if (stage8_pillar_breath((uint8_t)pick) == breath)
            return true;
    return false;
}

/* The picks a flier (kind $53) has: 0 (one started from the stage's list, or by a code with its own state cleared) and the
   breath the pillar started it with: a pillar sets the new object's pick to its breath whatever the kind (object/stage8_pillar.c
   breathe), and the breaths it picks are the sixteen of its table. */
static bool flier_pick(unsigned pick)
{
    return pick == 0 || (breath_picked(pick) && breath_has_kind(pick, KIND_FLIER));
}

/* The picks a flame (kind $55) has: 0 (the flier starts it and leaves its pick cleared, stage8_burners.c), 1 (the burner sets
   it), and the breath a pillar started it with if a breath's kind is $55. */
static bool follower_pick(unsigned pick)
{
    return pick == 0 || pick == 1 || (breath_picked(pick) && breath_has_kind(pick, KIND_FLAME));
}

/* The byte offsets of the breath lists a breath and variant reach: twice the breath plus the variant, in a byte (object/stage8_pillar.c
   breathing). The breath is one of the table's sixteen and the variant one of its two (pick_breath). */
static bool breath_list_reached(unsigned at)
{
    for (unsigned pick = 0; pick < 16u; pick++)
        for (unsigned bit = 0; bit < 2u; bit++)
            if ((uint8_t)((uint8_t)(stage8_pillar_breath((uint8_t)pick) << 1) + stage8_pillar_variant(bit)) == at)
                return true;
    return false;
}

/* The low four bits of the start argument of every kind $3E the stage's object streams place (object/stream.c: the records of
   handlers 0 and 5 place an object with the record's kind and start argument; nothing else in stage 8's code starts a kind $3E).
   The kind $3E fall and rise-again lists are tables of addresses by those bits, and only the first of each is a list. */
static bool bones_arg_nibbles[16];

/* The start arguments of the falling blocks (kind $5D) the streams place, the block's number: nothing in stage 8's code starts a
   kind $5D, the number counts down from the start argument as it lands (object/stage8_lift.c kind_5d), and its three tables are
   read by it (block_line, block_wait, block_tiles_place). The tables hold the numbers 0 up to the largest the streams give; a byte's
   whole range read bytes of bank four past the tables, which differ by character. */
static unsigned block_args_max;
static bool block_args_seen;

static void scan_streams(void)
{
    unsigned section = 0;

    object_tables_overlay(OVERLAY_SECTOR_0D59);
    block_args_max = 0;
    block_args_seen = false;
    for (;;) {
        StreamSection s = stream_section(section);

        if (s.pointer == STREAM_END)
            break;
        if (++section > STREAM_SECTIONS_MAX)
            tg_fail("stage 8's stream sections have no end within %u", STREAM_SECTIONS_MAX);
        for (unsigned n = 0;; n++) {
            StreamRecord r = stream_record((uint16_t)(s.pointer + 10u * n));

            if (r.position == STREAM_END)
                break;
            if (n == STREAM_RECORDS_MAX)
                tg_fail("stage 8's stream section %u has no end within %u records", section - 1u, STREAM_RECORDS_MAX);
            if ((r.handler == STREAM_PLACE_HANDLER || r.handler == STREAM_PLACE_IF_OTHER_HANDLER) && dispatch_kind(r.kind) == KIND_BONES)
                bones_arg_nibbles[r.start_arg & 0x0Fu] = true;
            if ((r.handler == STREAM_PLACE_HANDLER || r.handler == STREAM_PLACE_IF_OTHER_HANDLER) && dispatch_kind(r.kind) == KIND_BLOCK) {
                block_args_seen = true;
                if (r.start_arg > block_args_max)
                    block_args_max = r.start_arg;
            }
        }
    }
    if (!block_args_seen || block_args_max + 1u != STAGE8_BLOCKS)
        tg_fail("stage 8's falling blocks are numbered 0 to %u, not the %u of the schema", block_args_max, STAGE8_BLOCKS - 1u);
}

static void lists(void)
{
    char name[48];

    tg_frame_list("leaper_list", stage8_leaper_list());
    tg_frame_list("nest_open_list", stage8_nest_open_list());
    tg_frame_list("nest_home_list", stage8_nest_home_list());
    tg_frame_list("decoration_list", stage8_decoration_list());
    tg_frame_list("grower_list", stage8_grower_list());
    tg_frame_list("rider_list", stage8_rider_list());
    for (unsigned i = 0; i < STAGE8_THROWER_LISTS; i++) {
        snprintf(name, sizeof name, "thrower_list_%u", i);
        tg_frame_list(name, stage8_thrower_list((Stage8ThrowerList)i));
    }
    for (unsigned i = 0; i < 2u; i++) {
        snprintf(name, sizeof name, "bones_rise_list_%u", i);
        tg_frame_list(name, stage8_bones_rise_list(i != 0));
    }
    for (unsigned i = 0; i < 16u; i++)
        if (bones_arg_nibbles[i]) {
            snprintf(name, sizeof name, "bones_fall_list_%u", i);
            tg_frame_list(name, stage8_bones_fall_list((uint8_t)i));
            snprintf(name, sizeof name, "bones_rise_again_list_%u", i);
            tg_frame_list(name, stage8_bones_rise_again_list((uint8_t)i));
        }
    tg_frame_list("bones_walk_list", stage8_bones_walk_list());
    for (unsigned pick = 0; pick < 128u; pick++)
        if (follower_pick(pick)) {
            snprintf(name, sizeof name, "follower_list_%u", pick);
            tg_frame_list(name, stage8_follower_list((uint8_t)pick));
        }
    for (unsigned i = 0; i < 4u; i++) {
        snprintf(name, sizeof name, "carrier_list_%u", i);
        tg_frame_list(name, stage8_carrier_list(i));
    }
    tg_frame_list("lift_list", stage8_lift_list());
    for (unsigned i = 0; i < 2u; i++) {
        snprintf(name, sizeof name, "pillar_turn_list_%u", i);
        tg_frame_list(name, stage8_pillar_turn_list(i));
        snprintf(name, sizeof name, "pillar_dying_list_%u", i);
        tg_frame_list(name, stage8_pillar_dying_list(i));
    }
    for (unsigned at = 0; at < 256u; at++)
        if (breath_list_reached(at)) {
            snprintf(name, sizeof name, "pillar_breath_list_%02X", at);
            tg_frame_list(name, stage8_pillar_breath_list((uint8_t)at));
        }
    for (unsigned pick = 0; pick < 128u; pick++)
        if (flier_pick(pick)) {
            snprintf(name, sizeof name, "flier_list_%u", pick);
            tg_frame_list(name, stage8_flier_list((uint8_t)pick));
        }
    tg_frame_list("burner_list", stage8_burner_list());
    for (unsigned i = 0; i < 4u; i++) {
        snprintf(name, sizeof name, "lobber_list_%u", i);
        tg_frame_list(name, stage8_lobber_list((Stage8LobberList)i));
    }
}

static void list_refs(const char *field, const char *prefix, unsigned count)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++)
        tg_print(" %s_%u,", prefix, i);
    tg_print(" },\n");
}

/* ---- the block lists the scene (kind $59) draws: object/stage8_bank0c.c kind_59 draws list 6 first, then 0 to 5 ---- */

#define BLOCK_LIST_FIRST 6u
#define BLOCK_LISTS 6u                  /* SCENE_LISTS: the lists 0 to 5 */

static bool block_list_drawn(unsigned list)
{
    return list <= BLOCK_LIST_FIRST;
}

static unsigned block_cells[BLOCK_LIST_FIRST + 1u];

static void block_lists_static(void)
{
    static Stage8MapCell cells[STAGE8_BLOCK_LIST_CELLS_MAX];

    for (unsigned list = 0; list < BLOCK_LISTS + 1u; list++) {
        unsigned n = stage8_block_list_cells(list, cells, STAGE8_BLOCK_LIST_CELLS_MAX);

        block_cells[list] = n;
        tg_print("static const Stage8MapCell block_cells_%u[] = {", list);
        for (unsigned i = 0; i < n; i++)
            tg_print("%s{ { %u, %u }, { %u, %u } },", i % 4 == 0 ? "\n    " : " ", cells[i].place.column, cells[i].place.row,
                     cells[i].entry.tile, cells[i].entry.palette);
        tg_print("\n};\n");
    }
}

/* ---- the lift's program's own records: the kinds its three objects load one for (object/stage8_lift.c load_own_record, from
   kinds $3F, $47 and $49), by the table's index: the kind less one in 7 bits ---- */

static bool own_record_kind(unsigned index)
{
    return index == dispatch_kind(0x3Fu) - 1u || index == dispatch_kind(0x47u) - 1u || index == dispatch_kind(0x49u) - 1u;
}

static void emit(void)
{
    scan_streams();
    lists();
    block_lists_static();
    tg_print("\nconst Stage8Data stage8_data = {\n");

    /* the leaper: the leap is 0 to 4 (its one writer, stage8_leaper.c face_and_choose, sets 0 to 4), the facing 0 or 1 */
    tg_print("    .leaper_list = leaper_list,\n");
    tg_u8_array("leaper_choices", 16, leaper_choice);
    tg_print("    .leaper_leaps = {");
    for (unsigned facing = 0; facing < 2u; facing++) {
        tg_print("\n        {");
        for (unsigned leap = 0; leap < 5u; leap++) {
            Stage8Speed s = stage8_leaper_leap(facing, leap);

            tg_print(" { %d, %d },", s.vx, s.vy);
        }
        tg_print(" },");
    }
    tg_print("\n    },\n");
    tg_u8_array("leaper_frames", 2, leaper_frame);

    /* the nest and its whip */
    tg_u8_array("nest_turn_columns", 128, nest_turn_column);
    tg_i16_array("nest_bounces", 128, nest_bounce);
    tg_print("    .nest_open_list = nest_open_list,\n    .nest_home_list = nest_home_list,\n");
    tg_u8_array("nest_burst_waits", STAGE8_WHIP_PIECES, nest_burst_wait);
    tg_u8_array("whip_frames", 256, whip_frame);
    tg_u16_array("whip_phase_steps", 4, whip_phase_step);

    tg_print("    .decoration_list = decoration_list,\n    .grower_list = grower_list,\n");
    tg_u8_array("grower_half_heights", 256, grower_half_height);
    tg_print("    .rider_list = rider_list,\n");

    /* the thrower, its axe and its part */
    list_refs("thrower_lists", "thrower_list", STAGE8_THROWER_LISTS);
    tg_u8_array("thrower_faces_in_state", 256, thrower_faces);
    tg_i16_array("thrower_walk_speeds", 128, thrower_walk_speed);
    tg_i16_array("thrower_stride_speeds", 128, thrower_stride_speed);
    tg_u8_array("thrower_waits", 256, thrower_wait);
    tg_u8_array("thrower_moves", 256, thrower_move);
    kick_array("thrower_part_kicks", 128, part_kick);
    tg_i16_array("thrower_bounces", 128, thrower_bounce);
    tg_u8_array("thrower_piece_counts", STAGE8_DYING_PIECES, thrower_piece_count);
    kick_array("thrower_piece_kicks", STAGE8_DYING_PIECES, piece_kick);
    kick_array("axe_first_kicks", 128, axe_first_kick);
    tg_i16_array("axe_speeds", 128, axe_speed);
    tg_i16_array("axe_lob_speeds", 128, axe_lob_speed);
    tg_print("    .axe_returns = {");
    for (unsigned i = 0; i < 64u; i++) {
        Stage8Ease e = stage8_axe_return(i);

        tg_print("%s{ %d, %d },", i % 8 == 0 ? "\n        " : " ", e.step, e.target);
    }
    tg_print("\n    },\n");
    tg_i16_array("part_leap_speeds", 256, part_leap_speed);

    /* the bone pile: the fall and rise-again lists are by the start argument's low four bits of the kind $3E records of the stage's
       streams */
    tg_u8_array("bones_first_frames", 2, bones_first_frame);
    list_refs("bones_rise_lists", "bones_rise_list", 2);
    tg_i16_array("bones_walk_speeds", 128, bones_walk_speed);
    tg_print("    .bones_fall_lists = {");
    for (unsigned i = 0; i < 16u; i++)
        if (bones_arg_nibbles[i])
            tg_print("\n        [%u] = bones_fall_list_%u,", i, i);
    tg_print("\n    },\n    .bones_rise_again_lists = {");
    for (unsigned i = 0; i < 16u; i++)
        if (bones_arg_nibbles[i])
            tg_print("\n        [%u] = bones_rise_again_list_%u,", i, i);
    tg_print("\n    },\n    .bones_walk_list = bones_walk_list,\n");
    box_array("bones_boxes", 64, bones_box);

    tg_u8_array("sections_by_side", 2, section_by_side);

    /* the senders, the follower and the roamer */
    tg_u16_array("spawner_waits", 128, spawner_wait);
    tg_u16_array("spawner_retries", 128, spawner_retry);
    tg_print("    .follower_lists = {");
    for (unsigned pick = 0; pick < 128u; pick++)
        if (follower_pick(pick))
            tg_print("\n        [%u] = follower_list_%u,", pick, pick);
    tg_print("\n    },\n");
    tg_u8_array("sender_min_xs", 256, sender_min_x);
    tg_u8_array("sender_min_ys", 256, sender_min_y);
    tg_print("    .sender_places = {");
    for (unsigned i = 0; i < 256u; i++) {
        Stage8SendPlace p = stage8_sender_place((uint8_t)i);

        tg_print("%s{ 0x%02X, 0x%04X, 0x%02X },", i % 4 == 0 ? "\n        " : " ", p.x_low, (unsigned)(p.y_screen << 8 | p.y_low), p.arg);
    }
    tg_print("\n    },\n    .roamer_offsets = {");
    for (unsigned i = 0; i < 64u; i++) {
        Stage8Offset o = stage8_roamer_offset(i);

        tg_print("%s{ 0x%04X, 0x%04X },", i % 4 == 0 ? "\n        " : " ", o.x, o.y);
    }
    tg_print("\n    },\n");
    tg_u8_array("roamer_part_delays", 256, roamer_part_delay);

    /* the lift's program */
    tg_print("    .own_records = {");
    for (unsigned i = 0; i < 128u; i++)
        if (own_record_kind(i)) {
            Stage8OwnRecord r = stage8_own_record((uint8_t)(i + 1u));

            tg_print("\n        [%u] = { true, { 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X } },",
                     i, r.touch_hit, r.touch_value, r.health, r.hitbox_on, r.damage_row, r.half_w, r.half_h, r.sprite_set, r.frame,
                     r.loop_flags, r.pace, r.hit_status, r.hit_reaction);
        }
    tg_print("\n    },\n");
    list_refs("carrier_lists", "carrier_list", 4);
    tg_print("    .carrier_boxes = {");
    for (unsigned i = 0; i < 256u; i++) {
        Stage8CarrierBox b = stage8_carrier_box((uint8_t)(i + 0x43u));

        tg_print("%s{ 0x%02X, 0x%02X, 0x%02X, 0x%02X },", i % 4 == 0 ? "\n        " : " ", b.dx, b.dy, b.touch_hit, b.touch_value);
    }
    tg_print("\n    },\n    .lift_speeds = {");
    for (unsigned i = 0; i < 256u; i++) {
        Stage8LiftSpeed s = stage8_lift_speed((uint8_t)i);

        tg_print("%s{ %d, %d },", i % 4 == 0 ? "\n        " : " ", (int)s.vx_low, (int)(int16_t)(uint16_t)(s.vy_high << 8 | s.vy_low));
    }
    tg_print("\n    },\n    .lift_list = lift_list,\n    .lift_room_pieces = {");
    for (unsigned i = 0; i < 16u; i++) {
        Stage8LiftPiece p = stage8_lift_room_piece(0x10u + i);

        tg_print("\n        { 0x%02X, 0x%04X, 0x%02X },", p.x_low, p.level_y, p.arg);
    }
    tg_print("\n    },\n");
    tg_u8_array("block_lines", STAGE8_BLOCKS, block_line);
    tg_u8_array("block_waits", STAGE8_BLOCKS, block_wait);
    tg_print("    .block_tiles_places = {");
    for (unsigned i = 0; i < STAGE8_BLOCKS; i++) {
        MapPlace p = stage8_block_tiles_place((uint8_t)i);

        tg_print("%s{ %u, %u },", i % 8 == 0 ? "\n        " : " ", p.column, p.row);
    }
    tg_print("\n    },\n");

    /* the stage's bank $19 */
    tg_u8_array("chain_waits", 256, chain_wait);
    tg_u16_array("chain_follow_speeds", 256, chain_follow_speed);
    tg_u16_array("chain_swings", 128, chain_swing);
    tg_i16_array("chain_drops", 256, chain_drop);
    tg_print("    .hidden_records = {");
    for (unsigned i = 0; i < 256u; i++) {
        Stage8HiddenRecord r = stage8_hidden_record((uint8_t)i);

        tg_print("%s{ 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, %s },", i % 2 == 0 ? "\n        " : " ", r.half_w, r.half_h,
                 r.dx, r.dy, r.wait, r.kind, r.frame, r.rise, r.kneel ? "true" : "false");
    }
    tg_print("\n    },\n");
    tg_u8_array("hidden_keys_by_item", 256, hidden_key_of_item);

    /* the stage's bank $0C */
    tg_print("    .block_lists = {");
    for (unsigned list = 0; list < 128u; list++)
        if (block_list_drawn(list))
            tg_print("\n        [%u] = { block_cells_%u, %u },", list, list, block_cells[list]);
    tg_print("\n    },\n    .tile_masks = {");
    /* The records are the rows of the wall kind $5B eats away: its row starts at 0 (state 2) and counts up while under ROWS ($12)
       (object/stage8_bank0c.c kind_5b, the only writer of the row), and a record is 5 bytes at the row times 5 in a byte. The table
       of records ($DF83) has room for 25 before the bank's end at $E000; the rows the code gives are 18 of them. Taking the byte's
       whole range read bytes past the bank's end, which no load of the context wrote (the core's two fills differed). */
    for (unsigned record = 0; record < STAGE8_MASK_RECORDS; record++) {
        tg_print("\n        {");
        for (unsigned which = 0; which < 3u; which++) {
            Stage8TileMask m = stage8_tile_mask((uint8_t)record, which);

            tg_print(" { { { %u, %u }, { %u, %u }, { %u, %u }, { %u, %u } }, 0x%04X, %s },", m.words[0].tile, m.words[0].word, m.words[1].tile,
                     m.words[1].word, m.words[2].tile, m.words[2].word, m.words[3].tile, m.words[3].word, m.mask, m.used ? "true" : "false");
        }
        tg_print(" },");
    }
    tg_print("\n    },\n");
    tg_u16_array("scene_level_words", 8, scene_level_word);
    tg_print("    .scene_step_sounds = %s,\n", stage8_scene_step_sounds() ? "true" : "false");
    tg_i16_array("scene_debris_steps", 16, scene_debris_step);
    speed_pairs("scene_piece_speeds", 4, scene_piece_speed);
    tg_print("    .scene_piece_steps = {");
    for (unsigned i = 0; i < 128u; i++) {
        Stage8Step s = stage8_scene_piece_step((uint8_t)i);

        tg_print("%s{ %d, %d },", i % 8 == 0 ? "\n        " : " ", (int)(int8_t)s.x * 256, (int)(int8_t)s.y * 256);
    }
    tg_print("\n    },\n");

    /* the cart */
    tg_u8_array("cart_wall_pushes", 256, cart_wall_push);
    tg_u8_array("cart_heights", 16, cart_height);

    /* the bone pillar */
    tg_u8_array("pillar_hit_dx", 256, pillar_hit_dx);
    tg_i16_array("pillar_shifts", 2, pillar_shift);
    tg_u16_array("pillar_waits", 4, pillar_wait);
    tg_u16_array("pillar_turn_waits", 4, pillar_turn_wait);
    list_refs("pillar_turn_lists", "pillar_turn_list", 2);
    tg_u8_array("pillar_breaths", 16, pillar_breath);
    tg_u8_array("pillar_repeats", 256, pillar_repeat);
    tg_u8_array("pillar_variants", 2, pillar_variant);
    tg_u8_array("pillar_breath_kinds", 256, pillar_breath_kind);
    tg_print("    .pillar_breath_lists = {");
    for (unsigned at = 0; at < 256u; at++)
        if (breath_list_reached(at))
            tg_print("\n        [0x%02X] = pillar_breath_list_%02X,", at, at);
    tg_print("\n    },\n");
    list_refs("pillar_dying_lists", "pillar_dying_list", 2);

    /* the flier and the burner */
    speed_pairs("flier_speeds", 64, flier_speed);
    tg_print("    .flier_lists = {");
    for (unsigned pick = 0; pick < 128u; pick++)
        if (flier_pick(pick))
            tg_print("\n        [%u] = flier_list_%u,", pick, pick);
    tg_print("\n    },\n");
    tg_i16_array("burner_steps", 256, burner_step);
    tg_print("    .burner_list = burner_list,\n");
    box_array("burner_boxes", 64, burner_box);

    /* the lobber */
    tg_u8_array("lobber_first_waits", 256, lobber_first_wait);
    tg_i16_array("lobber_step_speeds", 256, lobber_step_speed);
    list_refs("lobber_lists", "lobber_list", 4);
    tg_u8_array("lobber_rests", 4, lobber_rest);
    tg_i16_array("lobber_leap_speeds", 128, lobber_leap_speed);
    tg_print("    .lobber_pieces = {");
    for (unsigned i = 0; i < 32u; i++) {
        Stage8LobberPiece p = stage8_lobber_piece(i);

        tg_print("%s{ 0x%02X, 0x%02X, %d, %d },", i % 2 == 0 ? "\n        " : " ", p.list, p.wait, p.vx, p.vy);
    }
    tg_print("\n    },\n");
    tg_print("};\n");
}

TG_UNIT(tg_stage8, "stage8_data", "data/stage8_data.h", load, emit, false);
