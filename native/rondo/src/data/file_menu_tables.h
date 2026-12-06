/*
 * file_menu_tables.h: the file menu's tables as typed readers (docs/rondo/native/PLAN.md section 3, "Disc loads").
 *
 * The file menu's code and its tables were in the front end's overlay, the scene 4 reads: the first read (sectors $C1 to
 * $C8) held the pages' code and the tables up to $9FFF as the original ran it from $8000, the third (sectors $D5 to
 * $E0) the rest of the menu in its last 8 KB, which the original mapped at $A000. tools/tablegen (gen_file_menu.c) reads
 * them there at build time and writes them as typed C (file_menu_data.h); the readers below index those. Each reader's
 * comment names the routine of the record that read it. A table's index range is every index the menu's code can pass
 * (file_menu_data.h says how each was found); one past it is the caller's mistake and the reader ends the run with a
 * message.
 */
#ifndef RONDO_FILE_MENU_TABLES_H
#define RONDO_FILE_MENU_TABLES_H

#include <stdint.h>

#include "npce/font.h"
#include "data/frame_list.h"
#include "data/video_tables.h"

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
/* The map place of text row `row` (the rows of the slot lists and their commands) where a slot's name goes and
   where the row's tiles are blanked, the word its colours run begins at, and where a row's percentage is drawn. */
MapPlace file_menu_text_row_place(unsigned row);
MapPlace file_menu_text_colour_place(unsigned row);
MapPlace file_menu_percent_place(unsigned row);
/* The attribute byte (the palette in its high nibble) a row's colour index gives. */
uint8_t file_menu_text_palette(unsigned index);
/* The header of a glyph text string held as bytes (menu_draw_glyph_text, for the strings of tables not yet typed, such as the title's
   stage select): the map entry its first two bytes name (low byte first) and the tile word its next two name; returns the string's
   glyph pairs after them. Not a table: it decodes the string it is given. */
const uint8_t *file_menu_glyph_text(const uint8_t *string, MapPlace *map, TileWord *tile);

/* A text of the menu: the map place its first glyph's tiles go to and the tile word its glyph tiles are written at, then its
   glyph codes (a glyph's first byte high: never 0, which ended the string), `count` of them, drawn two to a tile group
   (menu_draw_file_text, file_text.c); an odd count ends with a first glyph whose second is blank. */
typedef struct FileMenuText {
    MapPlace map;
    TileWord tile;
    unsigned count;
    const uint16_t *codes;
} FileMenuText;
/* Draws a text (menu/file_text.c, the walker of FileMenuText: menu_draw_glyph_text is the same for the strings of other tables). */
void menu_draw_file_text(const FileMenuText *text);
/* The pair of tile numbers of a face (< 16): `half` 0 or 1. */
uint8_t file_menu_face_tile(unsigned face, unsigned half);
/* A list of scene objects (PlaceObjectList): the slot the first is put in, then `count` objects (X and Y pixels, frame), the
   original's list ending at an X low of 0. A list the menu never starts has none (the run ends). */
typedef struct FileMenuObject {
    uint16_t x, y;
    uint8_t frame;
} FileMenuObject;
typedef struct FileMenuObjectList {
    uint8_t first_slot;
    unsigned count;
    const FileMenuObject *objects;
} FileMenuObjectList;
const FileMenuObjectList *file_menu_object_list(unsigned list);

/* ---- the character page (AnimateCharacterPortrait, AnimateCharacterChoice) ---- */
/* The frame list the character picture steps along for its start argument 0 to 3 (0 and 1 at rest for the two characters,
   2 and 3 turning to them), and the list the second picture flashes for character `index` (0 or 1). */
FrameList file_menu_portrait_list(unsigned index);
FrameList file_menu_flash_list(unsigned index);

/* ---- the glyph text (DrawGlyphPair) ---- */
/* The glyphs the text takes from the overlay's own tables: for a first glyph with code $9C??, a second glyph with code
   $9CC9, $9C72, and $E081. Each is 16 rows of two bytes (left half then right half). */
typedef enum { GLYPH_FIRST, GLYPH_C9, GLYPH_72, GLYPH_E081, GLYPH_TABLES } FileMenuGlyph;
typedef struct FileMenuGlyphDots {
    uint8_t rows[16][2];
} FileMenuGlyphDots;
const FileMenuGlyphDots *file_menu_glyph_table(FileMenuGlyph which);

