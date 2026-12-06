/*
 * overlay_tables.c: the title overlay's set of tables for the palette effects and the list channels (menu/overlay_tables.h). No
 * code run under the title overlay starts a kind 5 palette effect, so it has no flash tables.
 */
#include "data/menu_tables.h"
#include "menu/overlay_tables.h"

const OverlayTables title_overlay_tables = {
    menu_effect_list, menu_effect_fade_list, menu_effect_shade_list, menu_effect_colour, 0, 0, menu_copy_list, menu_vram_list
};
