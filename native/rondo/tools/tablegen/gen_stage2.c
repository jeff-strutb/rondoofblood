/*
 * gen_stage2.c: zStage 2's objects' tables (src/data/stage2_data.h), read in stage 2's context (StageLoad of stage 2, not secret:
 * the route object/loop.c objects_stage_bind binds stage2_objects for) with the extraction readers (read/data/stage2_a_tables.c,
 * stage2_b_tables.c, stage2_c_tables.c). The three files' tables are all in the objects' overlay of sector 0519 ($A000 to $DFFF)
 * and the stage overlay ($9C1A), and the water's tiles in bank $14, which that StageLoad leaves loaded.
 *
 * Each table's domain is set where it is filled (below); the schema's array lengths (data/stage2_data.h) are the same numbers.
 */
#include <stdlib.h>
#include <string.h>

#include "data/object_tables.h"
#include "data/stage2_a_tables.h"
#include "data/stage2_b_tables.h"
#include "data/stage2_c_tables.h"
#include "tablegen.h"

#define STAGE 2u
#define OVERLAY OVERLAY_SECTOR_0519

/* The schema's lengths (src/data/stage2_data.h). */
#define A_LIST_COUNT 18u
#define A_NUMBER_LISTS 11u
#define A_THROWS 7u                     /* the throwing list's steps to frame $1D or later: checked below (throws_count) */

/* Each table's entry count: the table's own extent on the disc (the next table or code starts where it ends, as the dump of the
   overlay shows), which the game's own start arguments and counters stay under (checked below where the stream gives them). */
#define A_FALL_LISTS 4u                 /* B14D: the walker starts four pieces, PIECE_NUMBER 0 to 3; the lists lie from B155 */
#define A_RELEASE_SPEEDS 4u             /* B125 to B135, a row of four bytes a piece */
#define A_TURN_LISTS 2u                 /* B498: two words, the lists lie from B49C */
#define A_LAND_SPEEDS 6u                /* B83A to B852, BLOCK_BOUNCES 0 to 5 */
#define A_WATER_LEVELS 32u              /* BBB1 to BBF1: four distance steps of eight clock counts */
#define A_LAUNCH_ANGLES 3u              /* BC2B to BC2E: kind $43 is started three times (object/stage2_a_things.c, argument 0 to 2) */
#define A_PLAYER_SIDE_SPEEDS 12u        /* C0BD to C0D5: the places 0, 1, 2, 4, 6 and $0B of kind $4E, each with its side */
#define A_BOXES 6u                      /* C1A1 to C1C5: six tables of six bytes */
#define A_BOX_ROWS 57u                  /* C1C5 to C1FE (code from C1FE): the frames $29 to $61 */
#define A_FIRST_BOX_FRAME 0x29u
#define B_RUBBLE_LISTS 2u               /* C38C: two words, the lists lie from C390 */
#define B_PICTURE_LISTS 3u              /* C4A1: three words (by the byte offset 0, 2, 4), the lists lie from C4A7 */
#define B_DOOR_SCRIPTS 6u               /* 9C1A to 9C20: the stage's section scripts, three sections of two characters; the section order table starts at 9C20 */
#define C_PIECE_RECORDS 6u              /* B07E to B0DE, sixteen bytes a record */
#define C_PIECE_SPEEDS 5u               /* a record's sixteen bytes after its six: five pairs */
#define C_PIECE_TAKES_HIT 32u           /* B0DE to B0FE: two rows of sixteen hit types */
#define C_PIECE_SLOTS 6u                /* C85E, C864, C870: six slots ($10 to $15) */
#define C_BUBBLE_FIRST_ROWS 2u          /* C97C to C97E (code from C97E): the emitter's start arguments 0 and 1 */
#define C_BUBBLE_MOTIONS 8u             /* CAE4 to CB04: four places for each of the two first rows */
#define C_BUBBLE_SWINGS 4u              /* CB04 to CB0C */
#define C_CHAIN_SEGMENTS 8u             /* CE67, CE6F, D2A6, D2AE, D2D6: eight segments (the chain's slots $10 to $17) */
#define C_REMAINS_PLACES 8u             /* D2B6 to D2D6: four bytes a place */
#define C_DRIP_OFFSETS 4u               /* D72C to D734 (code from D734) */
#define C_DRIP_PICKS 8u                 /* the original's pick is a random number's low three bits: it reads four words on into the code (stage02_objects_g.c:321-323) */
#define C_SPAWN_ROWS 2u                 /* C97A to C97C */
#define C_SPAWN_POINTS 16u              /* CA99 to CAD9, four bytes a point */

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, false, character, fill);
}

