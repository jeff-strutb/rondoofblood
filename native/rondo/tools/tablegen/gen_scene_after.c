/*
 * gen_scene_after.c: the tables of the two cutscene overlays after a stage (scenes $58 and $59, $5A and $5B;
 * src/data/scene_after_data.h), read with the extraction readers (read/data/scene_after_tables.c).
 *
 * Context. The scenes run in game mode 9 after the stage's clear (system/stage_modes.c mode_stage, at 6: it loads
 * SCENE_CLEAR + 2 x character and the one after it: $58 and $59 for character 0, $5A and $5B for character 1). The tables are in
 * the pair's overlay (the third read of the second scene, from the disc) and the patterns the scene copies in the data bank
 * the pair's fourth read leaves mapped (bank $0A): so each scene is read after the pair's two scenes, over the banks any stage
 * left (the core's two fills prove that no byte outside the pair's reads is used). The unit loads a stage and then the pair.
 * The patterns differ by pair: the readers of the patterns pick by the scene number the game holds (system/scene.c
 * scene_number(): the pair's second scene, $59 or $5B, when the cutscene runs).
 *
 * Domains (rule 2), from the game's code (menu/cutscene.c, scene_58.c, scene_5a.c, scene_after_stage.c, scene_after_text.c):
 *  - scripts: the overlay's one script, and $58's branch script (command 18). Commands 17 ($58 only: place_worked) and 18 are
 *    the overlay's own, after the sixteen commands the engine shares; the table has 19 commands ($58) and 17 ($5A).
 *  - frame lists: kind 2 (after_play_list_once: start argument), kind 4 (after_slide_then_list: AFTER_LIST). Both are set by the
 *    scripts only: command 13 gives kind 2 its argument, command 17 gives kind 4 its list (and a start argument), and command 3
 *    places any kind from a cleared object (list and argument 0). The lists are named by their low seven bits.
 *  - slide speeds: kinds 3 and 4 by start argument (command 14, command 17, or 0 from command 3); stopped if one is outside the
 *    AFTER_SLIDE_ARGUMENTS the tables hold.
 *  - shake: index (frame_tick & $18) >> 3: 0 to 3, for each axis.
 *  - spawn cycles: kinds 10 and 14 of $58 and kind 10 of $5A, placed by command 3 (the cycles each places are those of the kinds
 *    the script places). A cycle's step is counted from 0; its table is read as far as its first step after the first with a wait
 *    of 0 (after_spawn_cycle clears the object there). Its six slots by phase 0 to 5.
 *  - text lines: the lines the reached cycles' steps give (after_spawn_cycle: TEXT_LINE from the step's second byte). The scripts
 *    use no title command (9 and 10), the other way to start a text object (the unit stops on one). Its places and frames by
 *    start argument = the cycle's phase, 0 to 5.
 *  - text patterns: the codes the reached pattern lines hold, walked as write_patterns walks them (a space, $20, is passed).
 *  - sparkle slots: the random value masked to 16; layers: scroll_layers' 1 up to LAYERS_END less 1 (4 for $58, 1 for $5A), 5
 *    entries by layer; patterns: the five rows load_patterns copies.
 */
#include <stdio.h>
#include <string.h>

#include "data/scene_after_tables.h"
#include "tablegen.h"

