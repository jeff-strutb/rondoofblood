#include <stdbool.h>
#include <string.h>
#include "data/data_internal.h"
#include "data/system_tables.h"

#define SCENE_READ_DESTINATIONS 0x70F8u         /* a word an op: where the read goes */
#define SCENE_CALL_TABLE 0x72C8u                /* a word a call */
#define ATTRACT_STAGE_TABLE 0x51B1u             /* a byte a step */
#define IMAGE_BASE 0x8000u                      /* the first scene bank's address */

uint32_t scene_read_offset(unsigned op)
{
    uint32_t address = kernel16(SCENE_READ_DESTINATIONS + 2u * op);

    if (address < IMAGE_BASE || address - IMAGE_BASE >= SCENE_IMAGE_BYTES)
        return UINT32_MAX;
    return address - IMAGE_BASE;
}

uint16_t scene_call_pointer(unsigned offset)
{
    return kernel16(SCENE_CALL_TABLE + offset);
}

uint8_t attract_stage(unsigned step)
{
    return kernel8(ATTRACT_STAGE_TABLE + (step % ATTRACT_STAGES));
}

/* ---- the banks a scene's script maps (the op that maps three banks, disc_load.c:996) ---- */
#define SCENE_RECORDS 0x74D1u
#define SCENE_RECORD_BYTES 5u
#define SCENE_WALK_MAX 256u
enum { OP_BANKS = 0, OP_GOTO = 0xC0, OP_CALL_TWO = 0x80, OP_COPY_TILES = 0x81, OP_CALL_BY_SCENE = 0x82, OP_CALL_ONE = 0x83 };

/* Walks the scene's op list as data/ does (data.h scene_steps: a jump op follows and is not a step, an op the loader
   does not know ends the list) to step number `index`. */
bool scene_step_banks(unsigned scene, unsigned index, uint8_t banks[3])
{
    uint32_t list = kernel16(SCENE_RECORDS + scene * SCENE_RECORD_BYTES + 3);
    unsigned step = 0;

    for (unsigned visited = 0; visited < SCENE_WALK_MAX; visited++) {
        uint8_t op = kernel8(list);

        if (op == OP_GOTO) {
            list = kernel16(list + 1);
            continue;
        }
        if (op == OP_BANKS) {
            if (step == index) {
                banks[0] = kernel8(list + 1);
                banks[1] = kernel8(list + 2);
                banks[2] = kernel8(list + 3);
                return true;
            }
            list += 4;
        } else if (op < 0x80) {
            list += 3;
        } else if (op == OP_CALL_TWO || op == OP_COPY_TILES || op == OP_CALL_BY_SCENE || op == OP_CALL_ONE) {
            list += 1;
        } else {
            return false;
        }
        if (step++ == index)
            return false;
    }
    return false;
}

/* A run of the resident kernel's bytes from the address the original's pointer holds (a VRAM list the scene loader runs
   lies there); returns how many bytes were copied (up to `max`, and to the kernel's end). */
unsigned kernel_bytes(uint16_t address, uint8_t *out, unsigned max)
{
    unsigned n = 0;

    while (n < max && address + n < KERNEL_END) {
        out[n] = kernel8(address + n);
        n++;
    }
    return n;
}

/* The first stage's spawn tables, five parallel tables of eight rows in its overlay (the bank the caller passes: the stage overlay, run at $8000). */
#define OVERLAY_FIRST 0x8000u
#define SPAWN_SLOTS 0x93D0u
#define SPAWN_FRAMES 0x93D8u
#define SPAWN_SPRITE_SETS 0x93E0u
#define SPAWN_X_LO 0x93E8u
#define SPAWN_Y_LO 0x93F0u
#define SPAWN_ROWS 8u

