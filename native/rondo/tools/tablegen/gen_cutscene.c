/*
 * gen_cutscene.c: the tables of the five cutscene overlays that sit between stages (scenes $02, $0A, $0C, $0E and $5C;
 * src/data/cutscene_data.h), read with the extraction readers (read/data/cutscene_tables.c).
 *
 * Context. A cutscene runs in game mode 9 after the mode that asks for it has loaded the pair of scenes (system/stage_modes.c
 * mode_stage: the screen between stages loads screen_scenes(stage) and the one after it, $02 and $03 after stage 4, $0A and
 * $0B after stage 7, $0C and $0D after stage 9, $0E and $0F after stage 14; stage_done loads $5C and $5D after the bonus
 * stage, which is stage 10, secret). Each table is read from the pair's second scene's first read, from the disc, so no bank
 * the stage left matters (the core's two fills prove that no byte outside the pair's reads is used): the unit loads the
 * stage the pair follows and then the pair's two scenes, as the game does.
 *
 * Domains (rule 2), from the game's code (menu/cutscene.c, scene_02.c, scene_0a.c, scene_0c.c, scene_0e.c, scene_5c.c):
 *  - scripts: the character indexes the three scenes that have one for each ($0A, $0C and $0E; g.character is 0 or 1: the stage
 *    select, the shop and the file menu set it from a flag), so two scripts each; the others have one.
 *  - frame lists: the lists object kind 2 plays are those its start argument names, in a byte doubled (so the argument's low
 *    seven bits). Its arguments come from the scripts only: command 13 places a kind 2 object with the argument in its record,
 *    and command 3 places any kind, so a kind 2 from it has the argument 0 (a cleared object). No scene's own code sets a
 *    start argument or a kind. So the lists are those of those arguments, worked out here from the scripts.
 *  - slide speeds: kind 3 takes its speeds by start argument, which comes from command 14 or is 0 by command 3, as above;
 *    the unit stops if one is outside the CUTSCENE_SLIDE_ARGUMENTS the tables hold.
 *  - scene $5C's drifters: five, by the loop of scene_5c.c drift_five_objects.
 */
#include <string.h>

#include "data/cutscene_tables.h"
#include "tablegen.h"

#define SLIDE_ARGUMENTS 5u              /* CUTSCENE_SLIDE_ARGUMENTS (src/data/cutscene_data.h) */
#define KIND_PLAY_LIST 2u               /* menu/cutscene.c: the kinds commands 13 and 14 give, shared by every scene */
#define KIND_SLIDE 3u
#define COMMAND_END 2u
#define COMMAND_PLACE_KIND 3u
#define COMMAND_PLACE_FRAME 4u
#define COMMAND_TITLE_A 9u
#define COMMAND_TITLE_B 10u
#define COMMAND_PLACE_NEXT 13u
#define COMMAND_PLACE_TIMED 14u
#define COMMANDS 17u                    /* the commands the overlay's length table has (0 to 16) */
#define STEPS_MAX 400u

typedef struct Scene {
    unsigned scene;
    const char *tag;
    unsigned first_stage;               /* the stage whose screen loads the pair (the bonus stage is stage 10, secret) */
    bool secret;
    unsigned first, second;             /* the pair's two scenes */
    unsigned scripts;                   /* 1, or 2 where the character picks the script */
} Scene;

static const Scene SCENES[] = {
    { CUTSCENE_02, "s02", 4, false, 0x02, 0x03, 1 },
    { CUTSCENE_0A, "s0a", 7, false, 0x0A, 0x0B, 2 },
    { CUTSCENE_0C, "s0c", 9, false, 0x0C, 0x0D, 2 },
    { CUTSCENE_0E, "s0e", 14, false, 0x0E, 0x0F, 2 },
    { CUTSCENE_5C, "s5c", 10, true, 0x5C, 0x5D, 1 }
};
#define SCENE_COUNT (sizeof SCENES / sizeof SCENES[0])

static unsigned the_character;
static uint8_t the_fill;

static void load(unsigned character, uint8_t fill)
{
    the_character = character;
    the_fill = fill;
}

static bool list_reached[128];
static bool slide_reached[256];

