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

#include "data/cutscene_tables.h"
#include "data/frame_list.h"
#include "data/video_tables.h"

#define AFTER_58 0x58
#define AFTER_5A 0x5A

/* The overlay holds two spawn cycles in $58 (the objects that spawn six slots in turn); $5A has the first only. */
typedef enum AfterCycle { AFTER_CYCLE_FIRST, AFTER_CYCLE_SECOND } AfterCycle;

/* The script the scene's begin starts: commands as the engine runs them (cutscene_tables.h), the last the end command. */
const CutsceneStep *scene_after_script(unsigned scene);
/* $58 only: where command 18 sends the script when the progress byte's low four bits are all set (the command it sets the
   script at is itself an 18, which the engine steps past). */
const CutsceneStep *scene_after_branch_script(void);

/* The frame list number `list` of the scene's table (its low seven bits): only the lists the scripts play. */
FrameList scene_after_frame_list(unsigned scene, unsigned list);
/* The speed (8.8, whole) a slide object takes along `axis` (0 X, 1 Y) for start argument `argument`. */
int16_t scene_after_slide_speed(unsigned scene, unsigned axis, unsigned argument);

/* The screen shake's scroll value for step `index` (0 to 3): axis 0 the X high byte, 1 the Y high byte. */
uint8_t scene_after_shake(unsigned scene, unsigned axis, unsigned index);

/* A spawn cycle's tables. Slot `phase` (0 to 5) of the six it spawns in; step `step`'s wait (part 0) and the byte D its
   spawned object takes (part 1); the last step's wait is 0. */
uint8_t scene_after_cycle_slot(unsigned scene, AfterCycle cycle, unsigned phase);
uint8_t scene_after_cycle_step(unsigned scene, AfterCycle cycle, unsigned step, unsigned part);

/* The slot a sparkle takes for a random value (0 to 15). */
uint8_t scene_after_sparkle_slot(unsigned scene, unsigned index);

/* The 24-bit speed (16.8) of the scrolling layer `layer` (1 to 4). */
uint32_t scene_after_layer_speed(unsigned scene, unsigned layer);

/* One line of the text object: the place's X, the attribute (whose bit 7 marks a line drawn from patterns: those are the lines that have `patterns`) and `count` codes:
   pattern codes in `patterns` for a line drawn from patterns, else font glyph codes (high byte first) in `glyphs`. The count
   is where the original's end condition ends the line (scene_after_text.c). */
typedef struct AfterTextLine {
    uint8_t x;
    uint8_t attribute;
    unsigned count;
    const uint8_t *patterns;
    const uint16_t *glyphs;
} AfterTextLine;

/* The patterns the scenes' data bank holds (the fourth read of the scene pair's second scene): AFTER_PATTERN_ROWS rows of
   AFTER_PATTERN_BYTES / 2 words, and the patterns of the text codes. */
#define AFTER_PATTERN_ROWS 5
#define AFTER_PATTERN_BYTES 0x80
typedef struct AfterPattern {
    uint16_t words[AFTER_PATTERN_BYTES / 2];
} AfterPattern;

/* The text object's tables. Line number `line` (the object's byte D, its low seven bits). The video address of the line place
   `place` (the object's start argument), the sprite frame and sprite set it shows with. The 32 bytes of the blank glyph. */
const AfterTextLine *scene_after_text_line(unsigned scene, unsigned line);
TileWord scene_after_text_place(unsigned scene, unsigned place);
uint8_t scene_after_text_frame(unsigned scene, unsigned place);
uint8_t scene_after_text_sprite_set(unsigned scene, unsigned place);
const uint8_t *scene_after_blank_glyph(unsigned scene);

/* $5A's quake and jitter: the scroll's Y for a random value (0 to 15). */
uint8_t scene_after_quake_step(unsigned index);

/* Row `row` (0 to 4) of the patterns the load-patterns object copies, and the tile word they are copied to (one row after the
   other). The patterns differ by pair: these two and the text pattern pick the pair by the scene the game holds (system/scene.c
   scene_number(): $59 or $5B once the cutscene runs). */
const AfterPattern *scene_after_pattern_row(unsigned row);
TileWord scene_after_pattern_destination(void);
/* The pattern of the text object's code `code` that a line holds: 0 where the code names none. */
const AfterPattern *scene_after_text_pattern(unsigned code);


#endif