static uint16_t word(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

/* ---- the object stream, for the start arguments the list tables are reached by ---- */

#define STREAM_SECTIONS_MAX 64u
#define STREAM_RECORDS_MAX 1024u
#define STREAM_NONE 0xFFFFu             /* a section's pointer, and a record's position, that end the sections and a stream */

/* The kind's entry in the stage's dispatch (object/stage2.c): a kind from $81 on goes round to the table's start again. */
static unsigned dispatch_entry(uint8_t kind)
{
    return kind == 0 ? 0 : (((unsigned)kind - 1u) & 0x7Fu) + 1u;
}

/* Walks every record of every section of the stage's stream (the sections' table lists them to a pointer of $FFFF, as the probe
   of sections 0 to 23 finds: sections 0 to 8 are real, from 9 on read $FFFF) and calls `each` for it. */
static void stream_walk(void (*each)(unsigned section, unsigned index, const StreamRecord *r, void *with), void *with)
{
    object_tables_overlay(OVERLAY);
    for (unsigned s = 0;; s++) {
        StreamSection section = stream_section(s);

        if (section.pointer == STREAM_NONE)
            break;
        if (s == STREAM_SECTIONS_MAX)
            tg_fail("stage 2's stream has no last section within %u", STREAM_SECTIONS_MAX);
        for (unsigned i = 0;; i++) {
            StreamRecord r = stream_record((uint16_t)(section.pointer + 10u * i));

            if (r.position == STREAM_NONE)
                break;
            if (i == STREAM_RECORDS_MAX)
                tg_fail("stage 2's stream section %u has no end within %u records", s, STREAM_RECORDS_MAX);
            each(s, i, &r, with);
        }
    }
}

#define KIND_BREAKS_30 0x30u            /* kinds $30 and $31 become the kind their start argument names (object/stage2_a.c break_into_piece) */
#define KIND_BREAKS_31 0x31u
#define KIND_PICTURE_LIST 0x3Fu         /* StepListByStartArg: picture_list(start_arg) */
#define KIND_RUBBLE 0x4Fu               /* FallingRubble: rubble_list(start_arg) */
#define KIND_LAUNCH 0x43u               /* the launched piece: launch_angle(start_arg) */
#define KIND_PIECE 0x42u                /* the broken piece: its record by start_arg << 4 */
#define KIND_BUBBLE 0x2Fu               /* the bubble: its first row by start_arg */
#define KIND_EMITTER 0x2Eu              /* the bubble emitter: its spawn row by start_arg */
#define KIND_FLAG_SETS_ARG 0x41u        /* MarkOtherWhenFlag: sets the low digit of another object's start argument */

typedef struct Reach {
    unsigned entry;                     /* the dispatch entry whose start arguments are wanted */
    bool seen[256];
} Reach;

static void reach_collect(unsigned section, unsigned index, const StreamRecord *r, void *with)
{
    Reach *reach = with;
    unsigned entry = dispatch_entry(r->kind);

    (void)index;
    (void)section;
    if (r->handler != 0 && r->handler != 5)
        return;                         /* only the handlers that place an object (0 and 5) give a kind */
    if (entry == reach->entry)
        reach->seen[r->start_arg] = true;
    else if ((entry == KIND_BREAKS_30 || entry == KIND_BREAKS_31) && dispatch_entry(r->start_arg) == reach->entry)
        reach->seen[r->start_arg] = true;   /* it becomes the kind with its start argument kept */
}

/* The start arguments of the objects of kind entry `entry` the stream places (or places as kind $30 or $31 to become it). */
static void stream_reach(unsigned entry, bool seen[256])
{
    static Reach reach;

    memset(&reach, 0, sizeof reach);
    reach.entry = entry;
    stream_walk(reach_collect, &reach);
    memcpy(seen, reach.seen, sizeof reach.seen);
}

/* Fails when a kind $41 record could rewrite the start argument of a record that places a kind of `entry` (it sets the low digit of
   the start argument of the object in the slot its own start argument names; the arguments the walk collects are those placed). */
typedef struct Rewrite {
    unsigned entry;
    unsigned section_of_flag[64], slot_of_flag[64], flags;
    unsigned section_of_target[128], slot_of_target[128], targets;
} Rewrite;

static void rewrite_collect(unsigned section, unsigned index, const StreamRecord *r, void *with)
{
    Rewrite *w = with;

    (void)index;
    if (dispatch_entry(r->kind) == KIND_FLAG_SETS_ARG && w->flags < 64u) {
        w->section_of_flag[w->flags] = section;
        w->slot_of_flag[w->flags++] = r->start_arg;
    }
    if (dispatch_entry(r->kind) == w->entry && w->targets < 128u) {
        w->section_of_target[w->targets] = section;
        w->slot_of_target[w->targets++] = r->slot;
    }
}

static void rewrite_check(unsigned entry)
{
    static Rewrite w;

    memset(&w, 0, sizeof w);
    w.entry = entry;
    stream_walk(rewrite_collect, &w);
    for (unsigned f = 0; f < w.flags; f++)
        for (unsigned t = 0; t < w.targets; t++)
            if (w.section_of_flag[f] == w.section_of_target[t] && w.slot_of_flag[f] == w.slot_of_target[t])
                tg_fail("a kind $41 record rewrites the start argument of a kind $%02X record", entry);
}

static bool is_entry(uint8_t kind, unsigned entry)
{
    return dispatch_entry(kind) == entry;
}

/* The kinds objects of stage 2 become by table (a piece's record, a segment's debris, a thrown object, the burst's), which must
   not be one whose start argument picks a list in the tables here: a kind of those would be reached with arguments the stream
   does not give. */
static void becomes_check(unsigned throws)
{
    for (unsigned i = 0; i < 16u; i++) {
        uint8_t kind = stage2_piece_record_byte(4, (uint8_t)(i << 4));

        if (is_entry(kind, KIND_PICTURE_LIST) || is_entry(kind, KIND_RUBBLE))
            tg_fail("piece record %u becomes a kind whose start argument picks a list", i);
    }
    for (unsigned i = 0; i < 8u; i++) {
        uint8_t kind = stage2_segment_kind((uint8_t)i);

        if (is_entry(kind, KIND_PICTURE_LIST) || is_entry(kind, KIND_RUBBLE))
            tg_fail("segment %u's debris is a kind whose start argument picks a list", i);
    }
    for (unsigned i = 0; i < throws; i++) {
        uint8_t kind = stage2_a_bytes(S2A_THROW_KINDS)[i];

        if (is_entry(kind, KIND_PICTURE_LIST) || is_entry(kind, KIND_RUBBLE))
            tg_fail("throw %u starts a kind whose start argument picks a list", i);
    }
}

/* ---- stage 2 slice A ---- */

/* The lists the kinds step that no table picks, in the order of the schema's Stage2AList. */
static const Stage2ATable a_lists[A_LIST_COUNT] = {
    S2A_LIST_THROWN_PIECE, S2A_LIST_BREAK_AT_FIVE, S2A_LIST_FALL_OR_LEAVE, S2A_LIST_WALK_START, S2A_LIST_JUMP_LAND,
    S2A_LIST_WALK_STEP, S2A_LIST_THROW, S2A_LIST_WALK_NEAR, S2A_LIST_TO_STATE_2, S2A_LIST_FOLLOW, S2A_LIST_COUNT_OUT,
    S2A_LIST_SWAY, S2A_LIST_DROP_THREE, S2A_LIST_SOUND_AT_NINE, S2A_LIST_FOLLOW_BELOW, S2A_LIST_FLY, S2A_LIST_CLEAR,
    S2A_LIST_STEP_46,
};

/* The walker (kind $22) throws once at each step of its throwing list that changes frame to $1D or later (state_6 of
   object/stage2_a_walker.c), THROW_NUMBER counting them from 0 and the walker cleared at the list's end: so its throw number
   is under the count of such steps, which is the length of the tables it indexes. */
#define THROW_FIRST_FRAME 0x1Du
static unsigned throws_count(void)
{
    const uint8_t *list = stage2_a_bytes(S2A_LIST_THROW);
    unsigned n = 0;

    for (unsigned pair = 0; pair < 128u && list[2u * pair] != 0; pair++)
        if (list[2u * pair + 1u] >= THROW_FIRST_FRAME)
            n++;
    return n;
}

static void a_lists_emit(void)
{
    char name[48];

    for (unsigned i = 0; i < A_LIST_COUNT; i++) {
        snprintf(name, sizeof name, "a_list_%u", i);
        tg_frame_list(name, stage2_a_bytes(a_lists[i]));
    }
    /* Kind $33's list words by PIECE_NUMBER: the number is only ever one of the four the walker's StartFourPieces gives (0 to 3). */
    for (unsigned i = 0; i < 4u; i++) {
        snprintf(name, sizeof name, "a_fall_list_%u", i);
        tg_frame_list(name, stage2_a_list_by_word(S2A_FALL_LISTS, i));
    }
    /* Kind $22's turn lists by (WALK_SIDE xor facing), each 0 or 1 (WALK_SIDE is set to 0, flipped, or the player's side in a
       bit; the walker's facing is only ever set to the player's side in a bit, from a start of 0). */
    for (unsigned i = 0; i < 2u; i++) {
        snprintf(name, sizeof name, "a_turn_list_%u", i);
        tg_frame_list(name, stage2_a_list_by_word(S2A_TURN_LISTS, i));
    }
    /* Kind $4E's lists by the number a state names (0, 2, 4, 6, 8, $A, $C, $E, $10, $12, $14: object/stage2_a_big.c), by half. */
    for (unsigned i = 0; i < A_NUMBER_LISTS; i++) {
        snprintf(name, sizeof name, "a_number_list_%u", i);
        tg_frame_list(name, stage2_a_list_by_word(S2A_NUMBER_LISTS, i));
    }
}

static void a_speeds(const char *field, Stage2ATable table, unsigned count)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        const uint8_t *row = stage2_a_bytes(table) + (uint8_t)(i << 2);

        tg_print("%s{ %d, %d },", i % 4 == 0 ? "\n        " : " ", (int)(int16_t)word(row), (int)(int16_t)word(row + 2));
    }
    tg_print("\n    },\n");
}

