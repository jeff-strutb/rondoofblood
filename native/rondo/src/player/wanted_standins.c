/*
 * wanted_standins.c: stand-ins for routines Richter's code calls that another area owns and has not converted yet (PLAN, "Cross-area
 * calls"). Each is weak, as system/standins.c's and object/wanted.c's are, so the owner's definition replaces it when linked, and
 * each prints its name once to stderr. The declarations are in the header named at each; the owner deletes its stand-in here when
 * its definition lands.
 */
#include <stdio.h>

#include "player/player_camera.h"
#include "player/player_internal.h"
#include "player/player_objects.h"
#include "player/player_state.h"
#include "player/player_terrain.h"

#define WEAK __attribute__((weak))

static void said(const char *name, const char *owner)
{
    fprintf(stderr, "rondo: %s is not converted yet (%s): a stand-in answers\n", name, owner);
}

/* n-object (object/terrain): the map at a point of the stage, as Richter's probes read it */
WEAK TerrainPoint stage_tile_read(uint16_t x, uint16_t y)
{
    static unsigned seen;
    TerrainPoint nothing = { 0 };

    if (!seen++)
        said("stage_tile_read", "object/terrain, n-object");
    (void)x;
    (void)y;
    return nothing;
}

/* n-data (data/stage tables): the stage's block pages and tile attributes */
WEAK uint8_t stage_tile_block_page(unsigned block)
{
    static unsigned seen;

    if (!seen++)
        said("stage_tile_block_page", "data, n-data");
    (void)block;
    return 0;
}

WEAK uint8_t stage_tile_attribute(uint8_t page, uint8_t index)
{
    static unsigned seen;

    if (!seen++)
        said("stage_tile_attribute", "data, n-data");
    (void)page;
    (void)index;
    return 0;
}

/* n-object: the debris burst a kind's death starts */
WEAK void start_debris_burst(unsigned slot, unsigned timer)
{
    static unsigned seen;

    if (!seen++)
        said("start_debris_burst", "object, n-object");
    (void)slot;
    (void)timer;
}

/* core (system/layers, system/stage_camera): the scroll's speeds and the camera mode of the stage overlay */
WEAK void scroll_speeds_clear(void)
{
    static unsigned seen;

    if (!seen++)
        said("scroll_speeds_clear", "system/layers, n-kernel");
}

WEAK void scroll_speeds_from_bands(void)
{
    static unsigned seen;

    if (!seen++)
        said("scroll_speeds_from_bands", "system/layers, n-kernel");
}

WEAK void scroll_y_from_level_word(void)
{
    static unsigned seen;

    if (!seen++)
        said("scroll_y_from_level_word", "system/layers, n-kernel");
}

WEAK void stage_camera_mode_other(unsigned mode)
{
    static unsigned seen;

    if (!seen++)
        said("stage_camera_mode_other", "system/stage_camera, n-kernel");
    (void)mode;
}

/* core (system/stage): the stage's clear-bit rows, and the sound fade the death and the stage's exits use */
WEAK uint8_t stage_clear_bit_rows(uint16_t address, uint8_t progress)
{
    static unsigned seen;

    if (!seen++)
        said("stage_clear_bit_rows", "system/stage, n-kernel");
    (void)address;
    (void)progress;
    return 0;
}

WEAK void fade_and_stop_sound(void)
{
    static unsigned seen;

    if (!seen++)
        said("fade_and_stop_sound", "system/mode, n-kernel");
}
