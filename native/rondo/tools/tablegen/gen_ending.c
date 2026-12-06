/*
 * gen_ending.c: the ending's overlay's tables (src/data/ending_data.h), read with the extraction readers
 * (read/data/ending_tables.c).
 *
 * Context. The ending is game mode 10's screen; its scenes are loaded by screens_load (system/mode.c: scenes $07, $08 and $09
 * after game_reset), which the title's modes run over the banks the title's scenes ($04 and $06) left. Every table is read
 * from scene 7's first read, from the disc, so no bank matters (the core's two fills prove that no byte outside the reads is
 * used); the unit loads the title's scenes and the three, as the game does.
 *
 * Domains (rule 2), from the game's code (menu/ending.c, ending_objects.c, ending_credits.c):
 *  - script: the one script EndingBegin sets.
 *  - frame lists: those object code plays by number (ending_objects.c: $10, $0F and $0E through play_list_stage, 4 and 5
 *    through link_animation, $0B; ending_credits.c: 7) and those of kind 2 (ending_wait_for_list), whose start argument comes
 *    from command 13's record, or is 0 from command 3 (a cleared object). The argument names the list by its low seven bits.
 *  - fly-off speeds (kind 3): by start argument, from command 14's record or 0 from command 3; stopped if one is outside the
 *    ENDING_FLY_ARGUMENTS the tables hold.
 *  - falling pieces (kind $1E): the objects the script places with that kind through command 3; stopped if one is outside the
 *    ENDING_FALLING_PIECES objects the tables hold. Their attribute is by bit 2 of a sum: 2 entries.
 *  - credit scroll: states 1 to 9 of the credit object (ending_credit_scroll_start returns at CREDIT_LAST_STATE, $0A): a table of
 *    10 entries by state.
 *  - scattered pieces: objects $10 to $2E, the constants of ending_piece_spawn.
 *  - palette effects: the lists the script starts as scripts (commands 1, 6 and 7) and the ending's objects start as scripts
 *    (script_slot_start in ending_objects.c and ending_credits.c: $18, $17, $19 and $0D with kind 1, $1A the credits'); a list
 *    number below $80 (the unit stops on one from $80). The list channels of kind 1 are started by no code the ending runs, so
 *    its channel lists have no entries.
 *  - video-memory lists: the operands of commands 0 and 12 (ending.c run_command: list_channel_start(0, 2, operand)), list $0D
 *    (ending_objects.c, kind 2 on an object's channel) and lists $18 to $1B (ending_credits.c: $18 plus the frame count's two low
 *    bits, kind 2); the unit stops on a number of $80 or more (the bank's second table). Decoded with tg_vram_list.
 *  - the lists of copies: ending_objects.c start_list_3 starts a kind 3 channel with list 0, and the frozen extraction readers
 *    have no reader of the ending bank's copy lists, so that list is not generated (the ending's tables have none: the channel
 *    says so when it runs).
 * The effects' lists are decoded by gen_menu.c's shared writers (gen_overlay_*).
 */
#include <string.h>

#include "data/ending_tables.h"
#include "tablegen.h"

/* gen_menu.c's shared writers of the palette effects' lists. */
void gen_overlay_reset(void);
void gen_overlay_effect_list(const char *tag, unsigned list, const uint8_t *b, const uint8_t *(*blocks)(const uint8_t *pointer));
void gen_overlay_fade_list(const char *tag, unsigned list, const uint8_t *b);

void loaded_fill(uint8_t value);        /* read/data/loaded.c: the core's own fill of the banks */
void tg_vram_bank0_rewritten(bool rewritten);  /* vram.c */

#define COMMAND_END 2u
#define COMMAND_PLACE_KIND 3u
#define COMMAND_PLACE_FRAME 4u
#define COMMAND_TITLE_A 9u
#define COMMAND_TITLE_B 10u
#define COMMAND_SCRIPT_1 1u
#define COMMAND_START_LIST_AND_CLEAR 0u
#define COMMAND_START_LIST 12u
#define COMMAND_SCRIPT_2 6u
#define COMMAND_SCRIPT_3 7u
#define COMMAND_PLACE_NEXT 13u
#define COMMAND_PLACE_TIMED 14u
#define COMMANDS 16u                    /* the commands the ending's table has (0 to 15) */
#define STEPS_MAX 400u
#define KIND_WAIT_FOR_LIST 2u
#define KIND_FLY_OFF 3u
#define KIND_FALLING_PIECE 0x1Eu        /* ending_objects.c KINDS */
#define FLY_ARGUMENTS 5u                /* ENDING_FLY_ARGUMENTS (src/data/ending_data.h) */
#define FALLING_PIECES 5u               /* ENDING_FALLING_PIECES */
#define CREDIT_STATES 10u               /* ENDING_CREDIT_STATES */
#define PIECE_FIRST 0x10u               /* ending_credits.c PIECE_FIRST and PIECE_LAST */
#define PIECE_LAST 0x2Eu
#define EFFECT_LISTS_MAX 128u

static uint8_t the_fill;
static unsigned the_character;