/* ---- the record list and the slot's pages (DrawSlotMark, DrawRecordList, FileMenuSlideStart, ...) ---- */
#define RECORD_ENTRIES 14
/* The text of a mark (a value of a slot's music selection, 0 to MUSIC_CHOICES - 1). */
const FileMenuText *file_menu_mark_text(unsigned mark);
/* The price of entry `entry` (0 to 14) as BCD, high byte first when read as a word (RECORD_SCORES). */
uint16_t file_menu_record_score(unsigned entry);
/* Where the slot keeps the flag pair of entry `entry` (< RECORD_ENTRIES - 1), from its byte 1, and the bit there. */
uint8_t file_menu_entry_offset(unsigned entry);
uint8_t file_menu_entry_mask(unsigned entry);
/* The bit of the slot's bought bytes (byte $22 for entries 0 to 7, $23 after) that says entry `entry` was bought. */
uint8_t file_menu_bought_mask(unsigned entry);
/* The map word an entry's name is drawn at, and the 12 tiles of its name; the name of an entry not reached. */
#define ENTRY_NAME_TILES 12
typedef struct FileMenuEntryName {
    uint8_t tiles[ENTRY_NAME_TILES];
} FileMenuEntryName;
MapPlace file_menu_entry_place(unsigned entry);
const FileMenuEntryName *file_menu_entry_name(unsigned entry);
const FileMenuEntryName *file_menu_unknown_name(void);
/* By the item chosen (1 to 7): the list its page starts (0: by whether the slot has data), what the item is (0 a slot,
   1 the lists, 2 the copy), the cursor value its page returns to; by character, the frame of object $34. */
uint8_t file_menu_list_by_item(unsigned item);
uint8_t file_menu_kind_by_item(unsigned item);
uint8_t file_menu_picture_by_character(unsigned character);
uint8_t file_menu_cursor_by_item(unsigned item);

/* ---- the name page (name_entry.c) ---- */
/* The tile of grid cell `index` (row times 8 plus column; 5 rows of 8). */
uint8_t file_menu_name_grid(unsigned index);
/* The place the cursor objects go to for a grid column (0 to 7) and a row (0 to 4). */
uint8_t file_menu_name_column_place(unsigned column);
uint8_t file_menu_name_row_place(unsigned row);
/* The name that opens everything on a new slot, and the default name of slot `slot` (0 to 2): eight tiles each. */
uint8_t file_menu_name_cheat(unsigned index);
uint8_t file_menu_default_name(unsigned slot, unsigned index);

/* ---- the music page, the notice and the way out ---- */
#define MUSIC_CHOICES 13
/* The CD track of a music choice (0 to 12); a notice string (0 and 1 by the continue choice, then 2 and 3); the X of the
   two portraits (objects $0E, $0F) and of the two marks (objects $0C, $0D). */
uint8_t file_menu_music_track(unsigned choice);
const FileMenuText *file_menu_message(unsigned index);
uint8_t file_menu_portrait_x(unsigned index);
uint8_t file_menu_mark_x(unsigned index);

/* The stage the shop starts for an entry of the record list (0 to 13). */
uint8_t file_menu_shop_stage(unsigned entry);

/* ---- the stage map (page 12) ---- */
#define MAP_POSITIONS 14
/* The position `direction` (0 left, 1 down, 2 right, 3 up, 4 and 5 the second choices for left and right) leads to from
   `position`; 13 for none. */
uint8_t file_menu_map_neighbour(unsigned direction, unsigned position);
/* The place of a position's mark and cursor; the path drawn from it (0 none) with its place; the mark lit beside it; the
   cursor's frame list; a lit mark's frame by mark (0 to 13); a path's frame list; the strings of a position's name and, by
   character, of its text. */
uint8_t file_menu_map_x(unsigned position);
uint8_t file_menu_map_y(unsigned position);
uint8_t file_menu_map_path(unsigned position);
uint8_t file_menu_map_path_x(unsigned position);
uint8_t file_menu_map_path_y(unsigned position);
uint8_t file_menu_map_link(unsigned position);
FrameList file_menu_map_cursor_list(void);
uint8_t file_menu_map_blink_frame(unsigned mark);
FrameList file_menu_map_path_list(unsigned path);
const FileMenuText *file_menu_map_name(unsigned position);
const FileMenuText *file_menu_map_text(unsigned character, unsigned position);

#endif
