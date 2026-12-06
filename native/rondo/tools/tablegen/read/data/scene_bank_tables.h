/*
 * scene_bank_tables.h: the palette effects' and the list channels' tables of the program the scenes loaded into the effects
 * bank (scene_bank_tables.c). The cutscene pairs (between stages and after them) each load their own copy of that program,
 * with its own tables, over the title's: the original's effect step and list channels then ran that copy, so they read its
 * tables. These readers read whatever the last scene put in that bank, as the original's code did.
 */
#ifndef RONDO_SCENE_BANK_TABLES_H
#define RONDO_SCENE_BANK_TABLES_H

#include <stdint.h>

#include "data/data.h"

/* Kind 1's, kind 2's and kind 3's list of packed palettes, by list number (below $80; the negative tables lie at places only
   each copy's code names, and no cutscene starts a list of $80 or more). */
const uint8_t *scene_bank_effect_list(uint8_t list);
const uint8_t *scene_bank_effect_fade_list(uint8_t list);
const uint8_t *scene_bank_effect_shade_list(uint8_t list);
/* The packed palette's blocks a pointer word names. */
const uint8_t *scene_bank_effect_blocks(const uint8_t *pointer);
/* A kind 1 channel's list. */
const uint8_t *scene_bank_channel_list(uint8_t list);
/* A video-memory list by number (below $80, as above). */
VramList scene_bank_vram_list(uint8_t number);

#endif
