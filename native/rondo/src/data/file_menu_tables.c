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

uint8_t file_menu_cleared_offset(unsigned item)
{
    return at(CLEARED_OFFSETS_AT + item);
}

uint8_t file_menu_cleared_mask(unsigned item)
{
    return at(CLEARED_MASKS_AT + item);
}