#define SLIDE_ARGUMENTS 11u             /* AFTER_SLIDE_ARGUMENTS (src/data/scene_after_data.h) */
#define KIND_PLAY_LIST 2u               /* the kinds the scripts' commands give, shared by both overlays */
#define KIND_SLIDE 3u
#define KIND_WORKED 4u                  /* scene_58.c: command 17's kind: a slide, then a list */
#define KIND_SPAWN_A 10u                /* scene_58.c KINDS: 10 is the second cycle, 14 the first; scene_5a.c: 10 is the first */
#define KIND_SPAWN_B 14u
#define COMMAND_END 2u
#define COMMAND_PLACE_KIND 3u
#define COMMAND_PLACE_FRAME 4u
#define COMMAND_TITLE_A 9u
#define COMMAND_TITLE_B 10u
#define COMMAND_PLACE_NEXT 13u
#define COMMAND_PLACE_TIMED 14u
#define COMMAND_PLACE_WORKED 17u
#define STEPS_MAX 400u
#define CYCLE_SLOTS 6u
#define TEXT_PLACES 6u                  /* AFTER_TEXT_PLACES: the cycle's phases */
#define LAYERS 5u                       /* AFTER_LAYERS */
#define LISTS_MAX 15u                   /* AFTER_LISTS (src/data/scene_after_data.h) */
#define LINES_MAX 80u                   /* AFTER_TEXT_LINES: the word table's 80 entries ($89E2 to $8A82; $88F4 to $8994) */
#define CODES_MAX 32u                   /* AFTER_TEXT_CODES */
#define LINE_MAX 128u
#define LAYER_FIRST 1u                  /* scene_after_stage.c LAYER_FIRST */
#define CYCLE_STEPS_MAX 128u            /* a step is counted in a byte, doubled */
#define SPACE_CODE 0x20u
#define BLANK_CODE 0xE0u
#define PATTERN_ROWS AFTER_PATTERN_ROWS
#define BLANK_GLYPH_BYTES 32u

typedef struct Scene {
    unsigned scene;
    const char *tag;
    unsigned first, second;
    unsigned commands;                  /* the commands the overlay's table has */
    unsigned layers_end;                /* scroll_layers' LAYERS_END */
    bool has_branch;
    bool has_quake;
} Scene;

static const Scene SCENE_LIST[] = {
    { AFTER_58, "a58", 0x58, 0x59, 19, 5, true, false },
    { AFTER_5A, "a5a", 0x5A, 0x5B, 17, 2, false, true }
};

static unsigned the_character;
static uint8_t the_fill;

static void load(unsigned character, uint8_t fill)
{
    the_character = character;
    the_fill = fill;
}

/* What the scripts reach, for one scene. */
static bool list_reached[128];
static bool kind_placed[256];
static bool slide_reached[SLIDE_ARGUMENTS];

static void step(const uint8_t *s, unsigned length, const Scene *c)
{
    unsigned command = s[0];
    unsigned time = (unsigned)(s[1] | s[2] << 8);

    if (command >= c->commands)
        tg_fail("scene %02X: command %u is past the overlay's table", c->scene, command);
    switch (command) {
    case COMMAND_PLACE_KIND:
    case COMMAND_PLACE_FRAME:
    case COMMAND_PLACE_NEXT:
    case COMMAND_PLACE_TIMED:
    case COMMAND_PLACE_WORKED: {
        unsigned used = command == COMMAND_PLACE_KIND ? 1u : (command == COMMAND_PLACE_TIMED || command == COMMAND_PLACE_WORKED) ? 4u : 2u;

        if (length != 8u + used)
            tg_fail("scene %02X: command %u has length %u, not %u", c->scene, command, length, 8u + used);
        tg_print("    { .command = %u, .time = 0x%04X, .place = { %u, 0x%04X, 0x%04X, {", command, time, s[3],
                 (unsigned)(s[4] | s[5] << 8), (unsigned)(s[6] | s[7] << 8));
        /* a list number's bit 7 is not part of the number: it is the flag the list's end reads (cutscene_tables.h list_holds) */
        bool list_flag = command == COMMAND_PLACE_NEXT || command == COMMAND_PLACE_WORKED;

        for (unsigned i = 0; i < used; i++)
            tg_print(" 0x%02X,", i == 0 && list_flag ? s[8] & 0x7Fu : s[8 + i]);
        tg_print(" }, %s } },\n", list_flag && (s[8] & 0x80u) ? "true" : "false");
        if (command == COMMAND_PLACE_NEXT)
            list_reached[s[8] & 0x7Fu] = true;
        else if (command == COMMAND_PLACE_TIMED) {
            if (s[10] >= SLIDE_ARGUMENTS)
                tg_fail("scene %02X: a slide has the start argument %u", c->scene, s[10]);
            slide_reached[s[10]] = true;
            kind_placed[KIND_SLIDE] = true;
        } else if (command == COMMAND_PLACE_WORKED) {
            if (s[10] >= SLIDE_ARGUMENTS)
                tg_fail("scene %02X: a worked object has the start argument %u", c->scene, s[10]);
            slide_reached[s[10]] = true;
            list_reached[s[8] & 0x7Fu] = true;
            kind_placed[KIND_WORKED] = true;
        } else if (command == COMMAND_PLACE_KIND) {
            /* a kind placed by command 3 has a cleared start argument and list: slide argument 0, list 0 */
            kind_placed[s[8]] = true;
            if (s[8] == KIND_PLAY_LIST || s[8] == KIND_WORKED)
                list_reached[0] = true;
            if (s[8] == KIND_SLIDE || s[8] == KIND_WORKED)
                slide_reached[0] = true;
        }
        break;
    }
    case COMMAND_TITLE_A:
    case COMMAND_TITLE_B:
        tg_fail("scene %02X: the script has a title command (%u): its text lines are not worked out here", c->scene, command);
        break;
    default:
        tg_print("    { .command = %u, .time = 0x%04X, .operand = 0x%02X },\n", command, time, length >= 4u ? s[3] : 0u);
        break;
    }
}

