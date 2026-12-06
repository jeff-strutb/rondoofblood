/*
 * file_menu_tables.c: the file menu's tables, read from the front end's overlay by their places in it
 * (file_menu_tables.h). This is the one file that knows where each lies.
 *
 * The overlay is scene 4's reads: the first (8 sectors) is the code of the title, the attract scene and the file menu's
 * first pages with their tables, run from $8000; the third (12 sectors) ends with the sectors the menu mapped at $A000.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/data.h"
#include "data/file_menu_tables.h"
#include "data/data_internal.h"
#include "system/dev_state.h"

#define NAME_CHARACTERS 8

enum {
    OVERLAY_SCENE = 4,
    FIRST_READ = 0,                     /* the reads of the scene by their order */
    THIRD_READ = 2,
    FIRST_BYTES = 8 * 2048,
    THIRD_BYTES = 12 * 2048,
    FIRST_BASE = 0x8000,                /* where the original ran the first read's bytes */
    SECOND_WINDOW = 0xA000,             /* where it mapped the third read's last 8 KB */
    SECOND_WINDOW_FROM = 8 * 2048,      /* and where they begin in that read */
    FIRST_WINDOW_BYTES = SECOND_WINDOW - FIRST_BASE, /* the first read is visible only below the second window */
    SECOND_WINDOW_BYTES = 4 * 2048,
    CURSOR_PLACES_AT = 0xAD1F,
    CURSOR_FRAMES_AT = 0x9D55,
    CURSOR_FIRST_ITEMS_AT = 0x9CBE,
    CURSOR_LAST_ITEMS_AT = 0x9CC4,
    TEXT_ROW_ADDRESSES_AT = 0xA894,
    TEXT_COLOUR_ADDRESSES_AT = 0xA901,
    PERCENT_ADDRESSES_AT = 0xA845,
    TEXT_PALETTES_AT = 0xA91B,
    FACE_TILES_AT = 0xA9BE,
    OBJECT_LISTS_AT = 0xA55A,
    CLEARED_OFFSETS_AT = 0xAFD6,
    CLEARED_MASKS_AT = 0xAFE3,
    GLYPH_FIRST_AT = 0x8620,            /* the glyphs the menu's text takes from the overlay, not the font (32 bytes each) */
    GLYPH_C9_AT = 0x8600,
    GLYPH_72_AT = 0x8640,
    GLYPH_E081_AT = 0x85E0,
    MARK_TEXTS_AT = 0xAA7B,
    RECORD_SCORES_AT = 0xAD01,
    ENTRY_OFFSETS_AT = 0xB90A,
    ENTRY_MASKS_AT = 0xB917,
    BOUGHT_MASKS_AT = 0xB993,
    ENTRY_PLACES_AT = 0xBA2F,
    ENTRY_NAMES_AT = 0xBA4B,
    UNKNOWN_NAME_AT = 0xBA67,
    LIST_BY_ITEM_AT = 0x9964,
    KIND_BY_ITEM_AT = 0x9A30,
    PICTURE_BY_CHARACTER_AT = 0x9A38,
    CURSOR_BY_ITEM_AT = 0x9AFF,
    NAME_GRID_AT = 0x9645,
    NAME_COLUMN_PLACES_AT = 0x9696,
    NAME_ROW_PLACES_AT = 0x969E,
    NAME_CHEAT_AT = 0x97EF,
    DEFAULT_NAMES_AT = 0x980D,
    MUSIC_TRACKS_AT = 0xB705,
    MENU_MESSAGES_AT = 0xBD6D,
    PORTRAIT_X_AT = 0xB049,
    MARK_X_AT = 0xB066,
    SHOP_STAGES_AT = 0xB881,
    MAP_NEIGHBOURS_AT = 0xAF49,
    MAP_X_AT = 0xAFF0,
    MAP_Y_AT = 0xAFFE,
    MAP_PATH_X_AT = 0xB0FC,
    MAP_PATH_Y_AT = 0xB109,
    MAP_PATHS_AT = 0xB0EF,
    MAP_LINKS_AT = 0xB13B,
    MAP_CURSOR_LIST_AT = 0xB177,
    MAP_BLINK_FRAMES_AT = 0xB1A8,
    MAP_PATH_LISTS_AT = 0xB1CA,
    MAP_NAMES_AT = 0xB23A,
    MAP_TEXTS_A_AT = 0xB365,
    MAP_TEXTS_B_AT = 0xB4F8,
    PORTRAIT_LISTS_AT = 0xBC90,
    FLASH_LISTS_AT = 0xBC98
};

static uint8_t first[FIRST_BYTES];
STATE_KEEP(first);
static uint8_t third[THIRD_BYTES];
STATE_KEEP(third);
static int loaded;
STATE_KEEP(loaded);