static void a_words(const char *field, Stage2ATable table, unsigned count, bool is_signed)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        uint16_t w = word(stage2_a_bytes(table) + 2u * i);

        if (is_signed)
            tg_print("%s%d,", i % 8 == 0 ? "\n        " : " ", (int)(int16_t)w);
        else
            tg_print("%s0x%04X,", i % 8 == 0 ? "\n        " : " ", w);
    }
    tg_print("\n    },\n");
}

static void a_bytes(const char *field, Stage2ATable table, unsigned count)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++)
        tg_print("%s0x%02X,", i % 16 == 0 ? "\n        " : " ", stage2_a_bytes(table)[i]);
    tg_print("\n    },\n");
}

static void a_pairs(const char *field, Stage2ATable table, unsigned count)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++)
        tg_print("%s{ 0x%02X, 0x%02X },", i % 4 == 0 ? "\n        " : " ", stage2_a_bytes(table)[i << 1],
                 stage2_a_bytes(table)[(i << 1) + 1u]);
    tg_print("\n    },\n");
}

static void list_array(const char *field, const char *prefix, unsigned count)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++)
        tg_print(" %s_%u,", prefix, i);
    tg_print(" },\n");
}

/* The tables above are cut to their own entries; the game's data must stay inside them: the box rows name a box of the six, every
   frame of the lists kind $4E steps (and its frame $32, object/stage2_a_big.c) has a row, and the pieces the walker and the head
   start are numbered inside the piece tables. */
