/*
 * gen_scene_bank.c: the palette effects' lists of the program each cutscene pair loads into the effects bank
 * (src/data/scene_bank_data.h), read with the extraction readers (read/data/scene_bank_tables.c).
 *
 * Context. Each pair's second scene's read puts its own copy of the title's effect and list code, with its own tables, in the
 * effects bank (RAM bank 4); the pair's two scenes both run with it (menu/cutscene_overlays.c). The pairs are $02 and $03, $0A and
 * $0B, $0C and $0D, $0E and $0F, $58 and $59, $5A and $5B, $5C and $5D; their screens load them as the cutscene generators'
 * contexts say (gen_cutscene.c, gen_scene_after.c): the unit loads the stage the pair follows, then the pair's two scenes. The
 * readers pick the pair by the scene the game holds (system/scene.c scene_number(): the pair's second scene, which is the last
 * the screen's load asked for).
 *
 * Domains (rule 2). The effect step runs a list by the script number the scene's script gives (commands 1, 6 and 7: kinds 1, 2
 * and 3 of the effect scripts, menu/cutscene.c) and by nothing else in a cutscene: scene_objects.c's starts are the title's.
 * So the lists of a pair are the operands of those commands in the pair's scripts: the scripts of the pair's first scene (a
 * scene with a script for each character has two; scene $58 also has its branch script). A number of $80 or more reads a table
 * only the copy's own code names: the unit stops on one. No cutscene starts a list channel of kind 1 (menu/cutscene.c starts
 * kind 2 only), so there are no channel lists. The video-memory lists the channels of kind 2 run are the operands of commands 0
 * and 12 (menu/cutscene.c run_command: list_channel_start(0, 2, operand); scene_58.c's hook takes neither) in those scripts, and,
 * for the after-stage pairs, the lists the cycle of lists starts (menu/scene_after_stage.c after_cycle_lists: $0C, then $0D up to
 * the one before the scene's limit, $0F for scene $58 and $10 for $5A: menu/scene_58.c, scene_5a.c); no other code of a
 * cutscene starts a channel. They are decoded with tg_vram_list in the context the pair's scenes left. The lists of effects are
 * decoded by gen_menu.c's shared writers (gen_overlay_*), the blocks of a packed palette numbered by the word that named them.
 */
#include <stdio.h>
#include <string.h>

#include "data/cutscene_tables.h"
#include "data/scene_after_tables.h"
#include "data/scene_bank_tables.h"
#include "tablegen.h"

/* gen_menu.c's shared writers of the palette effects' lists. */
void gen_overlay_reset(void);
void gen_overlay_effect_list(const char *tag, unsigned list, const uint8_t *b, const uint8_t *(*blocks)(const uint8_t *pointer));
void gen_overlay_shade_list(const char *tag, unsigned list, const uint8_t *b, const uint8_t *(*blocks)(const uint8_t *pointer));
void gen_overlay_fade_list(const char *tag, unsigned list, const uint8_t *b);

#define COMMAND_END 2u
#define COMMAND_SCRIPT_1 1u
#define COMMAND_SCRIPT_2 6u
#define COMMAND_SCRIPT_3 7u
#define COMMAND_START_LIST_AND_CLEAR 0u
#define COMMAND_START_LIST 12u
#define CYCLE_FIRST 0x0Cu
#define CUTSCENE_COMMANDS 17u           /* the commands the cutscene overlays' length tables have (0 to 16) */
#define AFTER_COMMANDS 19u              /* the after-stage overlays' (0 to 18) */
#define STEPS_MAX 400u
#define LISTS_MAX 128u                  /* the numbers the scan can name: below $80 */
#define LISTS_KEPT 20u                  /* SCENE_BANK_LISTS (src/data/scene_bank_data.h): the highest started is $13 */
#define PAIRS 7u

