/*
 * file_menu_tables.c: the readers of the file menu's tables (file_menu_tables.h), over the tables as the game holds them
 * (file_menu_data.h, written by tools/tablegen from the front end's overlay). Each reader indexes as the original's code did: an
 * index in a byte where it took one (the cursor's places, the cursor's first and last items, the name grid), otherwise over the
 * indices the menu's callers can pass (file_menu_data.h), where one past the end is the caller's mistake and ends the run.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/data_internal.h"
#include "data/file_menu_data.h"
#include "data/file_menu_tables.h"

/* An index the menu's callers cannot give: the table has no such entry. */
static unsigned within(const char *table, unsigned index, unsigned entries)
{
    if (index >= entries) {
        fprintf(stderr, "file menu: entry %u is not in the %s table\n", index, table);
        exit(1);
    }
    return index;
}

/* A list the menu never starts: the tables have none. */
static const void *present(const void *entry, const char *what, unsigned index)
{
    if (!entry) {
        fprintf(stderr, "file menu: no %s %u\n", what, index);
        exit(1);
    }
    return entry;
}

uint8_t file_menu_cleared_offset(unsigned item)
{
    return file_menu_data.cleared_offsets[within("cleared offset", item, CLEARED_ITEMS)];
}

uint8_t file_menu_cleared_mask(unsigned item)
{
    return file_menu_data.cleared_masks[within("cleared mask", item, CLEARED_ITEMS)];
}

/* The place of a cursor value and cursor: two bytes at four times the value plus twice the cursor, in a byte, plus the axis. */
uint8_t file_menu_cursor_place(unsigned value, unsigned cursor, unsigned axis)
{
    unsigned index = (uint8_t)((uint8_t)((value << 1) | (cursor & 1)) << 1);

    return file_menu_data.cursor_places[data_index(index + data_index(axis, 2u, __func__), FILE_MENU_CURSOR_PLACE_BYTES, __func__)];
}

uint8_t file_menu_cursor_frame(unsigned index)
{
    return file_menu_data.cursor_frames[within("cursor frame", index, 4)];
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
    return file_menu_data.text_row_places[within("text row", row, FILE_MENU_TEXT_ROWS)];
}

MapPlace file_menu_text_colour_place(unsigned row)
{
    return file_menu_data.text_colour_places[within("text colour row", row, FILE_MENU_COLOUR_ROWS)];
}

MapPlace file_menu_percent_place(unsigned row)
{
    return file_menu_data.percent_places[within("percent row", row, FILE_MENU_PERCENT_ROWS)];
}

uint8_t file_menu_text_palette(unsigned index)
{
    return file_menu_data.text_palettes[within("text palette", index, FILE_MENU_TEXT_PALETTES)];
}

uint8_t file_menu_face_tile(unsigned face, unsigned half)
{
    return file_menu_data.face_tiles[within("face", face, FILE_MENU_FACES)][within("face half", half, 2)];
}

const FileMenuObjectList *file_menu_object_list(unsigned list)
{
    return present(list < FILE_MENU_OBJECT_LISTS ? file_menu_data.object_lists[list] : NULL, "object list", list);
}

FrameList file_menu_portrait_list(unsigned index)
{
    return present(file_menu_data.portrait_lists[within("portrait list", index, FILE_MENU_PORTRAIT_LISTS)], "portrait list", index);
}

FrameList file_menu_flash_list(unsigned index)
{
    return file_menu_data.flash_lists[data_index(index, 2u, __func__)];
}

const FileMenuGlyphDots *file_menu_glyph_table(FileMenuGlyph which)
{
    return &file_menu_data.glyphs[within("glyph", (unsigned)which, GLYPH_TABLES)];
}

const FileMenuText *file_menu_mark_text(unsigned mark)
{
    return &file_menu_data.mark_texts[within("mark text", mark, MUSIC_CHOICES)];
}

uint16_t file_menu_record_price(unsigned entry)
{
    return file_menu_data.record_prices[within("record price", entry, RECORD_ENTRIES + 1)];
}

uint8_t file_menu_entry_offset(unsigned entry)
{
    return file_menu_data.entry_offsets[within("entry offset", entry, RECORD_ENTRIES - 1)];
}

uint8_t file_menu_entry_mask(unsigned entry)
{
    return file_menu_data.entry_masks[within("entry mask", entry, RECORD_ENTRIES - 1)];
}

uint8_t file_menu_bought_mask(unsigned entry)
{
    return file_menu_data.bought_masks[within("bought mask", entry, RECORD_ENTRIES + 1)];
}

MapPlace file_menu_entry_place(unsigned entry)
{
    return file_menu_data.entry_places[within("entry place", entry, RECORD_ENTRIES)];
}