/* One command's record, from its bytes. `s` points at the command; its length is the overlay's table's. */
static void step(const uint8_t *s, unsigned length, unsigned scene)
{
    unsigned command = s[0];
    unsigned time = (unsigned)(s[1] | s[2] << 8);       /* the end command's length is 1: its time is the two bytes after it */

    switch (command) {
    case COMMAND_PLACE_KIND:
    case COMMAND_PLACE_FRAME:
    case COMMAND_PLACE_NEXT:
    case COMMAND_PLACE_TIMED: {
        unsigned used = command == COMMAND_PLACE_KIND ? 1u : command == COMMAND_PLACE_TIMED ? 4u : 2u;

        if (length != 8u + used)
            tg_fail("scene %02X: command %u has length %u, not %u", scene, command, length, 8u + used);
        tg_print("    { .command = %u, .time = 0x%04X, .place = { %u, 0x%04X, 0x%04X, {", command, time, s[3],
                 (unsigned)(s[4] | s[5] << 8), (unsigned)(s[6] | s[7] << 8));
        /* a list number's bit 7 is not part of the number: it is the flag the list's end reads (cutscene_tables.h list_holds) */
        bool list_flag = command == COMMAND_PLACE_NEXT;

        for (unsigned i = 0; i < used; i++)
            tg_print(" 0x%02X,", i == 0 && list_flag ? s[8] & 0x7Fu : s[8 + i]);
        tg_print(" }, %s } },\n", list_flag && (s[8] & 0x80u) ? "true" : "false");
        if (command == COMMAND_PLACE_NEXT)
            list_reached[s[8] & 0x7Fu] = true;
        else if (command == COMMAND_PLACE_TIMED) {
            if (s[10] >= SLIDE_ARGUMENTS)
                tg_fail("scene %02X: a slide has the start argument %u", scene, s[10]);
            slide_reached[s[10]] = true;
        } else if (command == COMMAND_PLACE_KIND) {
            if (s[8] == KIND_PLAY_LIST)
                list_reached[0] = true;
            else if (s[8] == KIND_SLIDE)
                slide_reached[0] = true;
        }
        break;
    }
    case COMMAND_TITLE_A:
    case COMMAND_TITLE_B:
        if (length != 7u)
            tg_fail("scene %02X: command %u has length %u, not 7", scene, command, length);
        tg_print("    { .command = %u, .time = 0x%04X, .title = { 0x%02X, 0x%02X, 0x%04X } },\n", command, time, s[3],
                 s[4], s[5] | s[6] << 8);
        break;
    default:
        if (command >= COMMANDS)
            tg_fail("scene %02X: command %u is past the overlay's table", scene, command);
        tg_print("    { .command = %u, .time = 0x%04X, .operand = 0x%02X },\n", command, time, length >= 4u ? s[3] : 0u);
        break;
    }
}

/* A script from its first byte to its end command: a static array named `name`; the number of its commands. */
static void script(const char *name, const uint8_t *s, unsigned scene)
{
    tg_print("static const CutsceneStep %s[] = {\n", name);
    for (unsigned n = 0;; n++) {
        unsigned length;

        if (n == STEPS_MAX)
            tg_fail("scene %02X: a script has no end within %u commands", scene, STEPS_MAX);
        if (s[0] >= COMMANDS)
            tg_fail("scene %02X: a script has command %u, which its table has no length for", scene, s[0]);
        length = cutscene_command_length(scene, s[0]);
        step(s, length, scene);
        if (s[0] == COMMAND_END)
            break;
        s += length;
    }
    tg_print("};\n");
}

#define LISTS 38u                       /* src/data/cutscene_data.h CUTSCENE_LISTS: the highest list played is $25 */
static bool kept_lists[SCENE_COUNT][128];       /* the lists each scene's scripts reach, kept for its struct */

static void scene_tables(unsigned which)
{
    const Scene *c = &SCENES[which];
    char name[64];

    memset(list_reached, 0, sizeof list_reached);
    memset(slide_reached, 0, sizeof slide_reached);
    tg_load_stage(c->first_stage, c->secret, the_character, the_fill);
    tg_load_scene(c->first);
    tg_load_scene(c->second);
    for (unsigned i = 0; i < c->scripts; i++) {
        snprintf(name, sizeof name, "%s_script_%u", c->tag, i);
        script(name, cutscene_script(c->scene, i), c->scene);
    }
    for (unsigned i = 0; i < 128u; i++)
        if (list_reached[i]) {
            if (i >= LISTS)
                tg_fail("scene %02X plays list %u, past the %u lists", c->scene, i, LISTS);
            snprintf(name, sizeof name, "%s_list_%02X", c->tag, i);
            tg_frame_list(name, cutscene_frame_list(c->scene, i));
            kept_lists[which][i] = true;
        }
    tg_print("\n");
}

static void scene_struct(unsigned which)
{
    const Scene *c = &SCENES[which];

    tg_print("    {\n        .scripts = {");
    for (unsigned i = 0; i < c->scripts; i++)
        tg_print(" %s_script_%u,", c->tag, i);
    tg_print(" },\n        .lists = {");
    for (unsigned i = 0; i < 128u; i++)
        if (kept_lists[which][i])
            tg_print("\n            [0x%02X] = %s_list_%02X,", i, c->tag, i);
    tg_print("\n        },\n        .slide_speeds = {");
    for (unsigned axis = 0; axis < 2u; axis++) {
        tg_print("\n            {");
        for (unsigned a = 0; a < SLIDE_ARGUMENTS; a++)
            tg_print(" %d,", (int16_t)(cutscene_slide_speed(c->scene, 2 * axis, a) | cutscene_slide_speed(c->scene, 2 * axis + 1, a) << 8));
        tg_print(" },");
    }
    tg_print("\n        },\n    },\n");
}

static void emit(void)
{
    memset(kept_lists, 0, sizeof kept_lists);
    for (unsigned i = 0; i < SCENE_COUNT; i++)
        scene_tables(i);
    tg_print("const CutsceneData cutscene_data = {\n    .scenes = {\n");
    for (unsigned i = 0; i < SCENE_COUNT; i++)
        scene_struct(i);
    tg_print("    },\n    .drifters_5c = {");
    for (unsigned i = 0; i < 5u; i++)
        tg_print(" 0x%02X,", cutscene_5c_drifter(i));
    tg_print(" },\n};\n");
}

TG_UNIT(tg_cutscene, "cutscene_data", "data/cutscene_data.h", load, emit, false);