static void script(const char *name, const uint8_t *s, const Scene *c)
{
    tg_print("static const CutsceneStep %s[] = {\n", name);
    for (unsigned n = 0;; n++) {
        unsigned length;

        if (n == STEPS_MAX)
            tg_fail("scene %02X: a script has no end within %u commands", c->scene, STEPS_MAX);
        if (s[0] >= c->commands)
            tg_fail("scene %02X: a script has command %u, which its table has no length for", c->scene, s[0]);
        length = scene_after_command_length(c->scene, s[0]);
        step(s, length, c);
        if (s[0] == COMMAND_END)
            break;
        s += length;
    }
    tg_print("};\n");
}

/* ---- the spawn cycles, their lines and the patterns the lines use ---- */

static bool cycle_reached[2];
static bool line_reached[LINE_MAX];
static bool code_reached[256];

/* The cycle's steps, 0 to the first step after the first with a wait of 0. */
static unsigned cycle_steps(const Scene *c, AfterCycle cycle)
{
    unsigned k = 1;

    while (scene_after_cycle_step(c->scene, cycle, k, 0) != 0) {
        if (++k == CYCLE_STEPS_MAX)
            tg_fail("scene %02X: a spawn cycle has no end within %u steps", c->scene, CYCLE_STEPS_MAX);
    }
    for (unsigned n = 0; n < k; n++)
        line_reached[scene_after_cycle_step(c->scene, cycle, n, 1) & 0x7Fu] = true;
    return k + 1u;
}

static void cycle(const Scene *c, AfterCycle which)
{
    unsigned count = cycle_steps(c, which);

    tg_print("static const AfterCycleStep %s_cycle_%u[] = {", c->tag, (unsigned)which);
    for (unsigned n = 0; n < count; n++)
        tg_print("%s{ 0x%02X, 0x%02X },", n % 8 == 0 ? "\n    " : " ", scene_after_cycle_step(c->scene, which, n, 0),
                 scene_after_cycle_step(c->scene, which, n, 1));
    tg_print("\n};\n");
}

static unsigned line_counts[LINE_MAX];

