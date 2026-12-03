/*
 * overlay_tables.c: the title overlay's set of tables for the palette effects and the list channels (menu/overlay_tables.h).
 */
#include "data/menu_tables.h"
#include "menu/overlay_tables.h"

const OverlayTables title_overlay_tables = {
    menu_effect_list, menu_effect_fade_list, menu_effect_shade_list, menu_effect_colour, menu_effect_blocks,
    menu_effect_flash_colour, menu_effect_flash_palettes, menu_channel_list, menu_copy_list_start, menu_copy_step,
    menu_vram_list
};