bool stage_spawn_row_values(const uint8_t *bank, unsigned row, uint8_t *slot, uint8_t *frame, uint8_t *sprite_set, uint8_t *x_lo, uint8_t *y_lo)
{
    if (row >= SPAWN_ROWS)
        return false;
    *slot = bank[SPAWN_SLOTS - OVERLAY_FIRST + row];
    *frame = bank[SPAWN_FRAMES - OVERLAY_FIRST + row];
    *sprite_set = bank[SPAWN_SPRITE_SETS - OVERLAY_FIRST + row];
    *x_lo = bank[SPAWN_X_LO - OVERLAY_FIRST + row];
    *y_lo = bank[SPAWN_Y_LO - OVERLAY_FIRST + row];
    return true;
}

/* ---- the stage ending (StepStageEnding, 024E:7C4): its tables in the first stage's overlay (run at $8000) ---- */
#define ENDING_SPEEDS_AT 0x9049u
#define ENDING_TIMERS_AT 0x904Fu
#define ENDING_FADE_AT 0x9056u
#define MASK_OFFSETS_AT 0x9149u         /* StageMaskOffsets: 00 01 20 21 40 41 60 61 */
#define OVERLAY_BANK_BYTES (8u * 1024u)

static uint8_t overlay_byte(const uint8_t *overlay, unsigned address)
{
    unsigned at = address - OVERLAY_FIRST;

    return at < OVERLAY_BANK_BYTES ? overlay[at] : 0;
}

uint8_t stage_ending_byte(const uint8_t *overlay, unsigned table, unsigned index)
{
    static const unsigned first[] = { ENDING_SPEEDS_AT, ENDING_TIMERS_AT, ENDING_FADE_AT };

    return table <= ENDING_FADE ? overlay_byte(overlay, first[table] + index) : 0;
}

uint8_t stage_mask_offset(const uint8_t *overlay, unsigned index)
{
    return overlay_byte(overlay, MASK_OFFSETS_AT + index);
}

/* ---- the stage's screen-flash object (the four step routines of system/stage_flash.c): two tables of two bytes in the overlay ---- */
#define FLASH_FRAMES_AT 0x9CFDu         /* the first frame of the flash by its kind's bit 0 */
#define FLASH_LISTS_AT 0x9CFFu          /* the list a frame adds to its number, by the same bit */

uint8_t stage_flash_byte(const uint8_t *overlay, unsigned table, unsigned index)
{
    return overlay_byte(overlay, (table == FLASH_LISTS ? FLASH_LISTS_AT : FLASH_FRAMES_AT) + (index & 1u));
}

/* ---- the stage's palette effects (system/stage_effects.c): the tables of sector 0251's effect code, which the loader's tile copy puts in
   the first 5 KB of bank 4 and whose pointer words ($9400 on) lie past it, in the front end's overlay left there. `bank` is bank 4. ---- */
#define EFFECT_LIST_POINTER 0x9400u
#define EFFECT_FADE_POINTER 0x9402u
#define EFFECT_SHADE_POINTER 0x9404u
#define EFFECT_COLOUR_POINTER 0x9406u
#define EFFECT_LIST_NEGATIVE 0x89C3u    /* the tables a list number with its top bit set picks from */
/* the tables that differ by stage (stage_effect_select): */
typedef struct EffectLayout {
    unsigned fade_negative, colour_negative, vram_second, copy_lists;
} EffectLayout;
/* by stage index: fade negative, colour negative, VRAM list second table, copy lists. From the record's copies of the effect and list channel
   code in each stage's sector 4 on from the overlay's start (RunListChannelBody, VramListFromTable, EffectFade/EffectColour WithTable). A zero is
   a table the record has no copy of: it reads zeros (no effect), and the kind 1 negative table ($89C3) is taken as stage 1's in every stage. */
