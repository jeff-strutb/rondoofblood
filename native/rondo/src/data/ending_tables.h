/*
 * ending_tables.h: the tables of the ending's overlay (menu/ending.h), as typed readers (docs/rondo/native/PLAN.md section 3,
 * "Disc loads").
 *
 * The ending is the screen run by game mode 10 after ModeStageLoadScreens has loaded scenes 7, 8 and 9 (system/mode.c
 * screens_load). Its code is the first read of scene 7: twelve sectors from the disc's sector $10D, which the original ran as
 * three banks. The first (sectors $10D to $110) is the ending's script engine and its objects; the second (sectors $111 to
 * $114) is the palette effects' and the list channels' code with the ending's own lists. Where each table lies is written only
 * in ending_tables.c; the ending asks for what a table holds.
 */
#ifndef RONDO_ENDING_TABLES_H
#define RONDO_ENDING_TABLES_H

#include <stdint.h>

#include "data/data.h"

/* The scene whose first read holds the ending's overlay. */
#define ENDING_SCENE 7

/* The script engine's length of a command, in bytes (the table at the start of the overlay). */
unsigned ending_command_length(unsigned command);

/* The ending's script (a list of commands: the command, the frame counter's two bytes it runs at, its operands). */
const uint8_t *ending_script(void);

/* The animation list number `list` of the ending's table (pairs of frames to hold and frame, ended by a hold of 0). The
   number is doubled in a byte as the original's index was, so numbers from $80 name the lists of the number less $80. */
const uint8_t *ending_frame_list(unsigned list);

/* The credits' scroll: the first scroll's X high and Y high bytes the credit object sets in its state `state` (1 to 9). */
uint8_t ending_credit_scroll_x(unsigned state);
uint8_t ending_credit_scroll_y(unsigned state);

/* The falling pieces (objects 0 to 4): the Y speed's high byte each starts with, and the two sprite attributes they
   alternate between (index 0 or 1). */
uint8_t ending_piece_speed(unsigned object);
uint8_t ending_piece_attribute(unsigned index);

/* The scattered pieces (objects $10 to $2E): the X low and Y low byte each is placed at. */
uint8_t ending_scatter_x(unsigned piece);
uint8_t ending_scatter_y(unsigned piece);

/* The speed a flying-off object takes for start argument `argument` (0 to 4): byte `part` of its four tables (0 X low,
   1 X high, 2 Y low, 3 Y high). */
uint8_t ending_fly_speed(unsigned part, unsigned argument);

/* ---- the palette effects' lists (the second bank of the overlay, the 0111 layout) ---- */
/* The list of a kind 1 effect (packed palettes) and of a kind 2 (palettes to fade), by the effect's list number: a number
   with its top bit set picks from the overlay's table of negative numbers, else from the table the overlay's pointer names. */
const uint8_t *ending_effect_list(uint8_t list);
const uint8_t *ending_effect_fade_list(uint8_t list);
/* The blocks of a packed palette, from the pointer word at `pointer` (the two bytes of a list entry that name them). */
const uint8_t *ending_effect_blocks(const uint8_t *pointer);

/* The list channels' tables of this bank (the same layout as the title's): a kind 1 channel's list of video-memory lists and a
   video-memory list by number. The bank has no list of copies the ending starts. */
const uint8_t *ending_channel_list(uint8_t list);
VramList ending_vram_list(uint8_t number);

#endif
