/*
 * ending_tables.h: the tables of the ending's overlay (menu/ending.h), as typed readers (docs/rondo/native/PLAN.md section 3,
 * "Disc loads").
 *
 * The ending is the screen run by game mode 10 after ModeStageLoadScreens has loaded scenes 7, 8 and 9 (system/mode.c
 * screens_load). Its code is the first read of scene 7: twelve sectors from the disc's sector $10D, which the original ran as
 * three banks. The first (sectors $10D to $110) is the ending's script engine and its objects; the second (sectors $111 to
 * $114) is the palette effects' and the list channels' code with the ending's own lists. The tables are generated at build time
 * (tools/tablegen/gen_ending.c into gen/ending_data.c, schema ending_data.h); the ending asks for what a table holds.
 */
#ifndef RONDO_ENDING_TABLES_H
#define RONDO_ENDING_TABLES_H

#include <stdint.h>

#include "data/cutscene_tables.h"
#include "data/effect_lists.h"
#include "data/frame_list.h"
#include "data/menu_tables.h"
#include "data/vram_list.h"

/* The scene whose first read holds the ending's overlay. */
#define ENDING_SCENE 7

/* The ending's script (a list of commands as the cutscene scripts are, cutscene_tables.h CutsceneStep, ended by its end command).
   The ending's table has sixteen commands (0 to 15), none with the scene's scroll set. */
const CutsceneStep *ending_script(void);

/* The animation list number `list` of the ending's table. The number is doubled in a byte as the original's index was, so
   numbers from $80 name the lists of the number less $80. Only the lists the ending plays are there. */
FrameList ending_frame_list(unsigned list);

/* The credits' scroll: the first scroll's X high and Y high bytes the credit object sets in its state `state` (1 to 9). */
uint8_t ending_credit_scroll_x(unsigned state);
uint8_t ending_credit_scroll_y(unsigned state);

/* The falling pieces (objects 0 to 4): the Y speed (8.8) each starts with, and the two sprite attributes they
   alternate between (index 0 or 1)). */
int16_t ending_piece_speed(unsigned object);
uint8_t ending_piece_attribute(unsigned index);

/* The scattered pieces (objects $10 to $2E): the X low and Y low byte each is placed at. */
uint8_t ending_scatter_x(unsigned piece);
uint8_t ending_scatter_y(unsigned piece);

/* The speed (8.8, whole) a flying-off object takes along `axis` (0 X, 1 Y) for start argument `argument` (0 to 4). */
int16_t ending_fly_speed(unsigned axis, unsigned argument);

/* ---- the palette effects' lists (the second bank of the overlay, the 0111 layout) ---- */
/* The list of a kind 1 effect (packed palettes) and of a kind 2 (palettes to fade), by the effect's list number (below $80); only
   the lists the ending starts are there. */
const EffectPaletteList *ending_effect_list(uint8_t list);
const EffectFadeList *ending_effect_fade_list(uint8_t list);

/* The video-memory list a number names (below $80): only the lists the ending's channels run. For vram_pieces_run. The bank has
   no kind 1 channel's list (none is started). */
VramPieceList ending_vram_list(uint8_t number);

/* The list of copies a kind 3 channel's list number names (the bank's table at $829F; the ending has one list, number 0). */
const OverlayCopyList *ending_copy_list(uint8_t list);

#endif