static const EffectLayout effect_normal[17] = {
    [0] = { 0x89E5u, 0x8A0Du, 0x901Fu, 0x901Fu },       /* 0251 */
    [2] = { 0x89DBu, 0x89DDu, 0x9349u, 0x9349u },       /* 0511 */
    [4] = { 0x89E3u, 0x89E3u, 0x9236u, 0x91F2u },       /* 07D1 */
    [5] = { 0x89D7u, 0x89D7u, 0x8E90u, 0x8DECu },       /* 0931 */
    [6] = { 0, 0, 0x8E5Du, 0x8E25u },                   /* 0A91 */
    [7] = { 0x89C7u, 0x89C7u, 0x8CA7u, 0x8CA7u },       /* 0BF1 */
    [8] = { 0, 0, 0x8D9Cu, 0x8D0Cu },                   /* 0D51 */
    [9] = { 0x89DFu, 0x89DFu, 0x8FBBu, 0x8FBBu },       /* 0EB1 */
    [10] = { 0, 0, 0x8F58u, 0x8F58u },                  /* 1011 */
    [11] = { 0, 0, 0x9089u, 0x9049u },                  /* 1171 */
    [12] = { 0x8A0Bu, 0x8A0Bu, 0, 0x8F7Bu },            /* 12D1 */
    [14] = { 0x89E1u, 0x89E1u, 0x917Eu, 0x8F06u },      /* 1611 */
    [16] = { 0, 0, 0x92F6u, 0x92F6u }                   /* 18D1 */
};
static const EffectLayout effect_secret[15] = {
    [0] = { 0x89E5u, 0x8A0Du, 0x901Fu, 0x901Fu },       /* 0251 again */
    [2] = { 0, 0x89E5u, 0x8E4Bu, 0x8E4Bu },             /* 05C1 */
    [3] = { 0x89E7u, 0x89E7u, 0x8E95u, 0x8E95u },       /* 0721 */
    [4] = { 0x89E9u, 0x89E9u, 0x901Eu, 0x901Eu },       /* 0881 */
    [5] = { 0, 0, 0x9020u, 0x8FEAu },                   /* 09E1 */
    [6] = { 0x8A01u, 0x8A01u, 0x8DE0u, 0x8DD8u },       /* 0B41 */
    [7] = { 0, 0, 0, 0 },                               /* 0CA1: none in the record */
    [8] = { 0, 0, 0x8D36u, 0x8D2Eu },                   /* 0E01 */
    [9] = { 0, 0, 0x8D2Eu, 0x8D2Eu },                   /* 0F61 */
    [10] = { 0x8A25u, 0x8A25u, 0x8E56u, 0x8E56u },      /* 10C1 */
    [14] = { 0x89F3u, 0x89F3u, 0x8FEBu, 0x8FEBu }       /* 16C1 */
};
static const EffectLayout *effect_layout = &effect_normal[0];

void stage_effect_select(uint8_t stage)
{
    unsigned index = stage & 0x3Fu;

    if (stage & 0x80u)
        effect_layout = index < 15 ? &effect_secret[index] : &effect_normal[0];
    else
        effect_layout = index < 17 ? &effect_normal[index] : &effect_normal[0];
}
#define EFFECT_FLASH_COLOURS 0x8612u
#define EFFECT_FLASH_PALETTES 0x8692u

/* What a table the record has no copy of reads: list ends ($FF) all through, so a list read from it ends at once (the lists end on $FF, and
   a hold of $FF is the longest wait, not a loop). */
static uint8_t effect_ends[512];

static const uint8_t *effect_place(const uint8_t *bank, unsigned address)
{
    if (address >= OVERLAY_FIRST && address - OVERLAY_FIRST < OVERLAY_BANK_BYTES)
        return bank + (address - OVERLAY_FIRST);
    if (effect_ends[0] == 0)
        memset(effect_ends, 0xFF, sizeof effect_ends);
    return effect_ends;
}

static unsigned effect_word(const uint8_t *bank, unsigned address)
{
    const uint8_t *w = effect_place(bank, address);

    return (unsigned)(w[0] | w[1] << 8);
}

static const uint8_t *effect_pointed(const uint8_t *bank, uint8_t list, unsigned pointer, unsigned negative)
{
    unsigned index = (uint8_t)(list << 1);

    if (negative != 0 && (list & 0x80) != 0)
        return effect_place(bank, effect_word(bank, negative + index));
    return effect_place(bank, effect_word(bank, effect_word(bank, pointer) + index));
}

