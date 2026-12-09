/*
 * file_menu_tables.c: the readers of the file menu's tables (file_menu_tables.h), over the tables as the game holds them
 * (file_menu_data.h, written by tools/tablegen from the front end's overlay). Each reader indexes as the original's code did: an
 * index in a byte where it took one (the cursor's places, the cursor's first and last items, the name grid), otherwise over the
 * indices the menu's callers can pass (file_menu_data.h), where one past the end is the caller's mistake: a fault (system/fault.h),
 * and the reader reads the table's first entry, or for a list the tables have none of, an empty list.
 */
#include "data/data_internal.h"
#include "data/file_menu_data.h"
#include "data/file_menu_tables.h"
#include "system/fault.h"

/* The list a reader gives for one the tables have none of: no pairs, so it ends at its first step. */
static const FrameListData no_list[1] = { { NULL, 0, NULL, 0 } };

uint8_t file_menu_cleared_offset(unsigned item)
{
    return file_menu_data.cleared_offsets[fault_index("file_menu_cleared_offset", "cleared offset", item, CLEARED_ITEMS)];
}

uint8_t file_menu_cleared_mask(unsigned item)
{
    return file_menu_data.cleared_masks[fault_index("file_menu_cleared_mask", "cleared mask", item, CLEARED_ITEMS)];
}

/* The place of a cursor value and cursor: two bytes at four times the value plus twice the cursor, in a byte, plus the axis. */
uint8_t file_menu_cursor_place(unsigned value, unsigned cursor, unsigned axis)
{
    unsigned index = (uint8_t)((uint8_t)((value << 1) | (cursor & 1)) << 1);

    return file_menu_data.cursor_places[data_index(index + data_index(axis, 2u, __func__), FILE_MENU_CURSOR_PLACE_BYTES, __func__)];
}

uint8_t file_menu_cursor_frame(unsigned index)
{
    return file_menu_data.cursor_frames[fault_index("file_menu_cursor_frame", "cursor frame", index, 4)];
}

uint8_t file_menu_cursor_first_item(unsigned menu)
{
    menu = data_index(menu, 256u, __func__);
    return menu < FILE_MENU_CURSOR_MENUS ? file_menu_data.cursor_first_items[menu]
                                         : file_menu_data.cursor_first_items_past[menu - FILE_MENU_CURSOR_MENUS];
}

uint8_t file_menu_cursor_last_item(unsigned menu)
{
    menu = data_index(menu, 256u, __func__);
    return menu < FILE_MENU_CURSOR_MENUS ? file_menu_data.cursor_last_items[menu]
                                         : file_menu_data.cursor_last_items_past[menu - FILE_MENU_CURSOR_MENUS];
}

MapPlace file_menu_text_row_place(unsigned row)
{
    return file_menu_data.text_row_places[fault_index("file_menu_text_row_place", "text row", row, FILE_MENU_TEXT_ROWS)];
}

MapPlace file_menu_text_colour_place(unsigned row)
{
    return file_menu_data.text_colour_places[fault_index("file_menu_text_colour_place", "text colour row", row, FILE_MENU_COLOUR_ROWS)];
}

MapPlace file_menu_percent_place(unsigned row)
{
    return file_menu_data.percent_places[fault_index("file_menu_percent_place", "percent row", row, FILE_MENU_PERCENT_ROWS)];
}

uint8_t file_menu_text_palette(unsigned index)
{
    return file_menu_data.text_palettes[fault_index("file_menu_text_palette", "text palette", index, FILE_MENU_TEXT_PALETTES)];
}

uint8_t file_menu_face_tile(unsigned face, unsigned half)
{
    return file_menu_data.face_tiles[fault_index("file_menu_face_tile", "face", face, FILE_MENU_FACES)][fault_index("file_menu_face_tile", "face half", half, 2)];
}

const FileMenuObjectList *file_menu_object_list(unsigned list)
{
    const FileMenuObjectList *found = list < FILE_MENU_OBJECT_LISTS ? file_menu_data.object_lists[list] : NULL;

    if (!found) {
        fault("file_menu_object_list", "object list", list, FILE_MENU_OBJECT_LISTS);
        found = file_menu_data.object_lists[0];
    }
    return found;
}

