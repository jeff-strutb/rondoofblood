#include <stdbool.h>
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
static const EffectLayout effect_first = { 0x89E5u, 0x8A0Du, 0x901Fu, 0x901Fu };    /* stage 1: sector 0251 */
static const EffectLayout effect_second = { 0x89DBu, 0x89DDu, 0x9349u, 0x9349u };   /* stage 2: sector 0511 */
static const EffectLayout *effect_layout = &effect_first;

void stage_effect_select(uint8_t stage)
{
    effect_layout = (stage & 0xBFu) == 2 ? &effect_second : &effect_first;   /* the other stages: the first's, until their copies are read */
}
#define EFFECT_FLASH_COLOURS 0x8612u
#define EFFECT_FLASH_PALETTES 0x8692u

static const uint8_t effect_zeros[512];

static const uint8_t *effect_place(const uint8_t *bank, unsigned address)
{
    return address >= OVERLAY_FIRST && address - OVERLAY_FIRST < OVERLAY_BANK_BYTES ? bank + (address - OVERLAY_FIRST) : effect_zeros;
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
    static const StageTables first = { 0x9B86u, 0x9B8Eu, 0x9B90u, 0x9B98u, 0x9BA0u, 0x9BC2u };    /* stage 1 (024E, 024F) */
    static const StageTables second = { 0x9C12u, 0x9C1Au, 0x9C20u, 0x9C28u, 0x9C30u, 0x9C71u };   /* stage 2 (050D, 050E, 050F) */

    switch (stage & 0xBFu) {                    /* the second route's bit does not change the overlay */
    case 2:
        return second;
    default:
        return first;                           /* the other stages' tables are not read yet: the first's, as the stage 1 flow had them */
    }
}