void file_menu_tables_load(void)
{
    SceneStep steps[32];
    unsigned count, reads = 0;

    if (loaded)
        return;
    count = scene_steps(OVERLAY_SCENE, steps, sizeof steps / sizeof steps[0]);
    for (unsigned i = 0; i < count && i < sizeof steps / sizeof steps[0]; i++) {
        if (steps[i].kind != SCENE_STEP_READ)
            continue;
        if (reads == FIRST_READ && scene_read(&steps[i], first, FIRST_BYTES) != FIRST_BYTES)
            break;
        if (reads == THIRD_READ && scene_read(&steps[i], third, THIRD_BYTES) != THIRD_BYTES)
            break;
        if (reads == THIRD_READ) {
            loaded = 1;
            return;
        }
        reads++;
    }
    fprintf(stderr, "menu: the file menu's overlay is not in the assets or is short: run tools/extract_assets.py again\n");
    exit(1);
}

/* The byte at an address the overlay's code read it at: in the first read's window below the second window, or in the mapped last 8 KB. */
static uint8_t at(unsigned address)
{
    file_menu_tables_load();
    if (address >= FIRST_BASE && address - FIRST_BASE < FIRST_WINDOW_BYTES)
        return first[address - FIRST_BASE];
    if (address >= SECOND_WINDOW && address - SECOND_WINDOW < SECOND_WINDOW_BYTES)
        return third[SECOND_WINDOW_FROM + (address - SECOND_WINDOW)];
    fprintf(stderr, "menu: a read outside the file menu's overlay\n");
    exit(1);
}

/* Where an address of the overlay lies in the bytes read, for the lists the menu steps along. */
static const uint8_t *pointer_to(unsigned address)
{
    (void)at(address);
    if (address >= FIRST_BASE && address - FIRST_BASE < FIRST_WINDOW_BYTES)
        return first + (address - FIRST_BASE);
    return third + SECOND_WINDOW_FROM + (address - SECOND_WINDOW);
}

static unsigned word_at(unsigned address)
{
    return at(address) | at(address + 1) << 8;
}

uint8_t file_menu_cleared_offset(unsigned item)
{
    return at(CLEARED_OFFSETS_AT + item);
}

uint8_t file_menu_cleared_mask(unsigned item)
{
    return at(CLEARED_MASKS_AT + item);
}

uint8_t file_menu_cursor_place(unsigned value, unsigned cursor, unsigned axis)
{
    unsigned index = (uint8_t)((uint8_t)((value << 1) | (cursor & 1)) << 1);

    return at(CURSOR_PLACES_AT + index + (axis & 1));
}

uint8_t file_menu_cursor_frame(unsigned index)
{
    return at(CURSOR_FRAMES_AT + index);
}

uint8_t file_menu_cursor_first_item(unsigned menu)
{
    return at(CURSOR_FIRST_ITEMS_AT + menu);
}

uint8_t file_menu_cursor_last_item(unsigned menu)
{
    return at(CURSOR_LAST_ITEMS_AT + menu);
}

const uint8_t *file_menu_glyph_text(const uint8_t *string, MapPlace *map, TileWord *tile)
{
    *map = map_place_of((unsigned)(string[0] | string[1] << 8), SCREEN_MAP_COLUMNS);
    *tile = tile_word_of((unsigned)(string[2] | string[3] << 8));
    return string + 4;
}

MapPlace file_menu_text_row_place(unsigned row)
{
    return map_place_of(word_at(TEXT_ROW_ADDRESSES_AT + 2 * row), SCREEN_MAP_COLUMNS);
}

MapPlace file_menu_text_colour_place(unsigned row)
{
    return map_place_of(word_at(TEXT_COLOUR_ADDRESSES_AT + 2 * row), SCREEN_MAP_COLUMNS);
}

MapPlace file_menu_percent_place(unsigned row)
{
    return map_place_of(word_at(PERCENT_ADDRESSES_AT + 2 * row), SCREEN_MAP_COLUMNS);
}

uint8_t file_menu_text_palette(unsigned index)
{
    return at(TEXT_PALETTES_AT + index);
}

uint8_t file_menu_face_tile(unsigned face, unsigned half)
{
    return at(FACE_TILES_AT + 2 * face + half);
}

const uint8_t *file_menu_object_list(unsigned list)
{
    unsigned address = word_at(OBJECT_LISTS_AT + 2 * list);

    at(address);
    return address >= SECOND_WINDOW ? &third[SECOND_WINDOW_FROM + (address - SECOND_WINDOW)] : &first[address - FIRST_BASE];
}

const uint8_t *file_menu_portrait_list(unsigned index)
{
    return pointer_to(word_at(PORTRAIT_LISTS_AT + 2 * (index & 0x7F)));
}

const uint8_t *file_menu_flash_list(unsigned index)
{
    return pointer_to(word_at(FLASH_LISTS_AT + 2 * (index & 1)));
}

