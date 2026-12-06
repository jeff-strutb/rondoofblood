/*
 * continue_data.h: the continue screen's tables as the game holds them (continue_tables.h): the schema of gen/continue_data.c, which
 * tools/tablegen writes from the disc (gen_continue.c says where each was read). An array's length is every index its reader can give.
 */
#ifndef RONDO_CONTINUE_DATA_H
#define RONDO_CONTINUE_DATA_H

#include <stdint.h>

#include "data/continue_tables.h"

#define CONTINUE_STEP_ENTRIES 6             /* the six steps of a step table; a sub-mode past them has none */
#define CONTINUE_MOVES_TWO 4                /* the choice (up) or the choice plus 2 (the other keys), the menu of two choices */
#define CONTINUE_MOVES_THREE 5
#define CONTINUE_CURSOR_ROWS 3
#define CONTINUE_VOICES 2

typedef struct ContinueData {
    ContinueStep steps[2][CONTINUE_STEP_ENTRIES];                       /* by maria, then the sub-mode */
    uint16_t letter_patterns[2][CONTINUE_LETTERS][CONTINUE_LETTER_WORDS]; /* by maria, then the letter */
    uint8_t moves_two[CONTINUE_MOVES_TWO];
    uint8_t moves_three[CONTINUE_MOVES_THREE];
    uint8_t cursor_rows[CONTINUE_CURSOR_ROWS];
    uint8_t voices[CONTINUE_VOICES];
    uint8_t blink_scripts[CONTINUE_BLINK_STEPS];
} ContinueData;

extern const ContinueData continue_data;

#endif
