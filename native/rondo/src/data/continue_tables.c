/*
 * continue_tables.c: the readers of the continue screen's tables (continue_tables.h), over the tables as the game holds them
 * (continue_data.h, written by tools/tablegen). A table's length is every index the screen's code can pass; one past it is the
 * caller's mistake and ends the run with a message, as it did.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/continue_data.h"
#include "data/continue_tables.h"

static void not_an_entry(const char *table, unsigned entry)
{
    fprintf(stderr, "continue screen: entry %u is not in the %s table\n", entry, table);
    exit(1);
}

ContinueStep continue_step(bool maria, unsigned sub_mode)
{
    if (sub_mode >= CONTINUE_STEP_ENTRIES)
        return CONTINUE_STEP_NONE;
    return continue_data.steps[maria ? 1 : 0][sub_mode];
}

const uint16_t *continue_letter_pattern(bool maria, unsigned letter)
{
    if (letter >= CONTINUE_LETTERS)
        not_an_entry("letter", letter);
    return continue_data.letter_patterns[maria ? 1 : 0][letter];
}

unsigned continue_next_choice(bool three, unsigned choice, bool up)
{
    unsigned index = choice + (up ? 0u : 2u);

    if (index >= (three ? CONTINUE_MOVES_THREE : CONTINUE_MOVES_TWO))
        not_an_entry(three ? "next choice of three" : "next choice of two", index);
    return three ? continue_data.moves_three[index] : continue_data.moves_two[index];
}

uint8_t continue_cursor_row(unsigned choice)
{
    if (choice >= CONTINUE_CURSOR_ROWS)
        not_an_entry("cursor row", choice);
    return continue_data.cursor_rows[choice];
}

uint8_t continue_voice(unsigned character)
{
    if (character >= CONTINUE_VOICES)
        not_an_entry("voice", character);
    return continue_data.voices[character];
}

uint8_t continue_blink_script(unsigned step)
{
    if (step >= CONTINUE_BLINK_STEPS)
        not_an_entry("blink script", step);
    return continue_data.blink_scripts[step];
}
