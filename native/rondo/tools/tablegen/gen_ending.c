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
 *  - the lists of copies (kind 3 channels): ending_objects.c start_list_3 starts list 0. The bank's RunListChannel is the 00C5
 *    overlay's bytes (0111:018, front_end_copies.c) and reads its lists through the word table at $829F (the operand of its
 *    LDA $829F,Y), so the entries are the front end's: copy_step_decode (read/data/data_internal.h) decodes them. The frozen
 *    readers give no accessor of that table, so its bytes are read through ending_effect_blocks, which maps a bank address;
 *    the table's extent is the words before the first list (COPY_LISTS_AT to the word's value). Every list of the table is
 *    generated (one: list 0 at $82A1, four entries ending at the end entry at $82AE).
 * The effects' lists are decoded by gen_menu.c's shared writers (gen_overlay_*).
 */
#include <string.h>

#include "data/data_internal.h"
#include "data/ending_tables.h"
#include "tablegen.h"

/* gen_menu.c's shared writers of the palette effects' lists. */
void gen_overlay_reset(void);
void gen_overlay_effect_list(const char *tag, unsigned list, const uint8_t *b, const uint8_t *(*blocks)(const uint8_t *pointer));
void gen_overlay_fade_list(const char *tag, unsigned list, const uint8_t *b);

void loaded_fill(uint8_t value);        /* read/data/loaded.c: the core's own fill of the banks */
void tg_vram_bank0_rewritten(bool rewritten);  /* vram.c */

#define COPY_LISTS_AT 0x829Fu           /* the bank's table of kind 3's lists (words), the operand of 0111:018's LDA abs,Y */
#define COPY_STEPS_MAX 64u
#define COMMAND_END 2u
#define COMMAND_PLACE_KIND 3u
#define COMMAND_PLACE_FRAME 4u
#define COMMAND_TITLE_A 9u
#define COMMAND_TITLE_B 10u
#define COMMAND_SCRIPT_1 1u
#define COMMAND_START_LIST_AND_CLEAR 0u
#define COMMAND_START_LIST 12u
#define COMMAND_LOAD_BANKS 15u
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
#define CREDIT_STATES 9u                /* ENDING_CREDIT_STATES: the states 1 to 9, held by state less 1 */
#define PIECE_FIRST 0x10u               /* ending_credits.c PIECE_FIRST and PIECE_LAST */
#define PIECE_LAST 0x2Eu
#define EFFECT_LISTS_MAX 28u            /* ENDING_EFFECT_LISTS (src/data/ending_data.h) */
#define ENDING_COPY_LISTS 1u            /* src/data/ending_data.h: the table at $829F to the first list at $82A1 = 1 */
#define LISTS_MAX 17u                   /* ENDING_LISTS */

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
static bool effect_reached[256];        /* a script operand is a byte: the numbers are checked against EFFECT_LISTS_MAX below */
static bool fade_reached[256];
static bool vram_reached[256];
/* Command 15 (EndingCommandLoadBanks, 010D:1A5) reads the ADPCM memory into RAM banks $10 to $17; the script holds it once.
   The scene loads leave other bytes in those banks, so a list whose entries read them sees the scenes' bytes if it ran before the
   command and the ADPCM memory's after it (the original's banks at the opening: the scenes' bytes up to the command, the ADPCM
   memory's, bank for bank, from the command on). A list the script starts at the command's time or later runs its entries after
   the copy. */
