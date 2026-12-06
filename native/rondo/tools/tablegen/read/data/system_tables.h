/*
 * system_tables.h: the resident kernel's tables the kernel code reads (the scene loader, the demo's stages), written
 * from the routines that read them (docs/rondo/native/BOOT.md section 4).
 */
#ifndef RONDO_SYSTEM_TABLES_H
#define RONDO_SYSTEM_TABLES_H

#include <stdbool.h>
#include <stdint.h>

#include "data/data.h"
#include "data/video_tables.h"

#define ATTRACT_STAGES 5

/* The stage the demo plays at step `step` (< ATTRACT_STAGES) (AttractStages, game_mode.c:446). */
uint8_t attract_stage(unsigned step);


/* A row of the first stage's spawn tables (its overlay, SpawnStageObject): the object slot to fill, its frame, its sprite set and its X and Y
   low bytes; false when the row is past the eight. */
bool stage_spawn_row_values(unsigned row, uint8_t *slot, uint8_t *frame, uint8_t *sprite_set, uint8_t *x_low, uint8_t *y_low);

/* The stage ending's tables in the first stage's overlay: the byte `index` of the table of speeds, of timers, or of the fade rows (4
   bytes a row: VRAM address, columns, step), and the offset `index` (0 to 7) of the mask buffer's cells one masking step touches. 0 past
   the table's bank. */
enum { ENDING_SPEEDS, ENDING_TIMERS, ENDING_FADE };
uint8_t stage_ending_byte(unsigned table, unsigned index);
/* The pattern word the fade table's row `row` (a byte offset in the table, a multiple of four) starts at: its VRAM address word, a word of
   the sprite cells of objects 84 and 85 (stage 2's overlay: $6C00, $6D40, $6D80, $6DC0), counted in words from the store's first. */
unsigned stage_ending_fade_word(unsigned row);
uint8_t stage_mask_offset(unsigned index);

/* The stage's screen-flash object: byte `index` (0 or 1) of the table of first frames or of lists, by the flash's kind's bit 0. */
enum { FLASH_FRAMES, FLASH_LISTS };
uint8_t stage_flash_byte(unsigned table, unsigned index);


/* The stage's palette effects' tables (sector 0251's effect code and its tables): the list a number names for kinds 1, 2 and 3, the
   entry of kind 4's colour table, the blocks of packed colours a list entry's pointer names, and kind 5's colours and palettes. Reads
   outside the effect code's bank give list ends ($FF). */
/* The stage whose effect and list channel code is in the stage scene's effect bank: stage 1's (sector 0251) or stage 2's (0511), which differ in four table addresses. */
void stage_effect_select(uint8_t stage);
const uint8_t *stage_effect_list(uint8_t list);
const uint8_t *stage_effect_fade_list(uint8_t list);
const uint8_t *stage_effect_shade_list(uint8_t list);
const uint8_t *stage_effect_colour(uint8_t list);
/* The blocks of packed colours the pointer word at `pointer` (the two bytes of a list entry that name them) leads to. */
const uint8_t *stage_effect_blocks(const uint8_t *pointer);
uint16_t stage_effect_flash_colour(unsigned index);
const uint8_t *stage_effect_flash_palettes(void);


/* The stage's list channels' tables: the table of lists a kind 1 channel plays, the video-memory list a number names, and where the list of
   copies a kind 3 channel steps starts (a place the channel keeps and stage_copy_step reads: only data/ knows what it is). */
const uint8_t *stage_channel_list(uint8_t list);
VramList stage_vram_list(uint8_t number);
uint16_t stage_copy_list_start(uint8_t list);
CopyStep stage_copy_step(uint16_t place, unsigned map_columns);

/* ---- the stage start's tables (StageStart, src/rondo/system/stage_start.c, stage_lists.c, stage_entry.c, stage_vram_runs.c) ----
   By the stage (zStage as the game holds it) and the section (the stage's zField82; the order table gives its zField83). */
uint8_t stage_section_list(uint8_t stage, unsigned section);                        /* the list channel's list for the section */
uint8_t stage_section_script(uint8_t stage, unsigned section, unsigned character);  /* the section's script for the character */
uint8_t stage_section_order(uint8_t stage, unsigned section);                       /* the entry the section after it uses */
/* The section's list buffer expanded from its record of the stage lists (ExpandStageLists); zeros when the record is not there. The
   buffer is the stage's tile attribute pages, read by stage_terrain_block_page and stage_terrain_attribute. */
void stage_lists_expand(uint8_t stage, unsigned section);
uint8_t stage_terrain_block_page(unsigned block);                                   /* the page of attributes of a map entry's block (8 of them) */
uint8_t stage_terrain_attribute(uint8_t page, uint8_t index);                       /* an attribute of the buffer's page 0 to 2; 0 past them */
/* `count` bytes of the buffer from `at` (counted from its start, the original's $7D00) set to `value` (stage 10's kind $35 writes
   $7E00 to $7E3F). */
void stage_lists_fill(unsigned at, unsigned count, uint8_t value);
/* The section's record of VRAM runs, and its entry record, as the byte streams the stage start steps through; NULL when the stage has none. */
const uint8_t *stage_vram_runs_record(uint8_t stage, unsigned section);
const uint8_t *stage_entry_record(uint8_t stage, unsigned section);
bool stage_raster_has_second_setup(uint8_t effect);                                 /* the raster effect's camera has a second set-up */
uint8_t stage_character_offset(unsigned kind);                                      /* the second character's start moved by the first object's kind less 5 */
uint8_t stage_forced_walk_pad(unsigned side);                                       /* the forced pad of a forced walk by the side the player faces */
uint8_t stage_start_frame(unsigned character);                                      /* the player's frame at a start */

#endif
