/*
 * continue_tables.c: the continue screen's tables, read from the two packaged blocks they lie in (continue_tables.h).
 * This is the one file that knows where each lies.
 *
 * The program's block is the kernel's second block (12 sectors from $4D), which the original mapped at $8000: a table lies
 * at its address less $8000. The letters' patterns are in the stage's common block (8 sectors from $59, the same bytes the
 * boot read as its third block): the program maps that block's first bank at $A000, so a pattern lies at its address less
 * $A000.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/continue_tables.h"
#include "data/data_internal.h"
#include "system/dev_state.h"

#define PROGRAM_FILE "data/boot_resident_b.bin"
#define PROGRAM_BYTES (12u * 2048u)
#define PROGRAM_FIRST 0x8000u

#define COMMON_FILE "data/boot_resident_c.bin"
#define COMMON_BYTES (8u * 2048u)
#define COMMON_FIRST 0xA000u

/* the program's tables */
#define STEPS_RICHTER 0x800Bu           /* ContinueStepsRichter: a word a sub-mode */
#define STEPS_MARIA 0x801Au             /* ContinueStepsMaria */
#define STEP_ENTRIES 6u                 /* the six steps; the bytes after each table are code */
#define MOVES_TWO 0x8492u               /* ContinueMovesTwo: the choice (up) or the choice plus 2 (the other keys) */
#define MOVES_TWO_BYTES 4u
#define MOVES_THREE 0x8496u             /* ContinueMovesThree */
#define MOVES_THREE_BYTES 5u
#define CURSOR_ROWS 0x849Bu             /* ContinueCursorRows: by choice */
#define CURSOR_ROW_BYTES 3u
#define VOICES 0x849Eu                  /* ContinueVoices: by character */
#define VOICE_BYTES 2u
#define BLINK_SCRIPTS 0x84BEu           /* ContinueBlinkScripts: by step */

/* the entry addresses of the routines the step tables name */
#define ENTRY_START_RICHTER 0x803Bu
#define ENTRY_MESSAGE_RICHTER 0x8074u
#define ENTRY_START_MARIA 0x814Au
#define ENTRY_MESSAGE_MARIA 0x8187u
#define ENTRY_FADE 0x8330u
#define ENTRY_CLEAR 0x83D8u
#define ENTRY_SHOW_MENU 0x841Cu
#define ENTRY_MENU 0x843Eu

/* the patterns: eight letters of CONTINUE_LETTER_BYTES each */
#define PATTERNS_RICHTER 0xB754u
#define PATTERNS_MARIA 0xBB54u

static uint8_t program[PROGRAM_BYTES];
STATE_KEEP(program);
static uint8_t common[COMMON_BYTES];
STATE_KEEP(common);
static bool loaded;
STATE_KEEP(loaded);

static void load_file(const char *path, uint8_t *into, uint32_t bytes)
{
    uint32_t n = asset_load(path, into, bytes);

    if (n != bytes) {
        fprintf(stderr, "%s: %s: run tools/extract_assets.py on your disc and System Card again\n", path,
                n == UINT32_MAX ? "is not in the package" : "is the wrong size");
        exit(1);
    }
}

static void load(void)
{
    if (loaded)
        return;
    load_file(PROGRAM_FILE, program, PROGRAM_BYTES);
    load_file(COMMON_FILE, common, COMMON_BYTES);
    loaded = true;
}

/* The byte at an address of the program's block. */
static uint8_t program_at(uint32_t address)
{
    load();
    return program[address - PROGRAM_FIRST];
}

static void not_an_entry(const char *table, unsigned entry)
{
    fprintf(stderr, "continue screen: entry %u is not in the %s table\n", entry, table);
    exit(1);
}

ContinueStep continue_step(bool maria, unsigned sub_mode)
{
    uint32_t at;
    unsigned entry;

    if (sub_mode >= STEP_ENTRIES)
        return CONTINUE_STEP_NONE;
    at = (maria ? STEPS_MARIA : STEPS_RICHTER) + 2u * sub_mode;
    entry = program_at(at) | program_at(at + 1) << 8;
    switch (entry) {
    case ENTRY_START_RICHTER:
        return CONTINUE_STEP_START_RICHTER;
    case ENTRY_MESSAGE_RICHTER:
        return CONTINUE_STEP_MESSAGE_RICHTER;
    case ENTRY_START_MARIA:
        return CONTINUE_STEP_START_MARIA;
    case ENTRY_MESSAGE_MARIA:
        return CONTINUE_STEP_MESSAGE_MARIA;
    case ENTRY_FADE:
        return CONTINUE_STEP_FADE;
    case ENTRY_CLEAR:
        return CONTINUE_STEP_CLEAR;
    case ENTRY_SHOW_MENU:
        return CONTINUE_STEP_SHOW_MENU;
    case ENTRY_MENU:
        return CONTINUE_STEP_MENU;
    default:
        return CONTINUE_STEP_NONE;
    }
}

const uint8_t *continue_letter_pattern(bool maria, unsigned letter)
{
    if (letter >= CONTINUE_LETTERS)
        not_an_entry("letter", letter);
    load();
    return common + ((maria ? PATTERNS_MARIA : PATTERNS_RICHTER) - COMMON_FIRST + letter * CONTINUE_LETTER_BYTES);
}

unsigned continue_next_choice(bool three, unsigned choice, bool up)
{
    unsigned index = choice + (up ? 0u : 2u);

    if (index >= (three ? MOVES_THREE_BYTES : MOVES_TWO_BYTES))
        not_an_entry(three ? "next choice of three" : "next choice of two", index);
    return program_at((three ? MOVES_THREE : MOVES_TWO) + index);
}

uint8_t continue_cursor_row(unsigned choice)
{
    if (choice >= CURSOR_ROW_BYTES)
        not_an_entry("cursor row", choice);
    return program_at(CURSOR_ROWS + choice);
}

uint8_t continue_voice(unsigned character)
{
    if (character >= VOICE_BYTES)
        not_an_entry("voice", character);
    return program_at(VOICES + character);
}

uint8_t continue_blink_script(unsigned step)
{
    if (step >= CONTINUE_BLINK_STEPS)
        not_an_entry("blink script", step);
    return program_at(BLINK_SCRIPTS + step);
}