const uint8_t *stage_effect_list(const uint8_t *bank, uint8_t list)
{
    return effect_pointed(bank, list, EFFECT_LIST_POINTER, EFFECT_LIST_NEGATIVE);
}

const uint8_t *stage_effect_fade_list(const uint8_t *bank, uint8_t list)
{
    return effect_pointed(bank, list, EFFECT_FADE_POINTER, effect_layout->fade_negative);
}

const uint8_t *stage_effect_shade_list(const uint8_t *bank, uint8_t list)
{
    return effect_pointed(bank, list, EFFECT_SHADE_POINTER, 0);
}

const uint8_t *stage_effect_colour(const uint8_t *bank, uint8_t list)
{
    unsigned carry = (list & 0x40) != 0;
    unsigned step = (uint8_t)(list << 2);
    unsigned table = (list & 0x80) == 0 ? effect_word(bank, EFFECT_COLOUR_POINTER) : effect_layout->colour_negative;

    return effect_place(bank, table + step + carry);
}

const uint8_t *stage_effect_blocks(const uint8_t *bank, unsigned pointer)
{
    return effect_place(bank, pointer);
}

uint16_t stage_effect_flash_colour(const uint8_t *bank, unsigned index)
{
    return (uint16_t)effect_word(bank, EFFECT_FLASH_COLOURS + index);
}

const uint8_t *stage_effect_flash_palettes(const uint8_t *bank)
{
    return effect_place(bank, EFFECT_FLASH_PALETTES);
}

/* ---- the stage's list channels (system/stage_channels.c): sector 0251's tables in bank 4 (`bank`) ---- */
#define CHANNEL_LISTS_POINTER 0x9800u   /* a word naming the table of the lists a kind 1 channel plays */
#define VRAM_LIST_POINTER 0x9802u       /* the word naming the table of video-memory lists (numbers below $80) */

const uint8_t *stage_channel_list(const uint8_t *bank, uint8_t list)
{
    return effect_place(bank, effect_word(bank, effect_word(bank, CHANNEL_LISTS_POINTER) + (uint8_t)(list << 1)));
}

const uint8_t *stage_vram_list(const uint8_t *bank, uint8_t number)
{
    unsigned index = (uint8_t)(number << 1);

    if (number & 0x80)
        return effect_place(bank, effect_word(bank, effect_layout->vram_second + index));
    return effect_place(bank, effect_word(bank, effect_word(bank, VRAM_LIST_POINTER) + index));
}

unsigned stage_copy_list_address(const uint8_t *bank, uint8_t list)
{
    return effect_word(bank, effect_layout->copy_lists + (uint8_t)(list << 1));
}

/* ---- the per-stage tables of the stage start (stage_start.c): where each stage's overlay keeps its section tables. The code is the same
   in every stage overlay (src/rondo/system/stage_start.c, stage_lists.c, stage_entry.c, stage_vram_runs.c, stage_start_stages.c); the tables
   follow it at the addresses each overlay's copy names. ---- */