const FileMenuEntryName *file_menu_entry_name(unsigned entry)
{
    return &file_menu_data.entry_names[within("entry name", entry, RECORD_ENTRIES)];
}

const FileMenuEntryName *file_menu_unknown_name(void)
{
    return &file_menu_data.unknown_name;
}

uint8_t file_menu_list_by_item(unsigned item)
{
    return file_menu_data.list_by_item[within("list by item", item, FILE_MENU_ITEMS)];
}

uint8_t file_menu_kind_by_item(unsigned item)
{
    return file_menu_data.kind_by_item[within("kind by item", item, FILE_MENU_ITEMS)];
}

uint8_t file_menu_picture_by_character(unsigned character)
{
    return file_menu_data.picture_by_character[within("picture by character", character, 2)];
}

uint8_t file_menu_cursor_by_item(unsigned item)
{
    return file_menu_data.cursor_by_item[within("cursor by item", item, FILE_MENU_ITEMS)];
}

uint8_t file_menu_name_grid(unsigned index)
{
    return file_menu_data.name_grid[within("name grid", index, FILE_MENU_NAME_GRID)];
}

uint8_t file_menu_name_column_place(unsigned column)
{
    return file_menu_data.name_column_places[within("name column", column, 8)];
}

uint8_t file_menu_name_row_place(unsigned row)
{
    return file_menu_data.name_row_places[within("name row", row, FILE_MENU_GRID_ROWS)];
}

uint8_t file_menu_name_cheat(unsigned index)
{
    return file_menu_data.name_cheat[within("name cheat", index, FILE_MENU_NAME_CHARACTERS)];
}

uint8_t file_menu_default_name(unsigned slot, unsigned index)
{
    return file_menu_data.default_names[within("default name slot", slot, FILE_MENU_SLOTS)]
                                       [within("default name", index, FILE_MENU_NAME_CHARACTERS)];
}

uint8_t file_menu_music_track(unsigned choice)
{
    return file_menu_data.music_tracks[within("music track", choice, MUSIC_CHOICES)];
}

const FileMenuText *file_menu_message(unsigned index)
{
    return &file_menu_data.messages[within("message", index, FILE_MENU_MESSAGES)];
}

uint8_t file_menu_portrait_x(unsigned index)
{
    return file_menu_data.portrait_x[within("portrait X", index, 2)];
}

uint8_t file_menu_mark_x(unsigned index)
{
    return file_menu_data.mark_x[within("mark X", index, 2)];
}

StageId file_menu_shop_stage(unsigned entry)
{
    return file_menu_data.shop_stages[within("shop stage", entry, RECORD_ENTRIES)];
}

uint8_t file_menu_map_neighbour(unsigned direction, unsigned position)
{
    return file_menu_data.map_neighbours[within("neighbour direction", direction, FILE_MENU_NEIGHBOUR_DIRECTIONS)]
                                        [within("neighbour position", position, FILE_MENU_POSITIONS)];
}

uint8_t file_menu_map_x(unsigned position)
{
    return file_menu_data.map_x[within("map X", position, MAP_POSITIONS)];
}

uint8_t file_menu_map_y(unsigned position)
{
    return file_menu_data.map_y[within("map Y", position, MAP_POSITIONS)];
}

uint8_t file_menu_map_path(unsigned position)
{
    return file_menu_data.map_paths[within("map path", position, FILE_MENU_POSITIONS)];
}

uint8_t file_menu_map_path_x(unsigned position)
{
    return file_menu_data.map_path_x[within("map path X", position, FILE_MENU_POSITIONS)];
}

uint8_t file_menu_map_path_y(unsigned position)
{
    return file_menu_data.map_path_y[within("map path Y", position, FILE_MENU_POSITIONS)];
}

uint8_t file_menu_map_link(unsigned position)
{
    return file_menu_data.map_links[within("map link", position, FILE_MENU_POSITIONS)];
}

FrameList file_menu_map_cursor_list(void)
{
    return file_menu_data.map_cursor_list;
}

uint8_t file_menu_map_blink_frame(unsigned mark)
{
    return file_menu_data.map_blink_frames[within("map blink frame", mark, FILE_MENU_MARKS)];
}

/* The path numbers are the bytes of file_menu_map_path: the list of each a position has. */
FrameList file_menu_map_path_list(unsigned path)
{
    return present(file_menu_data.map_path_lists[within("map path list", path, FILE_MENU_PATH_LISTS)], "map path list", path);
}

const FileMenuText *file_menu_map_name(unsigned position)
{
    return &file_menu_data.map_names[within("map name", position, FILE_MENU_POSITIONS)];
}

const FileMenuText *file_menu_map_text(unsigned character, unsigned position)
{
    return &file_menu_data.map_texts[character != 0 ? 1 : 0][within("map text", position, FILE_MENU_POSITIONS)];
}