typedef struct Pair {
    unsigned first, second;
    const char *tag;
    unsigned stage;                     /* the stage whose screen loads the pair (the bonus stage is stage 10, secret) */
    bool secret;
    unsigned scripts;                   /* 1, or 2 where the character picks the script (cutscene pairs) */
    bool after;                         /* an after-stage pair: its scripts are the after-stage overlays' */
} Pair;

static const Pair PAIR_LIST[PAIRS] = {
    { 0x02, 0x03, "p03", 4, false, 1, false },
    { 0x0A, 0x0B, "p0b", 7, false, 2, false },
    { 0x0C, 0x0D, "p0d", 9, false, 2, false },
    { 0x0E, 0x0F, "p0f", 14, false, 2, false },
    { 0x58, 0x59, "p59", 1, false, 1, true },
    { 0x5A, 0x5B, "p5b", 1, false, 1, true },
    { 0x5C, 0x5D, "p5d", 10, true, 1, false }
};

static unsigned the_character;
static uint8_t the_fill;

static void load(unsigned character, uint8_t fill)
{
    the_character = character;
    the_fill = fill;
}

static bool effect_reached[LISTS_MAX];
static bool fade_reached[LISTS_MAX];
static bool shade_reached[LISTS_MAX];
static bool vram_reached[LISTS_MAX];

/* The lists a script starts, from its first command to its end command. */
static void scan(const Pair *p, const uint8_t *s)
{
    for (unsigned n = 0;; n++) {
        unsigned command = s[0];
        unsigned length;

        if (n == STEPS_MAX)
            tg_fail("scene %02X: a script has no end within %u commands", p->first, STEPS_MAX);
        if (command >= (p->after ? AFTER_COMMANDS : CUTSCENE_COMMANDS))
            tg_fail("scene %02X: a script has command %u, which its table has no length for", p->first, command);
        length = p->after ? scene_after_command_length(p->first, command) : cutscene_command_length(p->first, command);
        if (command == COMMAND_SCRIPT_1 || command == COMMAND_SCRIPT_2 || command == COMMAND_SCRIPT_3) {
            if (s[3] >= 0x80u)
                tg_fail("scene %02X: a script starts the effect list %u", p->first, s[3]);
            if (command == COMMAND_SCRIPT_1)
                effect_reached[s[3]] = true;
            else if (command == COMMAND_SCRIPT_2)
                fade_reached[s[3]] = true;
            else
                shade_reached[s[3]] = true;
        }
        if (command == COMMAND_START_LIST_AND_CLEAR || command == COMMAND_START_LIST) {
            if (s[3] >= 0x80u)
                tg_fail("scene %02X: a script starts the video-memory list %u", p->first, s[3]);
            vram_reached[s[3]] = true;
        }
        if (command == COMMAND_END)
            break;
        s += length;
    }
}

static bool kept_effect[PAIRS][LISTS_MAX], kept_fade[PAIRS][LISTS_MAX], kept_shade[PAIRS][LISTS_MAX], kept_vram[PAIRS][LISTS_MAX];

/* The lists a pair's list cycle starts (after_cycle_lists): $0C, and $0D up to the one before `limit`. */
static void cycle(unsigned limit)
{
    for (unsigned list = CYCLE_FIRST; list < limit; list++)
        vram_reached[list] = true;
}

