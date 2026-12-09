/*
 * continue_tables.c: the readers of the continue screen's tables (continue_tables.h), over the tables as the game holds them
 * (continue_data.h, written by tools/tablegen). A table's length is every index the screen's code can pass; one past it is the
 * caller's mistake: a fault (system/fault.h), and the reader reads the table's first entry.
 */
#include "data/continue_data.h"
#include "data/continue_tables.h"
#include "system/fault.h"

ContinueStep continue_step(bool maria, unsigned sub_mode)
{
    if (sub_mode >= CONTINUE_STEP_ENTRIES)
        return CONTINUE_STEP_NONE;
    return continue_data.steps[maria ? 1 : 0][sub_mode];
}

const uint16_t *continue_letter_pattern(bool maria, unsigned letter)
{
    letter = fault_index("continue_letter_pattern", "letter", letter, CONTINUE_LETTERS);
    return continue_data.letter_patterns[maria ? 1 : 0][letter];
}

unsigned continue_next_choice(bool three, unsigned choice, bool up)
{
    unsigned index = choice + (up ? 0u : 2u);

    index = fault_index("continue_next_choice", "next choice", index, (three ? CONTINUE_MOVES_THREE : CONTINUE_MOVES_TWO));
    return three ? continue_data.moves_three[index] : continue_data.moves_two[index];
}

uint8_t continue_cursor_row(unsigned choice)
{
    choice = fault_index("continue_cursor_row", "cursor row", choice, CONTINUE_CURSOR_ROWS);
    return continue_data.cursor_rows[choice];
}

uint8_t continue_voice(unsigned character)
{
    character = fault_index("continue_voice", "voice", character, CONTINUE_VOICES);
    return continue_data.voices[character];
}

uint8_t continue_blink_script(unsigned step)
{
    step = fault_index("continue_blink_script", "blink script", step, CONTINUE_BLINK_STEPS);
    return continue_data.blink_scripts[step];
}
