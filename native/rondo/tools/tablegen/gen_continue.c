/*
 * gen_continue.c: the continue screen's tables (src/data/continue_data.h), read with the extraction readers
 * (read/data/continue_tables.c).
 *
 * Context (METHOD.md rule 1): the tables are in the resident kernel's packaged blocks, not in a stage or a scene's banks. The
 * screen's program and its tables are the kernel's second block (data/boot_resident_b.bin: 12 sectors from $4D, which ModeDead mapped
 * at $8000 while it called the screen); the letters' patterns are in the stage's common block (data/boot_resident_c.bin: 8 sectors
 * from $59, the same bytes the boot read as its third block, which the screen mapped at $A000). The extraction readers read both
 * files themselves, so no scene or stage is loaded here and the banks' fill does not reach them.
 *
 * Domains (rule 2), from menu/continue_screen.c: a sub-mode (the step table: continue_step takes any and gives none past the six),
 * the two characters, the eight letters (CONTINUE_LETTERS), the choice (the menu's choice 0 to 2 for the cursor row, and the index
 * choice plus 0 or 2 into the moves tables, whose lengths the reader guards: 4 and 5), the character for the voice, and the blink
 * script's step 0 to 9 (BLINK_STEP, CONTINUE_BLINK_STEPS).
 */
#include "data/continue_tables.h"
#include "tablegen.h"

#define STEP_ENTRIES 6u
#define MOVES_TWO 4u
#define MOVES_THREE 5u
#define CURSOR_ROWS 3u
#define VOICES 2u

static void load(unsigned character, uint8_t fill)
{
    (void)character;
    (void)fill;
}

static const char *step_name(ContinueStep step)
{
    switch (step) {
    case CONTINUE_STEP_NONE:
        return "CONTINUE_STEP_NONE";
    case CONTINUE_STEP_START_RICHTER:
        return "CONTINUE_STEP_START_RICHTER";
    case CONTINUE_STEP_MESSAGE_RICHTER:
        return "CONTINUE_STEP_MESSAGE_RICHTER";
    case CONTINUE_STEP_START_MARIA:
        return "CONTINUE_STEP_START_MARIA";
    case CONTINUE_STEP_MESSAGE_MARIA:
        return "CONTINUE_STEP_MESSAGE_MARIA";
    case CONTINUE_STEP_FADE:
        return "CONTINUE_STEP_FADE";
    case CONTINUE_STEP_CLEAR:
        return "CONTINUE_STEP_CLEAR";
    case CONTINUE_STEP_SHOW_MENU:
        return "CONTINUE_STEP_SHOW_MENU";
    case CONTINUE_STEP_MENU:
        return "CONTINUE_STEP_MENU";
    }
    tg_fail("a continue step with no name");
    return "";
}

static uint8_t moves_two(unsigned i) { return (uint8_t)continue_next_choice(false, i < 2u ? i : i - 2u, i < 2u); }
static uint8_t moves_three(unsigned i) { return (uint8_t)continue_next_choice(true, i < 3u ? i : i - 2u, i < 3u); }
static uint8_t cursor_row(unsigned i) { return continue_cursor_row(i); }
static uint8_t voice(unsigned i) { return continue_voice(i); }
static uint8_t blink_script(unsigned i) { return continue_blink_script(i); }

static void emit(void)
{
    tg_print("_Static_assert(CONTINUE_STEP_ENTRIES == %uu && CONTINUE_MOVES_TWO == %uu && CONTINUE_MOVES_THREE == %uu, \"steps\");\n",
             STEP_ENTRIES, MOVES_TWO, MOVES_THREE);
    tg_print("_Static_assert(CONTINUE_CURSOR_ROWS == %uu && CONTINUE_VOICES == %uu, \"rows\");\n", CURSOR_ROWS, VOICES);
    tg_print("\nconst ContinueData continue_data = {\n    .steps = {");
    for (unsigned maria = 0; maria < 2; maria++) {
        tg_print("\n        {");
        for (unsigned step = 0; step < STEP_ENTRIES; step++)
            tg_print(" %s,", step_name(continue_step(maria != 0, step)));
        tg_print(" },");
    }
    tg_print("\n    },\n    .letter_patterns = {");
    for (unsigned maria = 0; maria < 2; maria++) {
        tg_print("\n        {");
        for (unsigned letter = 0; letter < CONTINUE_LETTERS; letter++) {
            const uint8_t *bytes = continue_letter_pattern(maria != 0, letter);

            tg_print("\n            {");
            for (unsigned i = 0; i < CONTINUE_LETTER_BYTES / 2u; i++)
                tg_print("%s0x%04X,", i % 8 == 0 ? "\n                " : " ", bytes[2u * i] | bytes[2u * i + 1u] << 8);
            tg_print("\n            },");
        }
        tg_print("\n        },");
    }
    tg_print("\n    },\n");
    tg_u8_array("moves_two", MOVES_TWO, moves_two);
    tg_u8_array("moves_three", MOVES_THREE, moves_three);
    tg_u8_array("cursor_rows", CURSOR_ROWS, cursor_row);
    tg_u8_array("voices", VOICES, voice);
    tg_u8_array("blink_scripts", CONTINUE_BLINK_STEPS, blink_script);
    tg_print("};\n");
}

TG_UNIT(tg_continue, "continue_data", "data/continue_data.h", load, emit, false);
