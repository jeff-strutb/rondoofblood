/*
 * continue_tables.h: the continue screen's data as typed readers (docs/rondo/native/PLAN.md section 3, "Disc loads").
 *
 * The screen's program was the start of the sound bank (the kernel's second block, sectors $4D to $58, which the original
 * mapped at $8000 only while ModeDead called it): the tables the program reads (its steps by sub-mode, the menu's moves,
 * the cursor's rows, the voices, the cursor's blink scripts) lay in that block. The letters' patterns were not in it: they
 * were in the stage's common block (sectors $59 to $60, which every stage loads and the first bank of which the program
 * maps at $A000). tools/tablegen (gen_continue.c) reads them there at build time and writes them as typed C
 * (continue_data.h); the readers below index those.
 *
 * A reader returns what the table holds for an entry that the table has; one past its end is the caller's mistake and the
 * reader says so as the other tables' readers do (an end of the run).
 */
#ifndef RONDO_CONTINUE_TABLES_H
#define RONDO_CONTINUE_TABLES_H

#include <stdbool.h>
#include <stdint.h>

/* The routines the program's step tables name, by what each does (one table for Richter, one for Maria). */
typedef enum ContinueStep {
    CONTINUE_STEP_NONE,             /* a sub-mode the table has no step for */
    CONTINUE_STEP_START_RICHTER,    /* @routine 004D:03B ContinueStartRichter */
    CONTINUE_STEP_MESSAGE_RICHTER,  /* @routine 004D:074 ContinueWaitRichter */
    CONTINUE_STEP_START_MARIA,      /* @routine 004D:14A ContinueStartMaria */
    CONTINUE_STEP_MESSAGE_MARIA,    /* @routine 004D:187 ContinueWaitMaria */
    CONTINUE_STEP_FADE,             /* @routine 004D:330 ContinueFade */
    CONTINUE_STEP_CLEAR,            /* @routine 004D:3D8 ContinueClear */
    CONTINUE_STEP_SHOW_MENU,        /* @routine 004D:41C ContinueShowMenu */
    CONTINUE_STEP_MENU              /* @routine 004D:43E ContinueMenu */
} ContinueStep;

/* The step of sub-mode `sub_mode` of Richter's table, or of Maria's. */
ContinueStep continue_step(bool maria, unsigned sub_mode);

#define CONTINUE_LETTERS 8              /* the message's letters */
#define CONTINUE_LETTER_WORDS 0x40

/* The pattern of letter `letter` (< CONTINUE_LETTERS) of Richter's message or Maria's: CONTINUE_LETTER_WORDS words (the original held
   each as its low byte, then its high byte). */
const uint16_t *continue_letter_pattern(bool maria, unsigned letter);

/* The choice the menu moves to from `choice`: `up` for the up key, else any of down and select. `three`: the menu has its
   third choice. */
unsigned continue_next_choice(bool three, unsigned choice, bool up);
/* The cursor's Y by choice (< 3). */
uint8_t continue_cursor_row(unsigned choice);
/* The sound command the choosing key makes for character `character` (0 Richter, 1 Maria). */
uint8_t continue_voice(unsigned character);
/* The script the cursor's blink starts at step `step` (< CONTINUE_BLINK_STEPS). */
#define CONTINUE_BLINK_STEPS 10
uint8_t continue_blink_script(unsigned step);

#endif