/* A line of the text object, as write_patterns or text_write walks it (scene_after_text.c): bytes of x, attribute, then codes. */
static void text_line(const Scene *c, unsigned number)
{
    const uint8_t *l = scene_after_text_line(c->scene, number);
    unsigned count = 0;

    if (l[1] & 0x80u) {
        /* codes a byte; a space passes without the end being looked for; the end is a code with bit 7, looked for after a glyph */
        tg_print("static const uint8_t %s_line_%02X_patterns[] = {", c->tag, number);
        for (unsigned g = 0;;) {
            unsigned code;

            if (g > 200u)
                tg_fail("scene %02X: line %02X has no end", c->scene, number);
            code = l[g + 2u];
            tg_print("%s0x%02X,", count % 16 == 0 ? "\n    " : " ", code);
            count++;
            if (code != SPACE_CODE)
                code_reached[code] = true;
            g++;
            if (code != SPACE_CODE && (l[g + 2u] & 0x80u) != 0)
                break;
        }
        tg_print("\n};\n");
    } else {
        /* pairs, the first drawn whatever it is; the end is a pair whose high byte is 0, looked for after each glyph */
        tg_print("static const uint16_t %s_line_%02X_glyphs[] = {", c->tag, number);
        for (unsigned g = 0;;) {
            if (g > 120u)
                tg_fail("scene %02X: line %02X has no end", c->scene, number);
            tg_print("%s0x%04X,", count % 8 == 0 ? "\n    " : " ", (unsigned)(l[2u * (g + 1u)] << 8 | l[2u * (g + 1u) + 1u]));
            count++;
            g++;
            if (l[2u * (g + 1u)] == 0)
                break;
        }
        tg_print("\n};\n");
    }
    line_counts[number] = count;
}

static void patterns(const Scene *c)
{
    for (unsigned code = 0; code < 256u; code++) {
        const uint8_t *p;

        if (!code_reached[code])
            continue;
        p = scene_after_text_pattern(code);
        if (p == 0)
            continue;
        tg_print("static const AfterPattern %s_pattern_%02X = { {", c->tag, code);
        for (unsigned i = 0; i < AFTER_PATTERN_BYTES / 2u; i++)
            tg_print("%s0x%04X,", i % 8 == 0 ? "\n    " : " ", (unsigned)(p[2u * i] | p[2u * i + 1u] << 8));
        tg_print("\n} };\n");
    }
    for (unsigned row = 0; row < PATTERN_ROWS; row++) {
        const uint8_t *p = scene_after_pattern_row(row);

        if (!p)
            tg_fail("scene %02X: pattern row %u is outside the bank", c->scene, row);
        tg_print("static const AfterPattern %s_row_%u = { {", c->tag, row);
        for (unsigned i = 0; i < AFTER_PATTERN_BYTES / 2u; i++)
            tg_print("%s0x%04X,", i % 8 == 0 ? "\n    " : " ", (unsigned)(p[2u * i] | p[2u * i + 1u] << 8));
        tg_print("\n} };\n");
    }
}

static uint8_t quake(unsigned i) { return scene_after_quake_step(i); }

static void scene_tables(const Scene *c)
{
    char name[64];

    memset(list_reached, 0, sizeof list_reached);
    memset(kind_placed, 0, sizeof kind_placed);
    memset(slide_reached, 0, sizeof slide_reached);
    memset(cycle_reached, 0, sizeof cycle_reached);
    memset(line_reached, 0, sizeof line_reached);
    memset(code_reached, 0, sizeof code_reached);
    tg_load_stage(1, false, the_character, the_fill);
    tg_load_scene(c->first);
    tg_load_scene(c->second);
    snprintf(name, sizeof name, "%s_script", c->tag);
    script(name, scene_after_script(c->scene), c);
    if (c->has_branch) {
        snprintf(name, sizeof name, "%s_branch", c->tag);
        script(name, scene_after_branch_script(), c);
    }
    for (unsigned i = 0; i < 128u; i++)
        if (list_reached[i]) {
            snprintf(name, sizeof name, "%s_list_%02X", c->tag, i);
            tg_frame_list(name, scene_after_frame_list(c->scene, i));
        }
    /* the cycles the kinds the script places start: scene_58.c has kind 10 the second cycle and 14 the first; scene_5a.c has
       kind 10 the first */
    if (c->scene == AFTER_58) {
        cycle_reached[AFTER_CYCLE_SECOND] = kind_placed[KIND_SPAWN_A];
        cycle_reached[AFTER_CYCLE_FIRST] = kind_placed[KIND_SPAWN_B];
    } else {
        cycle_reached[AFTER_CYCLE_FIRST] = kind_placed[KIND_SPAWN_A];
    }
    for (unsigned k = 0; k < 2u; k++)
        if (cycle_reached[k])
            cycle(c, (AfterCycle)k);
    for (unsigned i = 0; i < LINE_MAX; i++)
        if (line_reached[i])
            text_line(c, i);
    for (unsigned i = 0; i < LINE_MAX; i++)
        if (line_reached[i]) {
            const uint8_t *l = scene_after_text_line(c->scene, i);

            tg_print("static const AfterTextLine %s_line_%02X = { 0x%02X, 0x%02X, %u, %s%s_line_%02X_%s%s };\n", c->tag, i, l[0], l[1],
                     line_counts[i], (l[1] & 0x80u) ? "" : "0, ", c->tag, i, (l[1] & 0x80u) ? "patterns" : "glyphs",
                     (l[1] & 0x80u) ? ", 0" : "");
        }
    patterns(c);
    tg_print("\n");
}