static void a_checks(void)
{
    for (unsigned i = 0; i < A_BOX_ROWS; i++)
        if (stage2_a_bytes(S2A_BOX_ROWS)[i] >= A_BOXES)
            tg_fail("stage 2's box row %u names box %u of %u", i, stage2_a_bytes(S2A_BOX_ROWS)[i], A_BOXES);
    for (unsigned n = 0; n < A_NUMBER_LISTS; n++) {
        const uint8_t *list = stage2_a_list_by_word(S2A_NUMBER_LISTS, n);

        for (unsigned pair = 0; pair < 128u && list[2u * pair] != 0; pair++) {
            unsigned frame = list[2u * pair + 1u];

            if (frame < A_FIRST_BOX_FRAME || frame >= A_FIRST_BOX_FRAME + A_BOX_ROWS)
                tg_fail("stage 2's kind $4E list %u shows frame $%02X, outside the box rows' frames $29 to $61", n, frame);
        }
    }
}

static void a_emit(void)
{
    unsigned throws = throws_count();

    if (throws != A_THROWS)
        tg_fail("stage 2's walker's throwing list throws %u times, the schema's tables have %u", throws, A_THROWS);
    list_array("a_lists", "a_list", A_LIST_COUNT);
    tg_print("    .a_fall_lists = {");
    for (unsigned i = 0; i < A_FALL_LISTS; i++)
        tg_print("\n        [%u] = a_fall_list_%u,", i, i);
    tg_print("\n    },\n");
    a_speeds("a_release_speeds", S2A_RELEASE_SPEEDS, A_RELEASE_SPEEDS);    /* (uint8_t)(number << 2): rows of four bytes */
    a_speeds("a_bounce_speeds", S2A_BOUNCE_SPEEDS, 8);                     /* (random & 7) << 2 */
    a_words("a_spawn_timers", S2A_SPAWN_TIMERS, 4, false);                 /* (random & 3) << 1 */
    tg_print("    .a_turn_lists = {");
    for (unsigned i = 0; i < A_TURN_LISTS; i++)
        tg_print("\n        [%u] = a_turn_list_%u,", i, i);
    tg_print("\n    },\n");
    a_words("a_side_speeds", S2A_SIDE_SPEEDS, 2, true);                    /* a side in a bit, doubled */
    a_words("a_walk_near_speeds", S2A_WALK_NEAR_SPEEDS, 2, true);          /* WALK_SIDE (0 or 1), doubled */
    a_bytes("a_throw_kinds", S2A_THROW_KINDS, throws);
    a_pairs("a_throw_speeds", S2A_THROW_SPEEDS, throws);
    a_speeds("a_land_speeds", S2A_LAND_SPEEDS, A_LAND_SPEEDS);             /* (uint8_t)(BLOCK_BOUNCES << 2) */
    a_bytes("a_sway_speeds", S2A_SWAY_SPEEDS, 2);                          /* SWAY_SIDE: only ever flipped between 0 and 1 */
    a_bytes("a_attack_order", S2A_ATTACK_ORDER, 8);                        /* ATTACK_NEXT & 7 */
    a_bytes("a_drip_times", S2A_DRIP_TIMES, 8);                            /* row < 8 */
    a_pairs("a_drip_speeds", S2A_DRIP_SPEEDS, 8);
    a_words("a_water_levels", S2A_WATER_LEVELS, A_WATER_LEVELS, false);    /* the even row: (distance >> 2 & $F0) + 2 * (clock & 7), at most $3E */
    a_bytes("a_launch_angles", S2A_LAUNCH_ANGLES, A_LAUNCH_ANGLES);        /* the start argument, 0 to 2 */
    tg_print("    .a_bursts = {");
    for (unsigned p = 0; p < 2u; p++) {
        const uint8_t *t = stage2_a_bytes(S2A_BURST);

        tg_print("\n        { 0x%02X, 0x%02X, %d, %d },", t[p], t[2u + p], (int)(int16_t)(t[4u + p] << 8 | t[6u + p]),
                 (int)(int16_t)(t[8u + p] << 8 | t[10u + p]));
    }
    tg_print("\n    },\n");
    a_words("a_player_side_speeds", S2A_PLAYER_SIDE_SPEEDS, A_PLAYER_SIDE_SPEEDS, true);    /* side ^ place: at most $0B */
    a_words("a_slow_steps", S2A_SLOW_STEPS, 2, true);                      /* the facing in a bit, doubled */
    a_words("a_leap_speeds", S2A_LEAP_SPEEDS, 2, true);                    /* the player's side in a bit, doubled */
    a_bytes("a_box_rows", S2A_BOX_ROWS, A_BOX_ROWS);                       /* the frame less $29 */
    tg_print("    .a_boxes = {");                                           /* the row, a byte from the table */
    for (unsigned row = 0; row < A_BOXES; row++)
        tg_print("%s{ 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X },", row % 2 == 0 ? "\n        " : " ",
                 stage2_a_bytes(S2A_BOX_DX)[row], stage2_a_bytes(S2A_BOX_DY)[row], stage2_a_bytes(S2A_BOX_HALF_W)[row],
                 stage2_a_bytes(S2A_BOX_HALF_H)[row], stage2_a_bytes(S2A_BOX_WORK_C)[row], stage2_a_bytes(S2A_BOX_WORK_B)[row]);
    tg_print("\n    },\n");
    list_array("a_number_lists", "a_number_list", A_NUMBER_LISTS);
}

