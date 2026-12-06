/*
 * scene_bank_tables.c: the tables of the program in the effects bank, read from the game's loaded memory (scene_bank_tables.h).
 *
 * The effects bank is RAM bank 4, which the original ran at $8000 (bank $6C). The title's read puts the title's effect and list
 * code there (00C5); each cutscene pair's second scene reads its own copy over it (scenes $03, $0B, $0D, $0F, $59, $5B and $5D:
 * sectors $224F, $23FA, $20C0, $1E65, $267F, $2707 and $25D7), and the pair's two scenes both run with it. Every copy finds
 * its tables through the same words: the lists of kinds 1, 2 and 3 at $9400, $9402 and $9404, the channel lists at $9800 and
 * the video-memory lists at $9802 (00C5:360 EffectStep and 00C5:151 VramListFromIndex, whose bytes the copies are).
 */
#include <stdio.h>

#include "data/data_internal.h"
#include "data/scene_bank_tables.h"

enum {
    EFFECTS_BANK = 4,                   /* the RAM bank the effect and list code runs from */
    BASE = 0x8000,                      /* where the original ran it */
    EFFECT_LIST_POINTER = 0x9400,       /* words that name the tables of lists */
    EFFECT_FADE_POINTER = 0x9402,
    EFFECT_SHADE_POINTER = 0x9404,
    CHANNEL_LISTS_POINTER = 0x9800,     /* the word that names the table of the lists a kind 1 channel plays */
    VRAM_LIST_POINTER = 0x9802          /* the word that names the table of video-memory lists (numbers below $80) */
};

static const uint8_t outside[512];

/* The bytes from `address` in the effects bank; a place outside it is said once and answered with zeros. */
static const uint8_t *bank_at(unsigned address)
{
    static int said;

    if (address >= BASE && address - BASE < BANK_BYTES)
        return loaded_bank(EFFECTS_BANK) + (address - BASE);
    if (!said) {
        said = 1;
        fprintf(stderr, "rondo: a read outside the effects bank ($%04X)\n", address);
    }
    return outside;
}

static unsigned bank16(unsigned address)
{
    const uint8_t *p = bank_at(address);

    return (unsigned)(p[0] | p[1] << 8);
}

/* The list a number below $80 names: a word of the table the word at `pointer` names, by the number doubled. A number of $80
   or more reads a table only the copy's own code names (its negative table); no cutscene's script starts one. */
static const uint8_t *pointed(uint8_t list, unsigned pointer)
{
    static int said;

    if ((list & 0x80) != 0) {
        if (!said) {
            said = 1;
            fprintf(stderr, "rondo: a cutscene's list $%02X of $80 or more is not converted: it does nothing\n", list);
        }
        return outside;
    }
    return bank_at(bank16(bank16(pointer) + (uint8_t)(list << 1)));
}

const uint8_t *scene_bank_effect_list(uint8_t list)
{
    return pointed(list, EFFECT_LIST_POINTER);
}

const uint8_t *scene_bank_effect_fade_list(uint8_t list)
{
    return pointed(list, EFFECT_FADE_POINTER);
}

const uint8_t *scene_bank_effect_shade_list(uint8_t list)
{
    return pointed(list, EFFECT_SHADE_POINTER);
}

const uint8_t *scene_bank_effect_blocks(const uint8_t *pointer)
{
    return bank_at((unsigned)(pointer[0] | pointer[1] << 8));
}

const uint8_t *scene_bank_channel_list(uint8_t list)
{
    return bank_at(bank16(bank16(CHANNEL_LISTS_POINTER) + (uint8_t)(list << 1)));
}

VramList scene_bank_vram_list(uint8_t number)
{
    VramList list;

    list.entries = pointed(number, VRAM_LIST_POINTER);
    return list;
}