static void load(unsigned character, uint8_t fill)
{
    the_character = character;
    the_fill = fill;
    loaded_fill(fill);
    tg_load_scene(4);                   /* the title's scenes, as the mode's earlier loads left them */
    tg_load_scene(6);
    tg_load_scene(ENDING_SCENE);        /* screens_load: scenes 7, 8 and 9 */
    tg_load_scene(8);
    tg_load_scene(9);
    /* StageLoad's SaveVramToRam (the only writer of bank 0's kept words, at $1C00 to $1FFF) ran before all of these loads: the
       ending is reached through game_reset and the title's modes, never from a StageLoad after them. The bytes a list reads
       there are what the scene reads wrote (list $0F's stream in bank 0 runs from $1301 to $1FA0). */
    tg_vram_bank0_rewritten(true);
}

static bool list_reached[128];
static bool effect_reached[EFFECT_LISTS_MAX];
static bool fade_reached[EFFECT_LISTS_MAX];
static bool vram_reached[EFFECT_LISTS_MAX];
#define TAG "e"

/* The numbers of the palette effect scripts the ending's objects start (ending_objects.c and ending_credits.c). */
static const unsigned OBJECT_EFFECT_SCRIPTS[] = { 0x18, 0x17, 0x19, 0x0D, 0x1A };
/* The lists the objects play by number. */
/* The video-memory lists the objects start on channels (ending_objects.c, ending_credits.c). */
static const unsigned OBJECT_VRAM_LISTS[] = { 0x0D, 0x18, 0x19, 0x1A, 0x1B };
static const unsigned OBJECT_LISTS[] = { 0x10, 0x0F, 0x0E, 4, 5, 0x0B, 7 };

static void step(const uint8_t *s, unsigned length)
{
    unsigned command = s[0];
    unsigned time = (unsigned)(s[1] | s[2] << 8);

    switch (command) {
    case COMMAND_PLACE_KIND:
    case COMMAND_PLACE_FRAME:
    case COMMAND_PLACE_NEXT:
    case COMMAND_PLACE_TIMED: {
        unsigned used = command == COMMAND_PLACE_KIND ? 1u : command == COMMAND_PLACE_TIMED ? 4u : 2u;

        if (length != 8u + used)
            tg_fail("ending: command %u has length %u, not %u", command, length, 8u + used);
        tg_print("    { .command = %u, .time = 0x%04X, .place = { %u, 0x%04X, 0x%04X, {", command, time, s[3],
                 (unsigned)(s[4] | s[5] << 8), (unsigned)(s[6] | s[7] << 8));
        for (unsigned i = 0; i < used; i++)
            tg_print(" 0x%02X,", s[8 + i]);
        tg_print(" } } },\n");
        if (command == COMMAND_PLACE_NEXT)
            list_reached[s[8] & 0x7Fu] = true;
        else if (command == COMMAND_PLACE_TIMED) {
            if (s[10] >= FLY_ARGUMENTS)
                tg_fail("ending: a fly-off has the start argument %u", s[10]);
        } else if (command == COMMAND_PLACE_KIND) {
            if (s[8] == KIND_WAIT_FOR_LIST)
                list_reached[0] = true;
            if (s[8] == KIND_FALLING_PIECE && s[3] >= FALLING_PIECES)
                tg_fail("ending: object %u is a falling piece", s[3]);
        }
        break;
    }
    case COMMAND_TITLE_A:
    case COMMAND_TITLE_B:
        if (length != 7u)
            tg_fail("ending: command %u has length %u, not 7", command, length);
        tg_print("    { .command = %u, .time = 0x%04X, .title = { 0x%02X, 0x%02X, 0x%04X } },\n", command, time, s[3],
                 s[4], s[5] | s[6] << 8);
        break;
    default:
        if (command >= COMMANDS)
            tg_fail("ending: command %u is past the overlay's table", command);
        tg_print("    { .command = %u, .time = 0x%04X, .operand = 0x%02X },\n", command, time, length >= 4u ? s[3] : 0u);
        if (command == COMMAND_START_LIST_AND_CLEAR || command == COMMAND_START_LIST) {
            if (s[3] >= 0x80u)
                tg_fail("ending: the script starts the video-memory list %u", s[3]);
            vram_reached[s[3]] = true;
        }
        if (command == COMMAND_SCRIPT_1 || command == COMMAND_SCRIPT_2 || command == COMMAND_SCRIPT_3) {
            if (s[3] >= 0x80u)
                tg_fail("ending: the script starts the effect list %u", s[3]);
            if (command == COMMAND_SCRIPT_1)
                effect_reached[s[3]] = true;
            else if (command == COMMAND_SCRIPT_2)
                fade_reached[s[3]] = true;
        }
        break;
    }
}

static void script(void)
{
    const uint8_t *s = ending_script();

    tg_print("static const CutsceneStep script[] = {\n");
    for (unsigned n = 0;; n++) {
        unsigned length;

        if (n == STEPS_MAX)
            tg_fail("ending: the script has no end within %u commands", STEPS_MAX);
        if (s[0] >= COMMANDS)
            tg_fail("ending: the script has command %u, which its table has no length for", s[0]);
        length = ending_command_length(s[0]);
        step(s, length);
        if (s[0] == COMMAND_END)
            break;
        s += length;
    }
    tg_print("};\n");
}

