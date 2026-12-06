/*
 * scene_bank_tables.h: the palette effects' and the list channels' tables of the program the scenes loaded into the effects
 * bank (scene_bank_tables.c). The cutscene pairs (between stages and after them) each load their own copy of that program,
 * with its own tables, over the title's: the original's effect step and list channels then ran that copy, so they read its
 * tables. They are generated per pair (tools/tablegen/gen_scene_bank.c into gen/scene_bank_data.c, schema scene_bank_data.h) and
 * picked by the scene the game holds (system/scene.c scene_number(): the pair's second scene). A list a pair does not start is
 * the caller's mistake: the reader ends the run with a message.
 */
#ifndef RONDO_SCENE_BANK_TABLES_H
#define RONDO_SCENE_BANK_TABLES_H

#include <stdint.h>

#include "data/effect_lists.h"
#include "data/vram_list.h"

/* Kind 1's, kind 2's and kind 3's list, by list number (below $80; the negative tables lie at places only each copy's code
   names, and no cutscene starts a list of $80 or more): only the lists the pair's scripts and objects start. */
const EffectPaletteList *scene_bank_effect_list(uint8_t list);
const EffectFadeList *scene_bank_effect_fade_list(uint8_t list);
const EffectShadeList *scene_bank_effect_shade_list(uint8_t list);
/* A video-memory list by number (below $80, as above): only the lists the pair's channels run. For vram_pieces_run. */
VramPieceList scene_bank_vram_list(uint8_t number);

#endif