const uint8_t *file_menu_glyph_table(FileMenuGlyph which)
{
    switch (which) {
    case GLYPH_FIRST:
        return pointer_to(GLYPH_FIRST_AT);
    case GLYPH_C9:
        return pointer_to(GLYPH_C9_AT);
    case GLYPH_72:
        return pointer_to(GLYPH_72_AT);
    default:
        return pointer_to(GLYPH_E081_AT);
    }
}

const uint8_t *file_menu_mark_text(unsigned mark)
{
    return pointer_to(word_at(MARK_TEXTS_AT + 2 * mark));
}

uint16_t file_menu_record_score(unsigned entry)
{
    return (uint16_t)word_at(RECORD_SCORES_AT + 2 * entry);
}

uint8_t file_menu_entry_offset(unsigned entry)
{
    return at(ENTRY_OFFSETS_AT + entry);
}

uint8_t file_menu_entry_mask(unsigned entry)
{
    return at(ENTRY_MASKS_AT + entry);
}

uint8_t file_menu_bought_mask(unsigned entry)
{
    return at(BOUGHT_MASKS_AT + entry);
}

MapPlace file_menu_entry_place(unsigned entry)
{
    return map_place_of(word_at(ENTRY_PLACES_AT + 2 * entry), SCREEN_MAP_COLUMNS);
}

const uint8_t *file_menu_entry_name(unsigned entry)
{
    return pointer_to(word_at(ENTRY_NAMES_AT + 2 * entry));
}

const uint8_t *file_menu_unknown_name(void)
{
    return pointer_to(word_at(UNKNOWN_NAME_AT));
}

uint8_t file_menu_list_by_item(unsigned item)
{
    return at(LIST_BY_ITEM_AT + item);
}

uint8_t file_menu_kind_by_item(unsigned item)
{
    return at(KIND_BY_ITEM_AT + item);
}

uint8_t file_menu_picture_by_character(unsigned character)
{
    return at(PICTURE_BY_CHARACTER_AT + character);
}

uint8_t file_menu_cursor_by_item(unsigned item)
{
    return at(CURSOR_BY_ITEM_AT + item);
}

uint8_t file_menu_name_grid(unsigned index)
{
    return at(NAME_GRID_AT + index);
}

uint8_t file_menu_name_column_place(unsigned column)
{
    return at(NAME_COLUMN_PLACES_AT + column);
}

uint8_t file_menu_name_row_place(unsigned row)
{
    return at(NAME_ROW_PLACES_AT + row);
}

uint8_t file_menu_name_cheat(unsigned index)
{
    return at(NAME_CHEAT_AT + index);
}

uint8_t file_menu_default_name(unsigned slot, unsigned index)
{
    return at(DEFAULT_NAMES_AT + slot * NAME_CHARACTERS + index);
}

uint8_t file_menu_music_track(unsigned choice)
{
    return at(MUSIC_TRACKS_AT + choice);
}

const uint8_t *file_menu_message(unsigned index)
{
    return pointer_to(word_at(MENU_MESSAGES_AT + 2 * index));
}

uint8_t file_menu_portrait_x(unsigned index)
{
    return at(PORTRAIT_X_AT + index);
}

uint8_t file_menu_mark_x(unsigned index)
{
    return at(MARK_X_AT + index);
}

uint8_t file_menu_shop_stage(unsigned entry)
{
    return at(SHOP_STAGES_AT + entry);
}

uint8_t file_menu_map_neighbour(unsigned direction, unsigned position)
{
    return at(word_at(MAP_NEIGHBOURS_AT + 2 * direction) + position);
}

uint8_t file_menu_map_x(unsigned position)
{
    return at(MAP_X_AT + position);
}

uint8_t file_menu_map_y(unsigned position)
{
    return at(MAP_Y_AT + position);
}

uint8_t file_menu_map_path(unsigned position)
{
    return at(MAP_PATHS_AT + position);
}

uint8_t file_menu_map_path_x(unsigned position)
{
    return at(MAP_PATH_X_AT + position);
}

uint8_t file_menu_map_path_y(unsigned position)
{
    return at(MAP_PATH_Y_AT + position);
}

uint8_t file_menu_map_link(unsigned position)
{
    return at(MAP_LINKS_AT + position);
}

const uint8_t *file_menu_map_cursor_list(void)
{
    return pointer_to(MAP_CURSOR_LIST_AT);
}

uint8_t file_menu_map_blink_frame(unsigned mark)
{
    return at(MAP_BLINK_FRAMES_AT + mark);
}

const uint8_t *file_menu_map_path_list(unsigned path)
{
    return pointer_to(word_at(MAP_PATH_LISTS_AT + 2 * path));
}

const uint8_t *file_menu_map_name(unsigned position)
{
    return pointer_to(word_at(MAP_NAMES_AT + 2 * position));
}

const uint8_t *file_menu_map_text(unsigned character, unsigned position)
{
    return pointer_to(word_at((character != 0 ? MAP_TEXTS_B_AT : MAP_TEXTS_A_AT) + 2 * position));
}