static uint8_t scatter_x(unsigned i) { return ending_scatter_x(PIECE_FIRST + i); }
static uint8_t scatter_y(unsigned i) { return ending_scatter_y(PIECE_FIRST + i); }
static uint8_t credit_x(unsigned i) { return ending_credit_scroll_x(i); }
static uint8_t credit_y(unsigned i) { return ending_credit_scroll_y(i); }
static int16_t piece_speed(unsigned i) { return (int16_t)(ending_piece_speed(i) << 8); }
static uint8_t piece_attribute(unsigned i) { return ending_piece_attribute(i); }

static void emit(void)
{
    char name[48];

    (void)the_fill;
    (void)the_character;
    memset(list_reached, 0, sizeof list_reached);
    memset(effect_reached, 0, sizeof effect_reached);
    memset(fade_reached, 0, sizeof fade_reached);
    memset(vram_reached, 0, sizeof vram_reached);
    tg_vram_reset();
    gen_overlay_reset();
    script();
    for (unsigned i = 0; i < sizeof OBJECT_LISTS / sizeof OBJECT_LISTS[0]; i++)
        list_reached[OBJECT_LISTS[i]] = true;
    for (unsigned i = 0; i < sizeof OBJECT_VRAM_LISTS / sizeof OBJECT_VRAM_LISTS[0]; i++)
        vram_reached[OBJECT_VRAM_LISTS[i]] = true;
    for (unsigned i = 0; i < sizeof OBJECT_EFFECT_SCRIPTS / sizeof OBJECT_EFFECT_SCRIPTS[0]; i++)
        effect_reached[OBJECT_EFFECT_SCRIPTS[i]] = true;
    for (unsigned i = 0; i < 128u; i++)
        if (list_reached[i]) {
            snprintf(name, sizeof name, "list_%02X", i);
            tg_frame_list(name, ending_frame_list(i));
        }
    for (unsigned i = 0; i < EFFECT_LISTS_MAX; i++)
        if (effect_reached[i])
            gen_overlay_effect_list(TAG, i, ending_effect_list((uint8_t)i), ending_effect_blocks);
    for (unsigned i = 0; i < EFFECT_LISTS_MAX; i++)
        if (fade_reached[i])
            gen_overlay_fade_list(TAG, i, ending_effect_fade_list((uint8_t)i));
    for (unsigned i = 0; i < EFFECT_LISTS_MAX; i++)
        if (vram_reached[i]) {
            snprintf(name, sizeof name, "vram_%02X", i);
            tg_vram_list(name, ending_vram_list((uint8_t)i).entries);
        }
    tg_print("\nconst EndingData ending_data = {\n    .script = script,\n    .lists = {");
    for (unsigned i = 0; i < 128u; i++)
        if (list_reached[i])
            tg_print("\n        [0x%02X] = list_%02X,", i, i);
    tg_print("\n    },\n");
    tg_u8_array("credit_scroll_x", CREDIT_STATES, credit_x);
    tg_u8_array("credit_scroll_y", CREDIT_STATES, credit_y);
    tg_i16_array("piece_speeds", FALLING_PIECES, piece_speed);
    tg_u8_array("piece_attributes", 2, piece_attribute);
    tg_u8_array("scatter_x", PIECE_LAST - PIECE_FIRST + 1u, scatter_x);
    tg_u8_array("scatter_y", PIECE_LAST - PIECE_FIRST + 1u, scatter_y);
    tg_print("    .fly_speeds = {");
    for (unsigned axis = 0; axis < 2u; axis++) {
        tg_print("\n        {");
        for (unsigned a = 0; a < FLY_ARGUMENTS; a++)
            tg_print(" %d,", (int16_t)(ending_fly_speed(2 * axis, a) | ending_fly_speed(2 * axis + 1, a) << 8));
        tg_print(" },");
    }
    tg_print("\n    },\n    .effect_lists = {");
    for (unsigned i = 0; i < EFFECT_LISTS_MAX; i++)
        if (effect_reached[i])
            tg_print("\n        [0x%02X] = &" TAG "_effect_%02X,", i, i);
    tg_print("\n    },\n    .fade_lists = {");
    for (unsigned i = 0; i < EFFECT_LISTS_MAX; i++)
        if (fade_reached[i])
            tg_print("\n        [0x%02X] = &" TAG "_fade_%02X,", i, i);
    tg_print("\n    },\n    .vram_lists = {");
    for (unsigned i = 0; i < EFFECT_LISTS_MAX; i++)
        if (vram_reached[i])
            tg_print("\n        [0x%02X] = { &vram_%02X_busy, &vram_%02X_idle },", i, i, i);
    tg_print("\n    },\n};\n");
    tg_vram_bank0_rewritten(false);     /* the other units' contexts do not say so */
}

TG_UNIT(tg_ending, "ending_data", "data/ending_data.h", load, emit, false);
