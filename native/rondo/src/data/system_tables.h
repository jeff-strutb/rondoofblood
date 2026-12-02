/*
 * system_tables.h: the resident kernel's tables the kernel code reads (the scene loader, the demo's stages), written
 * from the routines that read them (docs/rondo/native/BOOT.md section 4).
 */
#ifndef RONDO_SYSTEM_TABLES_H
#define RONDO_SYSTEM_TABLES_H

#include <stdbool.h>
#include <stdint.h>

#define SCENE_IMAGE_BYTES 0x6000u       /* the three 8 KB banks the scenes' reads fill, from the first one's start */
#define ATTRACT_STAGES 5

/* Where the scene read of op `op` (1 to 7) starts in the scene image, from the table the loader indexed by the op
   (SceneReadDestinations, disc_load.c:955); UINT32_MAX when the table puts it outside the image. */
uint32_t scene_read_offset(unsigned op);
/* The pointer the scene overlay's call is given for the table offset `offset` (SceneCallTable, disc_load.c:864). */
uint16_t scene_call_pointer(unsigned offset);
/* The stage the demo plays at step `step` (< ATTRACT_STAGES) (AttractStages, game_mode.c:446). */
uint8_t attract_stage(unsigned step);


/* A row of the first stage's spawn tables (its overlay, SpawnStageObject): the object slot to fill, its frame, its sprite set and its X and Y
   low bytes; false when the row is past the eight or the overlay is not loaded. */
bool stage_spawn_row_values(const uint8_t *bank, unsigned row, uint8_t *slot, uint8_t *frame, uint8_t *sprite_set, uint8_t *x_lo, uint8_t *y_lo);

/* The three banks the scene op list maps at step `index` (the bank numbers of its three windows, counted from the first
   bank of the game's RAM); false when that step is not that op. */
bool scene_step_banks(unsigned scene, unsigned index, uint8_t banks[3]);

/* Up to `max` bytes of the resident kernel from the address a pointer of the kernel's own tables holds. */
unsigned kernel_bytes(uint16_t address, uint8_t *out, unsigned max);


/* The stage ending's tables in the first stage's overlay (`overlay` its bank at the overlay's first address): the byte `index` of the
   table of speeds, of timers, or of the fade rows (4 bytes a row: VRAM address, columns, step), and the offset `index` (0 to 7) of
   the mask buffer's cells one masking step touches. 0 past the bank. */
enum { ENDING_SPEEDS, ENDING_TIMERS, ENDING_FADE };
uint8_t stage_ending_byte(const uint8_t *overlay, unsigned table, unsigned index);
uint8_t stage_mask_offset(const uint8_t *overlay, unsigned index);

/* The stage's screen-flash object: byte `index` (0 or 1) of the table of first frames or of lists, by the flash's kind's bit 0. */
enum { FLASH_FRAMES, FLASH_LISTS };
uint8_t stage_flash_byte(const uint8_t *overlay, unsigned table, unsigned index);


/* The stage's palette effects' tables (sector 0251's effect code in bank 4 : `bank`): the list a number names for kinds 1, 2 and 3, the
   entry of kind 4's colour table, the blocks of packed colours a pointer names, and kind 5's colours and palettes. Reads outside the
   bank give zeros. */
/* The stage whose effect and list channel code is in bank 4: stage 1's (sector 0251) or stage 2's (0511), which differ in four table addresses. */
void stage_effect_select(uint8_t stage);
const uint8_t *stage_effect_list(const uint8_t *bank, uint8_t list);
const uint8_t *stage_effect_fade_list(const uint8_t *bank, uint8_t list);
const uint8_t *stage_effect_shade_list(const uint8_t *bank, uint8_t list);
const uint8_t *stage_effect_colour(const uint8_t *bank, uint8_t list);
const uint8_t *stage_effect_blocks(const uint8_t *bank, unsigned pointer);
uint16_t stage_effect_flash_colour(const uint8_t *bank, unsigned index);
const uint8_t *stage_effect_flash_palettes(const uint8_t *bank);


/* The stage's list channels' tables (bank 4 : `bank`): the table of lists a kind 1 channel plays, the video-memory list a number names, and the
   address of the list of copies a kind 3 channel steps. */
const uint8_t *stage_channel_list(const uint8_t *bank, uint8_t list);
const uint8_t *stage_vram_list(const uint8_t *bank, uint8_t number);
unsigned stage_copy_list_address(const uint8_t *bank, uint8_t list);

/* Where a stage's overlay keeps the section tables the stage start reads (addresses in the overlay, run at $8000): the list channel's list by
   section, the section scripts (two a section), the section order, the records of the stage lists, the VRAM runs' lists, and the entry
   records. */
typedef struct StageTables {
    uint16_t lists, scripts, order, records, vram_runs, entries;
} StageTables;
StageTables stage_tables(uint8_t stage);

#endif