/* ---- stage 2 slice B ---- */

/* The burst (kind $4E) starts kind $4F objects with these start arguments, and the stream places none (checked): the arguments
   under B_RUBBLE_LISTS, as the stream's kind $3F records' are the byte offsets of the picture table's three words. */
static void b_checks(const bool rubble_seen[256], const bool picture_seen[256])
{
    for (unsigned p = 0; p < 2u; p++)
        if (stage2_a_bytes(S2A_BURST)[p] >= B_RUBBLE_LISTS)
            tg_fail("stage 2's burst starts kind $4F with start argument $%02X, past the table's %u lists", stage2_a_bytes(S2A_BURST)[p], B_RUBBLE_LISTS);
    for (unsigned a = 0; a < 256u; a++) {
        if (rubble_seen[a] && a >= B_RUBBLE_LISTS)
            tg_fail("stage 2's stream places kind $4F with start argument $%02X, past the table's %u lists", a, B_RUBBLE_LISTS);
        if (picture_seen[a] && ((a & 1u) != 0 || (a >> 1) >= B_PICTURE_LISTS))
            tg_fail("stage 2's stream places kind $3F with start argument $%02X, which is no word of the table's %u", a, B_PICTURE_LISTS);
    }
}

static void b_lists_emit(void)
{
    char name[48];

    for (unsigned i = 0; i < B_RUBBLE_LISTS; i++) {
        snprintf(name, sizeof name, "b_rubble_list_%u", i);
        tg_frame_list(name, rubble_list((uint8_t)i));
    }
    tg_frame_list("b_puff_list", puff_list());
    for (unsigned i = 0; i < B_PICTURE_LISTS; i++) {
        snprintf(name, sizeof name, "b_picture_list_%u", i);
        tg_frame_list(name, picture_list((uint8_t)(i << 1)));
    }
    tg_frame_list("b_raft_list", raft_list());
}