static int slide(const Scene *c, unsigned axis, unsigned a)
{
    return (int16_t)(scene_after_slide_speed(c->scene, 2 * axis, a) | scene_after_slide_speed(c->scene, 2 * axis + 1, a) << 8);
}

static void check_limits(const Scene *c)
{
    for (unsigned i = LISTS_MAX; i < 128u; i++)
        if (list_reached[i])
            tg_fail("scene %02X plays list %u, past the %u lists", c->scene, i, LISTS_MAX);
    for (unsigned i = LINES_MAX; i < LINE_MAX; i++)
        if (line_reached[i])
            tg_fail("scene %02X has text line %u, past the %u lines", c->scene, i, LINES_MAX);
    for (unsigned i = CODES_MAX; i < 256u; i++)
        if (code_reached[i])
            tg_fail("scene %02X has pattern code %u, past the %u codes", c->scene, i, CODES_MAX);
}

static void scene_struct(const Scene *c)
{
    check_limits(c);
    tg_print("    {\n        .script = %s_script,\n", c->tag);
    if (c->has_branch)
        tg_print("        .branch = %s_branch,\n", c->tag);
    tg_print("        .lists = {");
    for (unsigned i = 0; i < 128u; i++)
        if (list_reached[i])
            tg_print("\n            [0x%02X] = %s_list_%02X,", i, c->tag, i);
    tg_print("\n        },\n        .slide_speeds = {");
    for (unsigned axis = 0; axis < 2u; axis++) {
        tg_print("\n            {");
        for (unsigned a = 0; a < SLIDE_ARGUMENTS; a++)
            if (slide_reached[a])
                tg_print(" [%u] = %d,", a, slide(c, axis, a));
        tg_print(" },");
    }
    tg_print("\n        },\n        .shake = {");
    for (unsigned axis = 0; axis < 2u; axis++) {
        tg_print("\n            {");
        for (unsigned i = 0; i < 4u; i++)
            tg_print(" 0x%02X,", scene_after_shake(c->scene, axis, i));
        tg_print(" },");
    }
    tg_print("\n        },\n        .cycles = {");
    for (unsigned k = 0; k < 2u; k++) {
        if (!cycle_reached[k])
            continue;
        tg_print("\n            [%u] = { {", k);
        for (unsigned p = 0; p < CYCLE_SLOTS; p++)
            tg_print(" 0x%02X,", scene_after_cycle_slot(c->scene, (AfterCycle)k, p));
        tg_print(" }, %s_cycle_%u, %u },", c->tag, k, cycle_steps(c, (AfterCycle)k) );
    }
    tg_print("\n        },\n        .sparkle_slots = {");
    for (unsigned i = 0; i < 16u; i++)
        tg_print(" 0x%02X,", scene_after_sparkle_slot(c->scene, i));
    tg_print(" },\n        .layer_speeds = {");
    tg_print("\n           ");
    for (unsigned layer = LAYER_FIRST; layer < c->layers_end; layer++)
        tg_print(" [%u] = 0x%06XU,", layer, (unsigned)(scene_after_layer_speed(c->scene, 0, layer) | scene_after_layer_speed(c->scene, 1, layer) << 8 |
                                                         scene_after_layer_speed(c->scene, 2, layer) << 16));
    tg_print("\n        },\n        .lines = {");
    for (unsigned i = 0; i < LINE_MAX; i++)
        if (line_reached[i])
            tg_print("\n            [0x%02X] = &%s_line_%02X,", i, c->tag, i);
    tg_print("\n        },\n        .text_places = {");
    for (unsigned p = 0; p < TEXT_PLACES; p++) {
        TileWord t = scene_after_text_place(c->scene, p);

        tg_print(" { %u, %u },", t.tile, t.word);
    }
    tg_print(" },\n        .text_frames = {");
    for (unsigned p = 0; p < TEXT_PLACES; p++)
        tg_print(" 0x%02X,", scene_after_text_frame(c->scene, p));
    tg_print(" },\n        .text_sprite_sets = {");
    for (unsigned p = 0; p < TEXT_PLACES; p++)
        tg_print(" 0x%02X,", scene_after_text_sprite_set(c->scene, p));
    tg_print(" },\n        .blank_glyph = {");
    {
        const uint8_t *g = scene_after_blank_glyph(c->scene);

        for (unsigned i = 0; i < BLANK_GLYPH_BYTES; i++)
            tg_print("%s0x%02X,", i % 16 == 0 ? "\n            " : " ", g[i]);
    }
    tg_print("\n        },\n        .text_patterns = {");
    for (unsigned code = 0; code < 256u; code++) {
        if (!code_reached[code])
            continue;
        if (scene_after_text_pattern(code))
            tg_print("\n            [0x%02X] = { true, &%s_pattern_%02X },", code, c->tag, code);
        else
            tg_print("\n            [0x%02X] = { true, 0 },", code);
    }
    tg_print("\n        },\n        .pattern_rows = {");
    for (unsigned row = 0; row < PATTERN_ROWS; row++)
        tg_print(" &%s_row_%u,", c->tag, row);
    tg_print(" },\n    },\n");
}

