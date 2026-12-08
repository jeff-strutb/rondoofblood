/*
 * file_menu_data.h: the file menu's tables as the game holds them (file_menu_tables.h): the schema of gen/file_menu_data.c, which
 * tools/tablegen writes from the disc (gen_file_menu.c says where each table was read). An array's length is every index its reader
 * can give: the reader's own index in a byte, as the original indexed it, or what the menu's callers can pass where an index has no
 * bound of its own (the reasons are in gen_file_menu.c, beside each table).
 */
#ifndef RONDO_FILE_MENU_DATA_H
#define RONDO_FILE_MENU_DATA_H

#include <stdint.h>

#include "data/file_menu_tables.h"
#include "data/frame_list.h"

#define FILE_MENU_TEXT_ROWS 15              /* rows 0 to 14: the rows of the slot lists, the commands and the copy page */
#define FILE_MENU_COLOUR_ROWS 13
#define FILE_MENU_PERCENT_ROWS 12
#define FILE_MENU_TEXT_PALETTES 2
#define FILE_MENU_FACES 13                  /* a slot's progress: 0 to 12 */
#define FILE_MENU_OBJECT_LISTS 8            /* lists 0 to 7: the largest list number the menu starts */
#define FILE_MENU_PORTRAIT_LISTS 4          /* PORTRAIT_LISTS_AT $BC90 to FLASH_LISTS_AT $BC98: four words */
#define FILE_MENU_ITEMS 8                   /* the chosen item 1 to 7, and 0 */
#define FILE_MENU_SLOTS 3
#define FILE_MENU_NAME_CHARACTERS 8
#define FILE_MENU_GRID_ROWS 5
#define FILE_MENU_MESSAGES 4
#define FILE_MENU_POSITIONS 13              /* the positions the slot's progress and the map's moves can be on: 0 to 12 */
#define FILE_MENU_MARKS 14
#define FILE_MENU_NEIGHBOUR_DIRECTIONS 6
#define FILE_MENU_PATH_LISTS 56             /* MAP_PATH_LISTS_AT $B1CA to MAP_NAMES_AT $B23A: 56 words */
#define FILE_MENU_CURSOR_PLACE_BYTES 124    /* CURSOR_PLACES_AT $AD1F: 31 values of four bytes, then code ($A5 $80 $20 ...) */
#define FILE_MENU_CURSOR_MENUS 6            /* CURSOR_FIRST_ITEMS_AT $9CBE and CURSOR_LAST_ITEMS_AT $9CC4: six bytes each, the second then code */
#define FILE_MENU_NAME_GRID 81              /* NAME_GRID_AT $9645 to NAME_COLUMN_PLACES_AT $9696 */

typedef struct FileMenuData {
    uint8_t cleared_offsets[CLEARED_ITEMS];
    uint8_t cleared_masks[CLEARED_ITEMS];
    uint8_t cursor_places[FILE_MENU_CURSOR_PLACE_BYTES];   /* by the index the cursor value and cursor make, in a byte, plus the axis: values 0 to 30, four bytes each ($AD1F to $AD9A; code follows) */
    uint8_t cursor_frames[4];
    uint8_t cursor_first_items[FILE_MENU_CURSOR_MENUS];     /* by a menu number ($9CBE, six bytes) */
    uint8_t cursor_first_items_past[256 - FILE_MENU_CURSOR_MENUS];   /* what the original reads on from it by the byte the pad's move leaves (menu/file_cursor.c menu_cursor_move_by_pad, "wrong:"): the next table, then code */
    uint8_t cursor_last_items[FILE_MENU_CURSOR_MENUS];      /* by a menu number ($9CC4, six bytes) */
    uint8_t cursor_last_items_past[256 - FILE_MENU_CURSOR_MENUS];    /* likewise, on into the code */
    MapPlace text_row_places[FILE_MENU_TEXT_ROWS];
    MapPlace text_colour_places[FILE_MENU_COLOUR_ROWS];
    MapPlace percent_places[FILE_MENU_PERCENT_ROWS];
    uint8_t text_palettes[FILE_MENU_TEXT_PALETTES];
    uint8_t face_tiles[FILE_MENU_FACES][2];
    const FileMenuObjectList *object_lists[FILE_MENU_OBJECT_LISTS];     /* only the lists the menu starts */
    FrameList portrait_lists[FILE_MENU_PORTRAIT_LISTS];                 /* by the start argument; only 0 to 3 */
    FrameList flash_lists[2];
    FileMenuGlyphDots glyphs[GLYPH_TABLES];
    FileMenuText mark_texts[MUSIC_CHOICES];
    uint16_t record_prices[RECORD_ENTRIES + 1];
    uint8_t entry_offsets[RECORD_ENTRIES - 1];
    uint8_t entry_masks[RECORD_ENTRIES - 1];
    uint8_t bought_masks[RECORD_ENTRIES + 1];
    MapPlace entry_places[RECORD_ENTRIES];
    FileMenuEntryName entry_names[RECORD_ENTRIES];
    FileMenuEntryName unknown_name;
    uint8_t list_by_item[FILE_MENU_ITEMS];
    uint8_t kind_by_item[FILE_MENU_ITEMS];
    uint8_t picture_by_character[2];
    uint8_t cursor_by_item[FILE_MENU_ITEMS];
    uint8_t name_grid[FILE_MENU_NAME_GRID];
    uint8_t name_column_places[8];
    uint8_t name_row_places[FILE_MENU_GRID_ROWS];
    uint8_t name_cheat[FILE_MENU_NAME_CHARACTERS];
    uint8_t default_names[FILE_MENU_SLOTS][FILE_MENU_NAME_CHARACTERS];
    uint8_t music_tracks[MUSIC_CHOICES];
    FileMenuText messages[FILE_MENU_MESSAGES];
    uint8_t portrait_x[2];
    uint8_t mark_x[2];
    StageId shop_stages[RECORD_ENTRIES];
    uint8_t map_neighbours[FILE_MENU_NEIGHBOUR_DIRECTIONS][FILE_MENU_POSITIONS];
    uint8_t map_x[MAP_POSITIONS];
    uint8_t map_y[MAP_POSITIONS];
    uint8_t map_paths[FILE_MENU_POSITIONS];
    uint8_t map_path_x[FILE_MENU_POSITIONS];
    uint8_t map_path_y[FILE_MENU_POSITIONS];
    uint8_t map_links[FILE_MENU_POSITIONS];
    FrameList map_cursor_list;
    uint8_t map_blink_frames[FILE_MENU_MARKS];
    FrameList map_path_lists[FILE_MENU_PATH_LISTS];                     /* by the path number; only those a position has */
    FileMenuText map_names[FILE_MENU_POSITIONS];
    FileMenuText map_texts[2][FILE_MENU_POSITIONS];                     /* by character */
} FileMenuData;

extern const FileMenuData file_menu_data;

#endif