static void b_emit(void)
{
    tg_print("    .b_rubble_lists = {");
    for (unsigned i = 0; i < B_RUBBLE_LISTS; i++)
        tg_print("\n        [%u] = b_rubble_list_%u,", i, i);
    tg_print("\n    },\n    .b_puff_list = b_puff_list,\n    .b_picture_lists = {");
    for (unsigned i = 0; i < B_PICTURE_LISTS; i++)
        tg_print("\n        [%u] = b_picture_list_%u,", i, i);
    tg_print("\n    },\n    .b_flicker_scripts = {");
    for (unsigned row = 0; row < 16u; row++)
        tg_print("%s0x%02X,", row % 16 == 0 ? "\n        " : " ", flicker_script(row));
    tg_print("\n    },\n    .b_door_scripts = {");
    for (unsigned row = 0; row < B_DOOR_SCRIPTS; row++)
        tg_print("%s0x%02X,", row % 16 == 0 ? "\n        " : " ", door_script((uint8_t)row));
    /* the wave place, 0 to 15 (the caller's (level >> 1) & $0F xor $0F), and the row's low three bits */
    tg_print("\n    },\n    .b_water_wave_rows = {");
    for (unsigned wave = 0; wave < 16u; wave++) {
        tg_print("\n        {");
        for (unsigned row = 0; row < 8u; row++) {
            const uint8_t *p = water_wave_row((uint8_t)wave, row);

            tg_print("\n            {{");
            for (unsigned i = 0; i < 8u; i++)
                tg_print(" 0x%04X,", word(p + 2u * i));
            tg_print(" }},");
        }
        tg_print("\n        },");
    }
    tg_print("\n    },\n    .b_water_merge_rows = {");
    for (unsigned wave = 0; wave < 4u; wave++) {
        const uint8_t *p = water_merge_row((uint8_t)wave);

        tg_print("\n        {{");
        for (unsigned i = 0; i < 8u; i++)
            tg_print(" 0x%04X,", word(p + 2u * i));
        tg_print(" }},");
    }
    tg_print("\n    },\n    .b_raft_list = b_raft_list,\n    .b_raft_bob_ys = {");
    for (unsigned step = 0; step < 16u; step++)       /* the bob's steps 1 to BOB_END less 1 are read; 0 is not (object/stage2_b_raft.c) */
        tg_print("%s0x%02X,", step % 16 == 0 ? "\n        " : " ", raft_bob_y((uint8_t)step));
    tg_print("\n    },\n");
}

/* ---- stage 2 slice C ---- */

#define C_FLIER_LISTS 3u
#define C_HEAD_LISTS 3u                 /* the head's list number: 0, then 1 and 2 as its state moves on (object/stage2_c_chain.c head_attacks) */

static void c_lists_emit(void)
{
    char name[48];

    tg_frame_list("c_bubble_list", stage2_bubble_list());
    for (unsigned i = 0; i < C_HEAD_LISTS; i++) {
        snprintf(name, sizeof name, "c_head_list_%u", i);
        tg_frame_list(name, stage2_head_list((uint8_t)(i << 1)));
    }
    tg_frame_list("c_wobbling_list", stage2_wobbling_list());
    for (unsigned i = 0; i < C_FLIER_LISTS; i++) {
        snprintf(name, sizeof name, "c_flier_list_%u", i);
        tg_frame_list(name, stage2_flier_list(i));
    }
    tg_frame_list("c_bubble_picture_list", stage2_bubble_picture_list());
    tg_frame_list("c_sink_list", stage2_sink_list());
    tg_frame_list("c_wait_list", stage2_wait_list());
}

static uint8_t u8_piece_frame(unsigned i) { return stage2_piece_slot_frame((uint8_t)i); }
/* The reference holds the first row of the bubble motions and of the emitter points as a byte offset into tables of four-byte entries
   (a multiple of four); the game's tables hold the entry it names. */
static uint8_t entry_of_four_byte_offset(uint8_t offset, const char *what, unsigned i)
{
    if (offset % 4u != 0)
        tg_fail("stage 2's %s %u is the byte offset %02X, not a multiple of four", what, i, offset);
    return (uint8_t)(offset / 4u);
}
static uint8_t u8_bubble_first_row(unsigned i) { return entry_of_four_byte_offset(stage2_bubble_first_row((uint8_t)i), "bubble first row", i); }
static uint8_t u8_chain_piece(unsigned i) { return stage2_chain_piece((uint8_t)i); }
static uint8_t u8_chain_frame(unsigned i) { return stage2_chain_frame((uint8_t)i); }
static uint8_t u8_segment_wait(unsigned i) { return stage2_segment_wait((uint8_t)i); }
static uint8_t u8_segment_kind(unsigned i) { return stage2_segment_kind((uint8_t)i); }
static uint8_t u8_segment_sound(unsigned i) { return stage2_segment_sound((uint8_t)i); }
static uint8_t u8_spawn_row(unsigned i) { return entry_of_four_byte_offset(stage2_spawn_row((uint8_t)i), "emitter row", i); }
static uint8_t u8_takes_hit(unsigned i) { return stage2_piece_takes_hit((uint8_t)i) ? 1u : 0u; }
static uint16_t u16_speed_x(unsigned i) { return stage2_piece_slot_speed_x((uint8_t)i); }
static uint16_t u16_speed_y(unsigned i) { return stage2_piece_slot_speed_y((uint8_t)i); }
static uint16_t u16_bubble_swing(unsigned i) { return (uint16_t)(stage2_bubble_swing((uint8_t)(i << 1), 0) | stage2_bubble_swing((uint8_t)(i << 1), 1) << 8); }
static uint16_t u16_wobbling_drift(unsigned i) { return (uint16_t)(stage2_wobbling_drift((uint8_t)(i << 1), 0) | stage2_wobbling_drift((uint8_t)(i << 1), 1) << 8); }
static uint16_t u16_drip_offset(unsigned i) { return (uint16_t)(stage2_drip_offset((uint8_t)(i << 1), 0) | stage2_drip_offset((uint8_t)(i << 1), 1) << 8); }
static uint16_t u16_drip_offset_past(unsigned i) { return u16_drip_offset(C_DRIP_OFFSETS + i); }