static bool banks_loaded;
static unsigned banks_time;
static bool vram_timed[256];
static unsigned vram_time[256];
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
        /* a list number's bit 7 is not part of the number: it is the flag the list's end reads (cutscene_tables.h list_holds) */
        bool list_flag = command == COMMAND_PLACE_NEXT;

        for (unsigned i = 0; i < used; i++)
            tg_print(" 0x%02X,", i == 0 && list_flag ? s[8] & 0x7Fu : s[8 + i]);
        tg_print(" }, %s } },\n", list_flag && (s[8] & 0x80u) ? "true" : "false");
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
            if (!vram_timed[s[3]] || time < vram_time[s[3]]) {
                vram_timed[s[3]] = true;
                vram_time[s[3]] = time;
            }
        }
        if (command == COMMAND_LOAD_BANKS) {
            if (banks_loaded)
                tg_fail("ending: the script loads the RAM banks twice");
            banks_loaded = true;
            banks_time = time;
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
static uint8_t credit_x(unsigned i) { return ending_credit_scroll_x(i + 1u); }
static uint8_t credit_y(unsigned i) { return ending_credit_scroll_y(i + 1u); }
static int16_t piece_speed(unsigned i) { return (int16_t)(ending_piece_speed(i) << 8); }
static uint8_t piece_attribute(unsigned i) { return ending_piece_attribute(i); }

/* A word of the ending's second bank at a run address, read through the frozen mapper (it takes a pointer to an address word). */
static unsigned bank_word(unsigned address)
{
    uint8_t pointer[2] = { (uint8_t)address, (uint8_t)(address >> 8) };
    const uint8_t *b = ending_effect_blocks(pointer);

    return (unsigned)(b[0] | b[1] << 8);
}

static const uint8_t *bank_at(unsigned address)
{
    uint8_t pointer[2] = { (uint8_t)address, (uint8_t)(address >> 8) };

    return ending_effect_blocks(pointer);
}

/* The lists of copies the table holds: the words from its start up to the first list's place. */
static unsigned copy_list_count(void)
{
    unsigned first = bank_word(COPY_LISTS_AT);

    if (first <= COPY_LISTS_AT || (first - COPY_LISTS_AT) % 2u != 0)
        tg_fail("ending: the copy lists' table at $%04X begins with %04X, not a list place after it", COPY_LISTS_AT, first);
    return (first - COPY_LISTS_AT) / 2u;
}

/* One list of copies as steps, to its first end or restart (as RunListChannel stops there). */
static void print_copy_list(unsigned list)
{
    unsigned place = bank_word(COPY_LISTS_AT + 2u * list), n = 0;

    tg_print("static const OverlayCopyStep copy_list_%u_steps[] = {\n", list);
    for (;; n++) {
        CopyStep s;

        if (n == COPY_STEPS_MAX)
            tg_fail("ending: copy list %u has no end within %u steps", list, COPY_STEPS_MAX);
        /* the copy lists run under the 64 x 64 map */
        s = copy_step_decode(bank_at(place), (uint16_t)place, SCREEN_MAP_COLUMNS);
        tg_check_copy_step(&s, "ending copy list");
        tg_print("    { %s, %u, %u, %u, { %u, %u }, { %u, %u }, { %u, %u }, { %u, %u }, %u },\n",
                 s.kind == COPY_STEP_END ? "COPY_STEP_END" : s.kind == COPY_STEP_HOLD ? "COPY_STEP_HOLD" :
                 s.kind == COPY_STEP_RESTART ? "COPY_STEP_RESTART" : "COPY_STEP_COPY", s.hold, (unsigned)s.from_tiles,
                 (unsigned)s.to_tiles, s.tile_from.tile, s.tile_from.word, s.tile_to.tile, s.tile_to.word, s.map_from.column,
                 s.map_from.row, s.map_to.column, s.map_to.row, s.count);
        if (s.kind == COPY_STEP_END || s.kind == COPY_STEP_RESTART) {
            n++;
            break;
        }
        place = s.next;
    }
    tg_print("};\nstatic const OverlayCopyList copy_list_%u = { copy_list_%u_steps, %u };\n", list, list, n);
}

static void emit(void)
{
    char name[48];

    (void)the_fill;
    (void)the_character;
    memset(list_reached, 0, sizeof list_reached);
    memset(effect_reached, 0, sizeof effect_reached);
    memset(fade_reached, 0, sizeof fade_reached);
    memset(vram_reached, 0, sizeof vram_reached);
    memset(vram_timed, 0, sizeof vram_timed);
    banks_loaded = false;
    tg_vram_reset();
    gen_overlay_reset();
    script();
    for (unsigned i = 0; i < sizeof OBJECT_LISTS / sizeof OBJECT_LISTS[0]; i++)
        list_reached[OBJECT_LISTS[i]] = true;
    for (unsigned i = EFFECT_LISTS_MAX; i < 256u; i++)
        if (effect_reached[i] || fade_reached[i] || vram_reached[i])
            tg_fail("the ending starts list %u, past the %u lists", i, EFFECT_LISTS_MAX);
    /* The lists the objects start run after the script's early commands: the credits' ($18 to $1B) and list $0D (the game's
       order of lists at the opening: $0D follows the lists $02 and $03 the script starts at and after the command). A script
       start of one of them before the command would put it before the copy: that stops the build. */
    for (unsigned i = 0; i < sizeof OBJECT_VRAM_LISTS / sizeof OBJECT_VRAM_LISTS[0]; i++) {
        unsigned n = OBJECT_VRAM_LISTS[i];

        if (vram_timed[n] && banks_loaded && vram_time[n] < banks_time)
            tg_fail("ending: list %u is an object's and the script starts it before the RAM banks are loaded", n);
        vram_reached[n] = true;
    }
    for (unsigned i = 0; i < sizeof OBJECT_EFFECT_SCRIPTS / sizeof OBJECT_EFFECT_SCRIPTS[0]; i++)
        effect_reached[OBJECT_EFFECT_SCRIPTS[i]] = true;
    for (unsigned i = 0; i < 128u; i++)
        if (list_reached[i]) {
            if (i >= LISTS_MAX)
                tg_fail("the ending plays list %u, past the %u lists", i, LISTS_MAX);
            snprintf(name, sizeof name, "list_%02X", i);
            tg_frame_list(name, ending_frame_list(i));
        }
    for (unsigned i = 0; i < EFFECT_LISTS_MAX; i++)
        if (effect_reached[i])
            gen_overlay_effect_list(TAG, i, ending_effect_list((uint8_t)i), ending_effect_blocks);
    for (unsigned i = 0; i < EFFECT_LISTS_MAX; i++)
        if (fade_reached[i])
            gen_overlay_fade_list(TAG, i, ending_effect_fade_list((uint8_t)i));
    /* The video-memory lists, in two passes: those that run before command 15 read the banks as the scene loads left them, the
       rest after the ADPCM memory is in them. */
    for (unsigned pass = 0; pass < 2u; pass++) {
        if (pass == 1u && banks_loaded) {
            static uint8_t adpcm[ADPCM_BANK_BLOCKS * ADPCM_BANK_BLOCK_BYTES];

            if (adpcm_fixed_read(adpcm, sizeof adpcm) != sizeof adpcm)
                tg_fail("ending: the fixed ADPCM memory is not %u bytes", (unsigned)sizeof adpcm);
            for (unsigned block = 0; block < ADPCM_BANK_BLOCKS; block++)
                scene_banks_from_adpcm(block, adpcm + block * ADPCM_BANK_BLOCK_BYTES);
        }
        for (unsigned i = 0; i < EFFECT_LISTS_MAX; i++) {
            bool after = banks_loaded && (!vram_timed[i] || vram_time[i] >= banks_time);

            if (vram_reached[i] && after == (pass == 1u)) {
                snprintf(name, sizeof name, "vram_%02X", i);
                tg_vram_list(name, ending_vram_list((uint8_t)i).entries);
            }
        }
    }
    if (copy_list_count() != ENDING_COPY_LISTS)
        tg_fail("ending: the bank's copy lists' table holds %u lists, not %u", copy_list_count(), ENDING_COPY_LISTS);
    for (unsigned i = 0; i < ENDING_COPY_LISTS; i++)
        print_copy_list(i);
    tg_print("\nconst EndingData ending_data = {\n    .script = script,\n    .lists = {");
    for (unsigned i = 0; i < LISTS_MAX; i++)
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
    tg_print("\n    },\n    .copy_lists = {");
    for (unsigned i = 0; i < ENDING_COPY_LISTS; i++)
        tg_print("\n        [%u] = &copy_list_%u,", i, i);
    tg_print("\n    },\n};\n");
    tg_vram_bank0_rewritten(false);     /* the other units' contexts do not say so */
}

TG_UNIT(tg_ending, "ending_data", "data/ending_data.h", load, emit, false);
