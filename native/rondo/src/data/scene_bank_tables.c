/*
 * scene_bank_tables.c: the tables of the program in the effects bank, as the generated data holds them (scene_bank_tables.h).
 *
 * The effects bank is RAM bank 4, which the original ran at $8000 (bank $6C). The title's read puts the title's effect and list
 * code there (00C5); each cutscene pair's second scene reads its own copy over it (scenes $03, $0B, $0D, $0F, $59, $5B and $5D:
 * sectors $224F, $23FA, $20C0, $1E65, $267F, $2707 and $25D7), and the pair's two scenes both run with it. Every copy finds
 * its tables through the same words: the lists of kinds 1, 2 and 3 at $9400, $9402 and $9404 and the video-memory lists at $9802
 * (00C5:360 EffectStep and 00C5:151 VramListFromIndex, whose bytes the copies are).
 *
 * The lists are generated (scene_bank_data.h) for each pair, and picked by the scene the game holds (system/scene.c
 * scene_number(): the pair's second scene).
 */
#include "data/scene_bank_data.h"
#include "data/scene_bank_tables.h"
#include "system/fault.h"
#include "system/scene.h"

/* The pair the game holds: the pair whose second scene is the scene loaded last. */
static const SceneBankPair *held_pair(void)
{
    static const uint8_t SECOND[SCENE_BANK_PAIRS] = { 0x03, 0x0B, 0x0D, 0x0F, 0x59, 0x5B, 0x5D };

    for (unsigned i = 0; i < SCENE_BANK_PAIRS; i++)
        if (SECOND[i] == scene_number())
            return &scene_bank_data.pairs[i];
    fault("scene_bank_held_pair", "scene", scene_number(), SCENE_BANK_PAIRS);
    return &scene_bank_data.pairs[0];
}

/* The lists a reader gives for one the tables have none of: no entries. */
static const EffectPaletteList no_effect_list = { 0 };
static const EffectFadeList no_fade_list = { 0 };
static const EffectShadeList no_shade_list = { 0 };

const EffectPaletteList *scene_bank_effect_list(uint8_t list)
{
    const EffectPaletteList *l = list < SCENE_BANK_LISTS ? held_pair()->effect_lists[list] : 0;

    if (!l) {
        fault("scene_bank_effect_list", "palette effect list", list, SCENE_BANK_LISTS);
        l = &no_effect_list;
    }
    return l;
}

const EffectFadeList *scene_bank_effect_fade_list(uint8_t list)
{
    const EffectFadeList *l = list < SCENE_BANK_LISTS ? held_pair()->fade_lists[list] : 0;

    if (!l) {
        fault("scene_bank_effect_fade_list", "palette fade list", list, SCENE_BANK_LISTS);
        l = &no_fade_list;
    }
    return l;
}

const EffectShadeList *scene_bank_effect_shade_list(uint8_t list)
{
    const EffectShadeList *l = list < SCENE_BANK_LISTS ? held_pair()->shade_lists[list] : 0;

    if (!l) {
        fault("scene_bank_effect_shade_list", "palette shade list", list, SCENE_BANK_LISTS);
        l = &no_shade_list;
    }
    return l;
}

VramPieceList scene_bank_vram_list(uint8_t number)
{
    VramPieceList l;

    l.busy = l.idle = 0;
    if (number < SCENE_BANK_LISTS)
        l = held_pair()->vram_lists[number];
    if (!l.busy) {
        fault("scene_bank_vram_list", "video-memory list", number, SCENE_BANK_LISTS);
        l.idle = 0;                     /* no pieces: vram_pieces_run puts nothing */
    }
    return l;
}
