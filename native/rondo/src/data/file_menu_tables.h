/*
 * file_menu_tables.h: the file menu's tables as typed readers (docs/rondo/native/PLAN.md section 3, "Disc loads").
 *
 * The file menu's code and its tables are in the front end's overlay, the scene 4 reads: the first read (sectors $C1 to
 * $C8) holds the pages' code and the tables up to $9FFF as the original ran it from $8000, the third (sectors $D5 to
 * $E0) the rest of the menu in its last 8 KB, which the original mapped at $A000. Where each table lies is written only
 * in file_menu_tables.c; the menu asks for what a table holds. Each reader's comment names the routine of the record
 * that read it.
 */
#ifndef RONDO_FILE_MENU_TABLES_H
#define RONDO_FILE_MENU_TABLES_H

#include <stdint.h>

#include "npce/font.h"

/* Reads the overlay's banks through data/ (at the first use of any reader below); ends the run with a message when they
   are missing. */
void file_menu_tables_load(void);

/* ---- what a slot has done (SlotClearedFlags, file_select.c) ---- */
#define CLEARED_ITEMS 13
/* Item `item` (< CLEARED_ITEMS): the byte offset into the slot's stage bits and the mask the item tests. */
uint8_t file_menu_cleared_offset(unsigned item);
uint8_t file_menu_cleared_mask(unsigned item);

/* ---- the cursor (file_cursor.c) ---- */
#define CURSOR_MENUS 6
/* The place (X then Y) the cursor `cursor` (0 or 1) goes to for cursor value `value` (SetCursorTarget's table of places by
   value and cursor). */
uint8_t file_menu_cursor_place(unsigned value, unsigned cursor, unsigned axis);
/* The picture frame a gliding cursor shows: index 0 to 3 (below $B0 or not, the objects 0 and 1 or 2 and 3). */
uint8_t file_menu_cursor_frame(unsigned index);
/* A menu's first and last items, which CursorMoveByPad wraps between (menu < CURSOR_MENUS). */
uint8_t file_menu_cursor_first_item(unsigned menu);
uint8_t file_menu_cursor_last_item(unsigned menu);

/* ---- text and numbers on the screen (file_draw.c) ---- */
/* The map word address of text row `row` (the rows of the slot lists and their commands) where a slot's name goes and
   where the row's tiles are blanked, the word its colours run begins at, and where a row's percentage is drawn. */
uint16_t file_menu_text_row_address(unsigned row);
uint16_t file_menu_text_colour_address(unsigned row);
uint16_t file_menu_percent_address(unsigned row);
/* The palette byte (the high byte of a tile's word) a row's colour index gives. */
uint8_t file_menu_text_palette(unsigned index);
/* The pair of tile numbers of a face (< 16): `half` 0 or 1. */
uint8_t file_menu_face_tile(unsigned face, unsigned half);
/* A list of scene objects (PlaceObjectList): its bytes from its first slot on: the slot, the common X high byte, then three
   bytes an object (X low, Y low, frame) until an X low of 0. */
const uint8_t *file_menu_object_list(unsigned list);

#endif