StageTables stage_tables(uint8_t stage)
{
    /* by stage index (zStage less its secret and route bits): lists, scripts, order, records, VRAM runs, entries; the overlay's copy in
       parentheses. A zero is a table the record has no copy of (stage start code of the overlay is not in the record's list). */
    static const StageTables normal[17] = {
        [0] = { 0x9B86u, 0x9B8Eu, 0x9B90u, 0x9B98u, 0x9BA0u, 0x9BC2u },     /* 024D */
        [2] = { 0x9C12u, 0x9C1Au, 0x9C20u, 0x9C28u, 0x9C30u, 0x9C71u },     /* 050D */
        [4] = { 0x9CC6u, 0x9CCAu, 0x9CD6u, 0x9CDAu, 0x9CE2u, 0x9D29u },     /* 07CD */
        [5] = { 0x9CC3u, 0x9CCBu, 0x9CD1u, 0x9CD9u, 0x9CDFu, 0x9D6Cu },     /* 092D */
        [6] = { 0x9C9Cu, 0x9CA4u, 0x9CACu, 0x9CB0u, 0x9CB8u, 0x9D50u },     /* 0A8D */
        [7] = { 0x9CBBu, 0x9CBEu, 0x9CC4u, 0x9CC7u, 0x9CCDu, 0x9D05u },     /* 0BED */
        [8] = { 0x9CDBu, 0x9CDFu, 0x9CE7u, 0x9CEBu, 0x9CF3u, 0x9D41u },     /* 0D4D */
        [9] = { 0x9DEAu, 0x9DEEu, 0x9DF6u, 0x9DFAu, 0x9E04u, 0x9E76u },     /* 0EAD */
        [10] = { 0x9C6Cu, 0x9C6Fu, 0x9C75u, 0x9C78u, 0x9C7Eu, 0x9CBAu },    /* 100D */
        [11] = { 0x9C65u, 0x9C6Bu, 0x9C77u, 0x9C7Du, 0x9C89u, 0x9CD4u },    /* 116D */
        [12] = { 0x9F27u, 0x9F2Fu, 0x9F35u, 0x9F3Du, 0x9F45u, 0x9F5Eu },    /* 12CD */
        [14] = { 0x9C9Cu, 0x9C9Fu, 0x9CA5u, 0x9CA8u, 0x9CAEu, 0x9CE6u },    /* 160D */
        [16] = { 0x9EA0u, 0x9EA1u, 0x9EA3u, 0x9EA4u, 0x9EA6u, 0x9EC1u }     /* 18CD */
    };
    static const StageTables secret[15] = {
        [0] = { 0x9B86u, 0x9B8Eu, 0x9B90u, 0x9B98u, 0x9BA0u, 0x9BC2u },     /* the first stage's overlay again */
        [2] = { 0x9E6Du, 0x9E75u, 0x9E77u, 0x9E7Fu, 0x9E87u, 0x9EADu },     /* 05BD */
        [3] = { 0x9F31u, 0x9F39u, 0x9F3Bu, 0x9F43u, 0x9F4Bu, 0x9F70u },     /* 071D */
        [4] = { 0x9E61u, 0x9E62u, 0x9E64u, 0x9E65u, 0x9E67u, 0x9E70u },     /* 087D */
        [5] = { 0x9EA8u, 0x9EA9u, 0x9EABu, 0x9EACu, 0x9EAEu, 0x9EB6u },     /* 09DD */
        [6] = { 0x9E73u, 0x9E74u, 0x9E76u, 0x9E77u, 0x9E79u, 0x9E81u },     /* 0B3D */
        [7] = { 0x9E76u, 0x9E77u, 0x9E79u, 0x9E7Au, 0x9E7Cu, 0x9E84u },     /* 0C9D */
        [8] = { 0x9EA4u, 0x9EA5u, 0x9EA7u, 0x9EA8u, 0x9EAAu, 0x9EB3u },     /* 0DFD */
        [9] = { 0x9F19u, 0x9F1Au, 0x9F1Cu, 0x9F1Du, 0x9F1Fu, 0x9F27u },     /* 0F5D */
        [10] = { 0x9F03u, 0x9F04u, 0x9F06u, 0x9F07u, 0x9F09u, 0x9F1Au },    /* 10BD */
        [14] = { 0x9F3Fu, 0x9F40u, 0x9F42u, 0, 0, 0x9F4Du }                 /* 16BD: no copy of its lists' records or VRAM runs in the record */
    };
    unsigned index = stage & 0x3Fu;                                         /* the second route's bit does not change the overlay */
    const StageTables *table = (stage & 0x80u) ? (index < 15 ? &secret[index] : 0) : (index < 17 ? &normal[index] : 0);

    if (!table || table->lists == 0)
        return normal[0];                       /* a stage the record gives no overlay for: the first's, as the stage 1 flow had them */
    return *table;
}
