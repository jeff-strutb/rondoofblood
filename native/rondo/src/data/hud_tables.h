/*
 * hud_tables.h: the stage's HUD tables as typed readers (docs/rondo/native/PLAN.md section 3, "Disc loads").
 *
 * The first stage's overlay carries the tables the stage's frame reads (the wave's scripts, the frame the character
 * shows, the opening sequence's scripts and lists) and, in the stage's second bank, the rows of tile values the number
 * blends draw with. The stage's scenes put them in the game's banks (system/scene.h); each reader gives one by what it
 * holds, and the places they lie at in the overlay are written only in hud_tables.c. Written for the first stage's
 * overlay (the record's 024E copy); the other stage overlays carry the same code with other table addresses.
 *
 * Read only while a stage is loaded. Each reader returns 0 for a place outside the stage's banks.
 */
#ifndef RONDO_HUD_TABLES_H
#define RONDO_HUD_TABLES_H

#include <stdint.h>

/* Where the tables are: the stage's overlay bytes from the first address of the window the original mapped it at (an
   8 KB bank), and the stage's second bank (the original's second of the two banks MapStageBanks maps). The game gives
   both before it reads a table; nothing here knows how it holds them. */
void hud_tables_bind(const uint8_t *overlay_window, const uint8_t *second_stage_bank);

#define WAVE_SCRIPTS 8                  /* the scripts the wave counter picks from, by its low three bits */
#define SEQUENCE_STEPS 13               /* the opening sequence's even counts, 0 to $18 */
#define TILE_ROW_ENTRIES 5              /* a row of tile values is five bytes */
#define TILE_ROW_STEPS 11               /* the tile steps the blends write at, 0 to 10 */

/* The script the wave's step `x` (< WAVE_SCRIPTS) starts (StageScriptByWave). */
uint8_t hud_wave_script(unsigned x);
/* The frame the stage's frame object shows for the stage's state `state` (zField93; StepStageFrame). */
uint8_t hud_frame_for_state(uint8_t state);
/* The opening sequence's count `step` (< SEQUENCE_STEPS): its two scripts, the frame, and the list (0 none; bit 7
   adds the sequence's flag to a base list). */
uint8_t hud_sequence_first_script(unsigned step);
uint8_t hud_sequence_second_script(unsigned step);
uint8_t hud_sequence_frame(unsigned step);
uint8_t hud_sequence_list(unsigned step);
/* Where in video memory the tile step `step` (< TILE_ROW_STEPS) writes: its word address (the table is by the step
   rounded down to even). */
uint16_t hud_tile_step_address(unsigned step);
/* Entry `entry` (< TILE_ROW_ENTRIES) of the stage's tile-value row `row` (a nibble: a digit). */
uint8_t hud_tile_row_value(unsigned row, unsigned entry);

/* The boss gauge's flash: the map word of cell `index` (< BOSS_FLASH_CELLS), and the mask pattern for the flash's step
   (its low three bits). */
#define BOSS_FLASH_CELLS 8
uint16_t hud_boss_flash_cell(unsigned index);
uint8_t hud_boss_flash_mask(unsigned step);

/* The walks of a cleared stage, by route (0 or 1): the scroll's X step (high byte: 1 right, $FF left), what the player's X
   gets each frame, and the player's X the walks stop at (`index` 0 to 7: [0 + route] the walk-out scroll's, [2 + route]
   the walk back's, [4 + route] the mark the player walks to, [6 + route] the walk-out's). */
uint8_t hud_walk_scroll_step(unsigned route);
uint8_t hud_walk_player_step(unsigned route);
uint8_t hud_walk_stop_x(unsigned index);

/* The player's frame at a start by character (`character` 0 or 1), and the stage's section record by the step through the
   stage (`step`; zField82 indexes it). */
uint8_t hud_start_frame(unsigned character);
uint8_t hud_section_order(unsigned step);

#endif