FrameList file_menu_portrait_list(unsigned index)
{
    FrameList found = file_menu_data.portrait_lists[fault_index("file_menu_portrait_list", "portrait list", index, FILE_MENU_PORTRAIT_LISTS)];

    if (!found) {
        fault("file_menu_portrait_list", "portrait list", index, FILE_MENU_PORTRAIT_LISTS);
        found = no_list;
    }
    return found;
}

FrameList file_menu_flash_list(unsigned index)
{
    return file_menu_data.flash_lists[data_index(index, 2u, __func__)];
}

const FileMenuGlyphDots *file_menu_glyph_table(FileMenuGlyph which)
{
    return &file_menu_data.glyphs[fault_index("file_menu_glyph_table", "glyph", (unsigned)which, GLYPH_TABLES)];
}

const FileMenuText *file_menu_mark_text(unsigned mark)
{
    return &file_menu_data.mark_texts[fault_index("file_menu_mark_text", "mark text", mark, MUSIC_CHOICES)];
}

uint16_t file_menu_record_price(unsigned entry)
{
    return file_menu_data.record_prices[fault_index("file_menu_record_price", "record price", entry, RECORD_ENTRIES + 1)];
}

uint8_t file_menu_entry_offset(unsigned entry)
{
    return file_menu_data.entry_offsets[fault_index("file_menu_entry_offset", "entry offset", entry, RECORD_ENTRIES - 1)];
}

uint8_t file_menu_entry_mask(unsigned entry)
{
    return file_menu_data.entry_masks[fault_index("file_menu_entry_mask", "entry mask", entry, RECORD_ENTRIES - 1)];
}

uint8_t file_menu_bought_mask(unsigned entry)
{
    return file_menu_data.bought_masks[fault_index("file_menu_bought_mask", "bought mask", entry, RECORD_ENTRIES + 1)];
}

MapPlace file_menu_entry_place(unsigned entry)
{
    return file_menu_data.entry_places[fault_index("file_menu_entry_place", "entry place", entry, RECORD_ENTRIES)];
}

const FileMenuEntryName *file_menu_entry_name(unsigned entry)
{
    return &file_menu_data.entry_names[fault_index("file_menu_entry_name", "entry name", entry, RECORD_ENTRIES)];
}

const FileMenuEntryName *file_menu_unknown_name(void)
{
    return &file_menu_data.unknown_name;
}

uint8_t file_menu_list_by_item(unsigned item)
{
    return file_menu_data.list_by_item[fault_index("file_menu_list_by_item", "list by item", item, FILE_MENU_ITEMS)];
}

uint8_t file_menu_kind_by_item(unsigned item)
{
    return file_menu_data.kind_by_item[fault_index("file_menu_kind_by_item", "kind by item", item, FILE_MENU_ITEMS)];
}

uint8_t file_menu_picture_by_character(unsigned character)
{
    return file_menu_data.picture_by_character[fault_index("file_menu_picture_by_character", "picture by character", character, 2)];
}

uint8_t file_menu_cursor_by_item(unsigned item)
{
    return file_menu_data.cursor_by_item[fault_index("file_menu_cursor_by_item", "cursor by item", item, FILE_MENU_ITEMS)];
}

uint8_t file_menu_name_grid(unsigned index)
{
    return file_menu_data.name_grid[fault_index("file_menu_name_grid", "name grid", index, FILE_MENU_NAME_GRID)];
}

uint8_t file_menu_name_column_place(unsigned column)
{
    return file_menu_data.name_column_places[fault_index("file_menu_name_column_place", "name column", column, 8)];
}

uint8_t file_menu_name_row_place(unsigned row)
{
    return file_menu_data.name_row_places[fault_index("file_menu_name_row_place", "name row", row, FILE_MENU_GRID_ROWS)];
}

uint8_t file_menu_name_cheat(unsigned index)
{
    return file_menu_data.name_cheat[fault_index("file_menu_name_cheat", "name cheat", index, FILE_MENU_NAME_CHARACTERS)];
}