static void pair_tables(unsigned which)
{
    const Pair *p = &PAIR_LIST[which];

    memset(effect_reached, 0, sizeof effect_reached);
    memset(fade_reached, 0, sizeof fade_reached);
    memset(shade_reached, 0, sizeof shade_reached);
    memset(vram_reached, 0, sizeof vram_reached);
    gen_overlay_reset();
    tg_load_stage(p->stage, p->secret, the_character, the_fill);
    tg_load_scene(p->first);
    tg_load_scene(p->second);
    if (p->after) {
        scan(p, scene_after_script(p->first));
        if (p->first == AFTER_58) {
            scan(p, scene_after_branch_script());
            cycle(0x0Fu);
        } else {
            cycle(0x10u);
        }
    } else {
        for (unsigned i = 0; i < p->scripts; i++)
            scan(p, cutscene_script(p->first, i));
    }
    for (unsigned i = 0; i < LISTS_MAX; i++)
        if (effect_reached[i])
            gen_overlay_effect_list(p->tag, i, scene_bank_effect_list((uint8_t)i), scene_bank_effect_blocks);
    for (unsigned i = 0; i < LISTS_MAX; i++)
        if (fade_reached[i])
            gen_overlay_fade_list(p->tag, i, scene_bank_effect_fade_list((uint8_t)i));
    for (unsigned i = 0; i < LISTS_MAX; i++)
        if (shade_reached[i])
            gen_overlay_shade_list(p->tag, i, scene_bank_effect_shade_list((uint8_t)i), scene_bank_effect_blocks);
    for (unsigned i = 0; i < LISTS_MAX; i++)
        if (vram_reached[i]) {
            char name[32];

            snprintf(name, sizeof name, "%s_vram_%02X", p->tag, i);
            tg_vram_list(name, scene_bank_vram_list((uint8_t)i).entries);
        }
    for (unsigned i = LISTS_KEPT; i < LISTS_MAX; i++)
        if (effect_reached[i] || fade_reached[i] || shade_reached[i] || vram_reached[i])
            tg_fail("pair %s starts list %u, past the %u lists", p->tag, i, LISTS_KEPT);
    tg_print("\n");
    memcpy(kept_effect[which], effect_reached, sizeof effect_reached);
    memcpy(kept_fade[which], fade_reached, sizeof fade_reached);
    memcpy(kept_shade[which], shade_reached, sizeof shade_reached);
    memcpy(kept_vram[which], vram_reached, sizeof vram_reached);
}

static void emit(void)
{
    tg_vram_reset();
    for (unsigned i = 0; i < PAIRS; i++)
        pair_tables(i);
    tg_print("const SceneBankData scene_bank_data = {\n    .pairs = {\n");
    for (unsigned i = 0; i < PAIRS; i++) {
        const Pair *p = &PAIR_LIST[i];
        unsigned listed = 0;

        tg_print("    {\n        .effect_lists = {");
        for (unsigned k = 0; k < LISTS_MAX; k++)
            if (kept_effect[i][k]) {
                tg_print("\n            [0x%02X] = &%s_effect_%02X,", k, p->tag, k);
                listed++;
            }
        tg_print("%s\n        },\n        .fade_lists = {", listed ? "" : " 0");      /* ISO C has no empty braces */
        listed = 0;
        for (unsigned k = 0; k < LISTS_MAX; k++)
            if (kept_fade[i][k]) {
                tg_print("\n            [0x%02X] = &%s_fade_%02X,", k, p->tag, k);
                listed++;
            }
        tg_print("%s\n        },\n        .shade_lists = {", listed ? "" : " 0");      /* ISO C has no empty braces */
        listed = 0;
        for (unsigned k = 0; k < LISTS_MAX; k++)
            if (kept_shade[i][k]) {
                tg_print("\n            [0x%02X] = &%s_shade_%02X,", k, p->tag, k);
                listed++;
            }
        tg_print("%s\n        },\n        .vram_lists = {", listed ? "" : " 0");      /* ISO C has no empty braces */
        listed = 0;
        for (unsigned k = 0; k < LISTS_MAX; k++)
            if (kept_vram[i][k]) {
                tg_print("\n            [0x%02X] = { &%s_vram_%02X_busy, &%s_vram_%02X_idle },", k, p->tag, k, p->tag, k);
                listed++;
            }
        tg_print("%s\n        },\n    },\n", listed ? "" : " 0");
    }
    tg_print("    },\n};\n");
}

TG_UNIT(tg_scene_bank, "scene_bank_data", "data/scene_bank_data.h", load, emit, false);
