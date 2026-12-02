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

enum {
    OVERLAY_SCENE = 4,
    FIRST_READ = 0,                     /* the reads of the scene by their order */
    THIRD_READ = 2,
    FIRST_BYTES = 8 * 2048,
    THIRD_BYTES = 12 * 2048,
    FIRST_BASE = 0x8000,                /* where the original ran the first read's bytes */
    SECOND_WINDOW = 0xA000,             /* where it mapped the third read's last 8 KB */
    SECOND_WINDOW_FROM = 8 * 2048,      /* and where they begin in that read */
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
    CLEARED_MASKS_AT = 0xAFE3
};

static uint8_t first[FIRST_BYTES];
static uint8_t third[THIRD_BYTES];
static int loaded;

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

/* The byte at an address the overlay's code read it at: in the first read's window, or in the mapped last 8 KB. */
static uint8_t at(unsigned address)
{
    file_menu_tables_load();
    if (address >= FIRST_BASE && address - FIRST_BASE < FIRST_BYTES)
        return first[address - FIRST_BASE];
    if (address >= SECOND_WINDOW && address - SECOND_WINDOW < SECOND_WINDOW_BYTES)
        return third[SECOND_WINDOW_FROM + (address - SECOND_WINDOW)];
    fprintf(stderr, "menu: a read outside the file menu's overlay\n");
    exit(1);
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

uint16_t file_menu_text_row_address(unsigned row)
{
    return (uint16_t)word_at(TEXT_ROW_ADDRESSES_AT + 2 * row);
}

uint16_t file_menu_text_colour_address(unsigned row)
{
    return (uint16_t)word_at(TEXT_COLOUR_ADDRESSES_AT + 2 * row);
}

uint16_t file_menu_percent_address(unsigned row)
{
    return (uint16_t)word_at(PERCENT_ADDRESSES_AT + 2 * row);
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
