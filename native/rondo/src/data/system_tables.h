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


/* A row of the stage's spawn tables (the stage overlay's, SpawnStageObject; those of g.stage): the object slot to fill, its frame, its sprite
   set and its X and Y low bytes; false when the row is past the eight. */
bool stage_spawn_row_values(unsigned row, uint8_t *slot, uint8_t *frame, uint8_t *sprite_set, uint8_t *x_in_screen, uint8_t *y_in_screen);

/* The stage ending's tables in the stage overlay (those of g.stage): the speed and the timer of step `step` (0 to 255),
   the row `row` of the fade table (a byte offset in it: 0, 4, 8 or 12) and the offset `index` (0 to 7) of the mask buffer's cells one
   masking step touches. */
uint8_t stage_ending_speed(unsigned step);        /* twice the step's speed in pixels a frame (an unsigned count: the original shifts it right) */
uint8_t stage_ending_timer(unsigned step);        /* the frames the step lasts */
/* A row of the fade table: the pattern word it starts at (a word of the sprite cells of objects 84 and 85), the columns it masks and the
   step each column moves on by, in words. */
typedef struct StageEndingFade {
    TileWord at;
    uint8_t columns, step;
} StageEndingFade;
StageEndingFade stage_ending_fade(unsigned row);
uint8_t stage_mask_offset(unsigned index);

/* The stage's screen-flash object (the tables of g.stage's overlay): the first frame and the list base of the flash's kind (0 or 1: its start argument's bit 0). */
uint8_t stage_flash_first_frame(unsigned kind);   /* the frame the flash starts at (its list counter is added) */
uint8_t stage_flash_list_base(unsigned kind);     /* the number added to the frame to give the list the flash starts */


/* The stage's palette effects' flash: kind 5's colours and palettes (the lists are data/system_lists_tables.h's). */
uint16_t stage_effect_flash_colour(unsigned index);
/* The colour addresses the flash writes its colour over: the list of the stage's effect code, to its end. */
typedef struct StageFlashPalettes {
    const uint16_t *at;
    unsigned count;
} StageFlashPalettes;
StageFlashPalettes stage_effect_flash_palettes(void);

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
/* An attribute of the buffer's page 0 to 2 set (stage 10's kind $35 sets page 1's first $40; stage 11's kind $39 copies into page 0 from $10). */
void stage_terrain_attribute_set(uint8_t page, uint8_t index, uint8_t value);
bool stage_raster_has_second_setup(uint8_t effect);                                 /* the raster effect's camera has a second set-up */
uint8_t stage_character_offset(unsigned kind);                                      /* the second character's start moved by the first object's kind less 5 */
uint8_t stage_forced_walk_pad(unsigned side);                                       /* the forced pad of a forced walk by the side the player faces */
uint8_t stage_start_frame(unsigned character);                                      /* the player's frame at a start */

#endif
