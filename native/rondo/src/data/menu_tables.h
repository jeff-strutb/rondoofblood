/*
 * menu_tables.h: the tables of the front end's overlay (the title, the opening, the attract scene), as typed readers.
 *
 * The original read these from the overlay it loaded for the scene (scene 4's first read, eight sectors from the
 * disc's sector $C1) by address. Where each lies in that overlay is written once, in menu_tables.c; the rest of the
 * game asks for what a table holds. Each reader's comment names the routine of the record that read it.
 */
#ifndef RONDO_MENU_TABLES_H
#define RONDO_MENU_TABLES_H

#include <stdbool.h>
#include <stdint.h>

/* Reads the overlay's bytes through data/ once (at the first use of any reader below); ends the run with a message
   when they are missing. */
void menu_tables_load(void);

/* ---- the scene script of the title and the attract scene (ScriptStep, src/rondo/menu/attract.c) ----
   A script is a list of commands in the overlay: a command byte, two time bytes (the frame counter's low and high
   bytes the command runs at), and operands. A position is an index into the list's bytes. */
#define SCRIPT_COMMANDS 16
typedef enum ScriptStart {
    SCRIPT_ATTRACT = 0,                 /* where AttractBegin sets the script ($8F98) */
    SCRIPT_RESTART                      /* where AttractRestart and AttractWaitStart set it ($9192) */
} ScriptStart;

unsigned menu_script_start(ScriptStart which);
uint8_t menu_script_byte(unsigned position);
uint8_t menu_script_length(uint8_t command);           /* a command's length in bytes (the table at $87F0) */

/* ---- the scene objects' tables (ObjectFrameList, ScatterDebris, SlideForCount) ---- */
#define FRAME_LIST_COUNT 15
/* The pairs (frames to hold, frame) of list `list`, ended by a pair whose hold is 0 (ObjectFrameListAt: the table at
   $8EED of word pointers). */
const uint8_t *menu_frame_list(unsigned list);
#define DEBRIS_PIECES 27
/* Piece `piece` (0 to 26) of the scattered debris: its X place (which is also its X speed, less $80, doubled), its Y
   place, the high byte of its Y speed and its frame (ScatterDebris: the table at $8BFE, four bytes each; the pieces
   are the objects $1E down to $04). */
typedef struct DebrisPiece {
    uint8_t x, y, y_speed_hi, frame;
} DebrisPiece;
DebrisPiece menu_debris(unsigned piece);
/* SlideForCount's speed on `axis` (0 X, 1 Y) for a start argument (0 up, 1 left): the high byte of the velocity. */
uint8_t menu_slide_speed(unsigned axis, unsigned argument);

/* ---- the stage select (StageSelectStep, src/rondo/menu/title_steps.c) ---- */
#define STAGE_SELECT_ENTRIES 23
uint8_t menu_stage_select_stage(unsigned entry);       /* the stage of an entry (the table at $82BE) */
uint8_t menu_stage_select_voice(unsigned character);   /* the sound a character's pick plays (the table at $8268) */

#endif
