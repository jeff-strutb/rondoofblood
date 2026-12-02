/*
 * scene_after_tables.h: the tables of the two cutscene overlays after a stage (scenes $58 and $59, scenes $5A and $5B), as
 * typed readers (docs/rondo/native/PLAN.md section 3, "Disc loads").
 *
 * The overlay of the pair $58 and $59 is the third read of scene $59 (its last four sectors), that of $5A and $5B the third
 * read of scene $5B. A scene here is the first of its pair: AFTER_58 or AFTER_5A. Where each table lies is written only in
 * scene_after_tables.c; the scenes ask for what a table holds.
 */
#ifndef RONDO_SCENE_AFTER_TABLES_H
#define RONDO_SCENE_AFTER_TABLES_H

#include <stdint.h>

#define AFTER_58 0x58
#define AFTER_5A 0x5A

/* The overlay holds two spawn cycles in $58 (the objects that spawn six slots in turn); $5A has the first only. */
typedef enum AfterCycle { AFTER_CYCLE_FIRST, AFTER_CYCLE_SECOND } AfterCycle;

/* The script engine's length of a command, in bytes (the overlay's table of the nineteen commands). */
unsigned scene_after_command_length(unsigned scene, unsigned command);

/* The script the scene's begin starts. */
const uint8_t *scene_after_script(unsigned scene);
/* $58 only: where command 18 sends the script when the progress byte's low four bits are all set (the command it sets the
   script at is itself an 18, whose length the engine steps past). */
const uint8_t *scene_after_branch_script(void);

/* The frame list number `list` of the scene's table. */
const uint8_t *scene_after_frame_list(unsigned scene, unsigned list);
/* The speed a slide object takes for start argument `argument`: byte `part` of its four tables (0 X low, 1 X high, 2 Y low,
   3 Y high). */
uint8_t scene_after_slide_speed(unsigned scene, unsigned part, unsigned argument);

/* The screen shake's scroll value for step `index` (0 to 3): axis 0 the X high byte, 1 the Y high byte. */
uint8_t scene_after_shake(unsigned scene, unsigned axis, unsigned index);

/* A spawn cycle's tables. Slot `phase` (0 to 5) of the six it spawns in; step `step`'s wait (part 0) and the work_d its
   spawned object takes (part 1); the last step's wait is 0. */
uint8_t scene_after_cycle_slot(unsigned scene, AfterCycle cycle, unsigned phase);
uint8_t scene_after_cycle_step(unsigned scene, AfterCycle cycle, unsigned step, unsigned part);

/* The slot a sparkle takes for a random value (0 to 15). */
uint8_t scene_after_sparkle_slot(unsigned scene, unsigned index);

/* The 24-bit speed of the scrolling layer `layer` (1 to 4): byte `part` (0 fraction, 1 low, 2 high). */
uint8_t scene_after_layer_speed(unsigned scene, unsigned part, unsigned layer);

/* The text object's tables. Line number `line` (the object's work_d): its bytes (the place's X, the attribute whose bit 7
   marks a line drawn from patterns, then the line's codes). The video address of the line place `place` (the object's start
   argument), the sprite frame and sprite set it shows with. The 32 bytes of the blank glyph. */
const uint8_t *scene_after_text_line(unsigned scene, unsigned line);
uint16_t scene_after_text_place(unsigned scene, unsigned place);
uint8_t scene_after_text_frame(unsigned scene, unsigned place);
uint8_t scene_after_text_sprite_set(unsigned scene, unsigned place);
const uint8_t *scene_after_blank_glyph(unsigned scene);

/* $5A's quake and jitter: the scroll's Y for a random value (0 to 15). */
uint8_t scene_after_quake_step(unsigned index);

/* The patterns the scenes' data bank holds (the fourth read of the scene pair's second scene). */
#define AFTER_PATTERN_ROWS 5
#define AFTER_PATTERN_BYTES 0x80
/* Row `row` (0 to 4) of the patterns the load-patterns object copies, AFTER_PATTERN_BYTES bytes (words low byte first),
   and the video address they are copied to (one row after the other). */
const uint8_t *scene_after_pattern_row(unsigned row);
uint16_t scene_after_pattern_destination(void);
/* The pattern of the text object's code `code` (below $80): AFTER_PATTERN_BYTES bytes, or 0 where the code names none. */
const uint8_t *scene_after_text_pattern(unsigned code);

/* The game's bank mapped at $A000 in these scenes (bank number AFTER_PATTERN_BANK of system/scene.h data_bank), bound once at
   the scene's begin: the patterns the text and LoadPatterns copy lie in it. */
#define AFTER_PATTERN_BANK 0x0A
void scene_after_bind(const uint8_t *bank);

#endif