/* The pieces, bubbles and emitters the stream places (and the start arguments the tables are indexed by) stay inside the tables. */
static void c_checks(const bool piece_seen[256], const bool bubble_seen[256], const bool emitter_seen[256])
{
    for (unsigned a = 0; a < 256u; a++) {
        if (piece_seen[a] && ((a << 4) & 0xFFu) >> 4 >= C_PIECE_RECORDS)
            tg_fail("stage 2's stream places kind $42 with start argument $%02X, past the table's %u records", a, C_PIECE_RECORDS);
        if (bubble_seen[a] && a >= C_BUBBLE_FIRST_ROWS)
            tg_fail("stage 2's stream places kind $2F with start argument $%02X, past the table's %u rows", a, C_BUBBLE_FIRST_ROWS);
        if (emitter_seen[a] && a >= C_SPAWN_ROWS)
            tg_fail("stage 2's stream places kind $2E with start argument $%02X, past the table's %u rows", a, C_SPAWN_ROWS);
    }
    /* the points an emitter picks: its row (the table's byte) plus four a point counted 0 to 7, inside the sixteen points */
    for (unsigned r = 0; r < C_SPAWN_ROWS; r++)
        if (stage2_spawn_row((uint8_t)r) + 4u * 7u >= 4u * C_SPAWN_POINTS)
            tg_fail("stage 2's emitter row %u (offset $%02X) takes points past the table's %u", r, stage2_spawn_row((uint8_t)r), C_SPAWN_POINTS);
    /* the bubble's motion row: four a place (the place 0 to 3 of an emitter's point counter, low two bits) over its first row */
    for (unsigned r = 0; r < C_BUBBLE_FIRST_ROWS; r++)
        if (stage2_bubble_first_row((uint8_t)r) + 4u * 3u >= 4u * C_BUBBLE_MOTIONS)
            tg_fail("stage 2's bubble row %u (offset $%02X) takes motions past the table's %u", r, stage2_bubble_first_row((uint8_t)r), C_BUBBLE_MOTIONS);
    /* each record's hits, and the row its hit types are in */
    for (unsigned i = 0; i < C_PIECE_RECORDS; i++) {
        uint8_t place = (uint8_t)(i << 4);

        if (stage2_piece_record_byte(-1, place) > C_PIECE_SPEEDS + 1u)
            tg_fail("stage 2's piece record %u has %u hits: its speeds (one fewer) are past the record's %u pairs", i, stage2_piece_record_byte(-1, place), C_PIECE_SPEEDS);
        if (stage2_piece_record_byte(3, place) * 16u + 15u >= C_PIECE_TAKES_HIT)
            tg_fail("stage 2's piece record %u takes its hits from row %u, past the table's %u", i, stage2_piece_record_byte(3, place), C_PIECE_TAKES_HIT);
    }
}