static void emit(void)
{
    /* the scenes' static arrays, each in its pair's context; the struct's values after, read in the same */
    static bool kept_lists[2][128], kept_cycles[2][2], kept_lines[2][LINE_MAX], kept_codes[2][256], kept_slides[2][SLIDE_ARGUMENTS];

    for (unsigned i = 0; i < 2u; i++) {
        scene_tables(&SCENE_LIST[i]);
        memcpy(kept_lists[i], list_reached, sizeof list_reached);
        memcpy(kept_cycles[i], cycle_reached, sizeof cycle_reached);
        memcpy(kept_lines[i], line_reached, sizeof line_reached);
        memcpy(kept_codes[i], code_reached, sizeof code_reached);
        memcpy(kept_slides[i], slide_reached, sizeof slide_reached);
    }
    tg_print("const AfterData after_data = {\n    .scenes = {\n");
    for (unsigned i = 0; i < 2u; i++) {
        /* the struct reads the tables in each scene's own context again (the cycle steps and patterns read from the banks) */
        tg_load_stage(1, false, the_character, the_fill);
        tg_load_scene(SCENE_LIST[i].first);
        tg_load_scene(SCENE_LIST[i].second);
        memcpy(list_reached, kept_lists[i], sizeof list_reached);
        memcpy(cycle_reached, kept_cycles[i], sizeof cycle_reached);
        memcpy(line_reached, kept_lines[i], sizeof line_reached);
        memcpy(code_reached, kept_codes[i], sizeof code_reached);
        memcpy(slide_reached, kept_slides[i], sizeof slide_reached);
        scene_struct(&SCENE_LIST[i]);
    }
    tg_print("    },\n");
    tg_u8_array("quake_5a", 16, quake);
    tg_print("    .pattern_destination = { %u, %u },\n};\n", scene_after_pattern_destination().tile,
             scene_after_pattern_destination().word);
}

TG_UNIT(tg_scene_after, "scene_after_data", "data/scene_after_data.h", load, emit, false);