uint8_t file_menu_default_name(unsigned slot, unsigned index)
{
    return file_menu_data.default_names[fault_index("file_menu_default_name", "default name slot", slot, FILE_MENU_SLOTS)]
                                       [fault_index("file_menu_default_name", "default name", index, FILE_MENU_NAME_CHARACTERS)];
}

uint8_t file_menu_music_track(unsigned choice)
{
    return file_menu_data.music_tracks[fault_index("file_menu_music_track", "music track", choice, MUSIC_CHOICES)];
}

const FileMenuText *file_menu_message(unsigned index)
{
    return &file_menu_data.messages[fault_index("file_menu_message", "message", index, FILE_MENU_MESSAGES)];
}

uint8_t file_menu_portrait_x(unsigned index)
{
    return file_menu_data.portrait_x[fault_index("file_menu_portrait_x", "portrait X", index, 2)];
}

uint8_t file_menu_mark_x(unsigned index)
{
    return file_menu_data.mark_x[fault_index("file_menu_mark_x", "mark X", index, 2)];
}

StageId file_menu_shop_stage(unsigned entry)
{
    return file_menu_data.shop_stages[fault_index("file_menu_shop_stage", "shop stage", entry, RECORD_ENTRIES)];
}

uint8_t file_menu_map_neighbour(unsigned direction, unsigned position)
{
    return file_menu_data.map_neighbours[fault_index("file_menu_map_neighbour", "neighbour direction", direction, FILE_MENU_NEIGHBOUR_DIRECTIONS)]
                                        [fault_index("file_menu_map_neighbour", "neighbour position", position, FILE_MENU_POSITIONS)];
}

uint8_t file_menu_map_x(unsigned position)
{
    return file_menu_data.map_x[fault_index("file_menu_map_x", "map X", position, MAP_POSITIONS)];
}

uint8_t file_menu_map_y(unsigned position)
{
    return file_menu_data.map_y[fault_index("file_menu_map_y", "map Y", position, MAP_POSITIONS)];
}

uint8_t file_menu_map_path(unsigned position)
{
    return file_menu_data.map_paths[fault_index("file_menu_map_path", "map path", position, FILE_MENU_POSITIONS)];
}

uint8_t file_menu_map_path_x(unsigned position)
{
    return file_menu_data.map_path_x[fault_index("file_menu_map_path_x", "map path X", position, FILE_MENU_POSITIONS)];
}

uint8_t file_menu_map_path_y(unsigned position)
{
    return file_menu_data.map_path_y[fault_index("file_menu_map_path_y", "map path Y", position, FILE_MENU_POSITIONS)];
}

uint8_t file_menu_map_link(unsigned position)
{
    return file_menu_data.map_links[fault_index("file_menu_map_link", "map link", position, FILE_MENU_POSITIONS)];
}

FrameList file_menu_map_cursor_list(void)
{
    return file_menu_data.map_cursor_list;
}

uint8_t file_menu_map_blink_frame(unsigned mark)
{
    return file_menu_data.map_blink_frames[fault_index("file_menu_map_blink_frame", "map blink frame", mark, FILE_MENU_MARKS)];
}

/* The path numbers are the bytes of file_menu_map_path: the list of each a position has. */
FrameList file_menu_map_path_list(unsigned path)
{
    FrameList found = file_menu_data.map_path_lists[fault_index("file_menu_map_path_list", "map path list", path, FILE_MENU_PATH_LISTS)];

    if (!found) {
        fault("file_menu_map_path_list", "map path list", path, FILE_MENU_PATH_LISTS);
        found = no_list;
    }
    return found;
}

const FileMenuText *file_menu_map_name(unsigned position)
{
    return &file_menu_data.map_names[fault_index("file_menu_map_name", "map name", position, FILE_MENU_POSITIONS)];
}

const FileMenuText *file_menu_map_text(unsigned character, unsigned position)
{
    return &file_menu_data.map_texts[character != 0 ? 1 : 0][fault_index("file_menu_map_text", "map text", position, FILE_MENU_POSITIONS)];
}
