/*
 * scene_bank_data.h: the palette effects' lists and the video-memory lists of the program each cutscene pair loads into the
 * effects bank, as the game holds them: the schema of gen/scene_bank_data.c, which tools/tablegen/gen_scene_bank.c writes from
 * the disc. data/scene_bank_tables.c reads them for the rest of the game (scene_bank_tables.h says what each is). An array's
 * length is every index its reader can give, the reasons being in gen_scene_bank.c.
 */
#ifndef RONDO_SCENE_BANK_DATA_H
#define RONDO_SCENE_BANK_DATA_H

#include <stdint.h>

#include "data/effect_lists.h"
#include "data/vram_list.h"

#define SCENE_BANK_PAIRS 7              /* the pairs whose second scenes are $03, $0B, $0D, $0F, $59, $5B and $5D, in that order */
#define SCENE_BANK_LISTS 20             /* a list number below $80: the largest disc extent is the video-memory table of pair $0E, $9809 to $9831 = 20 (effect up to 4, fade 2, shade 3 entries) */

/* The lists a pair's scripts and objects start, by list number (NULL for the others). */
typedef struct SceneBankPair {
    const EffectPaletteList *effect_lists[SCENE_BANK_LISTS];    /* kind 1 */
    const EffectFadeList *fade_lists[SCENE_BANK_LISTS];         /* kind 2 */
    const EffectShadeList *shade_lists[SCENE_BANK_LISTS];       /* kind 3 */
    VramPieceList vram_lists[SCENE_BANK_LISTS];                 /* busy NULL for a list no channel runs */
} SceneBankPair;

typedef struct SceneBankData {
    SceneBankPair pairs[SCENE_BANK_PAIRS];
} SceneBankData;

extern const SceneBankData scene_bank_data;

#endif