static void c_emit(void)
{
    tg_print("    .c_piece_records = {");
    for (unsigned i = 0; i < C_PIECE_RECORDS; i++) {       /* the place: the start argument times sixteen, in a byte */
        uint8_t place = (uint8_t)(i << 4);

        tg_print("\n        { 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X },", stage2_piece_record_byte(-1, place),
                 stage2_piece_record_byte(0, place), stage2_piece_record_byte(1, place), stage2_piece_record_byte(2, place),
                 stage2_piece_record_byte(3, place), stage2_piece_record_byte(4, place));
    }
    tg_print("\n    },\n    .c_piece_speeds = {");
    for (unsigned i = 0; i < C_PIECE_RECORDS; i++) {
        uint8_t place = (uint8_t)(i << 4);

        tg_print("\n        {");
        for (unsigned hit = 0; hit < C_PIECE_SPEEDS; hit++) {      /* speeds = ((hits - 1) << 1) + place: the pair at the record's byte 6 + 2 * (hits - 1) */
            uint8_t speeds = (uint8_t)(place + (hit << 1));

            /* the whole speeds: the record's bytes are the whole parts (the piece's fractions are 0: see stage2_c_pieces.c) */
            tg_print(" { %d, %d },", (int)(int16_t)(stage2_piece_record_byte(5, speeds) << 8),
                     (int)(int16_t)(stage2_piece_record_byte(6, speeds) << 8));
        }
        tg_print(" },");
    }
    tg_print("\n    },\n");
    tg_u8_array("c_piece_takes_hit", C_PIECE_TAKES_HIT, u8_takes_hit);
    tg_u8_array("c_piece_slot_frames", C_PIECE_SLOTS, u8_piece_frame);
    tg_u16_array("c_piece_slot_speeds_x", C_PIECE_SLOTS, u16_speed_x);
    tg_u16_array("c_piece_slot_speeds_y", C_PIECE_SLOTS, u16_speed_y);
    tg_u8_array("c_bubble_first_rows", C_BUBBLE_FIRST_ROWS, u8_bubble_first_row);
    tg_print("    .c_bubble_motions = {");
    for (unsigned n = 0; n < C_BUBBLE_MOTIONS; n++) {
        uint8_t row = (uint8_t)(n << 2);

        tg_print("%s{ 0x%04X, 0x%04X },", n % 4 == 0 ? "\n        " : " ",
                 stage2_bubble_motion(row, 0) | stage2_bubble_motion(row, 1) << 8,
                 stage2_bubble_motion(row, 2) | stage2_bubble_motion(row, 3) << 8);
    }
    tg_print("\n    },\n");
    tg_u16_array("c_bubble_swings", C_BUBBLE_SWINGS, u16_bubble_swing);
    tg_print("    .c_bubble_list = c_bubble_list,\n");
    tg_u8_array("c_chain_pieces", C_CHAIN_SEGMENTS, u8_chain_piece);
    tg_u8_array("c_chain_frames", C_CHAIN_SEGMENTS, u8_chain_frame);
    list_array("c_head_lists", "c_head_list", C_HEAD_LISTS);
    tg_u8_array("c_segment_waits", C_CHAIN_SEGMENTS, u8_segment_wait);
    tg_u8_array("c_segment_kinds", C_CHAIN_SEGMENTS, u8_segment_kind);
    tg_u8_array("c_segment_sounds", C_CHAIN_SEGMENTS, u8_segment_sound);
    tg_print("    .c_remains_places = {");
    for (unsigned n = 0; n < C_REMAINS_PLACES; n++) {      /* (uint8_t)(count << 2) */
        uint8_t row = (uint8_t)(n << 2);

        tg_print("%s{ 0x%04X, 0x%04X },", n % 4 == 0 ? "\n        " : " ",
                 stage2_remains_place(row, 0) | stage2_remains_place(row, 1) << 8,
                 stage2_remains_place(row, 2) | stage2_remains_place(row, 3) << 8);
    }
    tg_print("\n    },\n    .c_wobbling_list = c_wobbling_list,\n");
    tg_u16_array("c_wobbling_drifts", 4, u16_wobbling_drift);                  /* (uint8_t)((slot & 3) << 1) */
    list_array("c_flier_lists", "c_flier_list", C_FLIER_LISTS);
    tg_print("    .c_bubble_picture_list = c_bubble_picture_list,\n");
    tg_u16_array("c_drip_offsets", C_DRIP_OFFSETS, u16_drip_offset);           /* (random & 7) << 1 */
    tg_u16_array("c_drip_offsets_past", C_DRIP_PICKS - C_DRIP_OFFSETS, u16_drip_offset_past);
    tg_u8_array("c_spawn_rows", C_SPAWN_ROWS, u8_spawn_row);
    tg_print("    .c_spawn_points = {");
    for (unsigned n = 0; n < C_SPAWN_POINTS; n++) {
        uint8_t index = (uint8_t)(n << 2);

        tg_print("%s{ 0x%04X, 0x%04X },", n % 4 == 0 ? "\n        " : " ",
                 stage2_spawn_place(index, 0) | stage2_spawn_place(index, 1) << 8,
                 stage2_spawn_place(index, 2) | stage2_spawn_place(index, 3) << 8);
    }
    tg_print("\n    },\n    .c_sink_list = c_sink_list,\n    .c_wait_list = c_wait_list,\n");
}

static void emit(void)
{
    static bool rubble_seen[256], picture_seen[256], launch_seen[256], piece_seen[256], bubble_seen[256], emitter_seen[256];

    stream_reach(KIND_RUBBLE, rubble_seen);
    stream_reach(KIND_PICTURE_LIST, picture_seen);
    stream_reach(KIND_LAUNCH, launch_seen);
    stream_reach(KIND_PIECE, piece_seen);
    stream_reach(KIND_BUBBLE, bubble_seen);
    stream_reach(KIND_EMITTER, emitter_seen);
    for (unsigned a = A_LAUNCH_ANGLES; a < 256u; a++)
        if (launch_seen[a])
            tg_fail("stage 2's stream places kind $43 with start argument $%02X, past the table's %u angles", a, A_LAUNCH_ANGLES);
    a_checks();
    b_checks(rubble_seen, picture_seen);
    c_checks(piece_seen, bubble_seen, emitter_seen);
    rewrite_check(KIND_RUBBLE);
    rewrite_check(KIND_PICTURE_LIST);
    becomes_check(throws_count());
    a_lists_emit();
    b_lists_emit();
    c_lists_emit();
    tg_print("\nconst Stage2Data stage2_data = {\n");
    a_emit();
    b_emit();
    c_emit();
    tg_print("};\n");
}

TG_UNIT(tg_stage2, "stage2_data", "data/stage2_data.h", load, emit, false);
