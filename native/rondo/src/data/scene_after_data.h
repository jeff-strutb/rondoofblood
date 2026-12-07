/*
 * scene_after_data.h: the tables of the two cutscene overlays after a stage (scenes $58 and $59, scenes $5A and $5B) as the game
 * holds them: the schema of gen/scene_after_data.c, which tools/tablegen/gen_scene_after.c writes from the disc. data/
 * scene_after_tables.c reads them for the rest of the game (scene_after_tables.h says what each is). An array's length is every
 * index its reader can give, the reasons being in gen_scene_after.c.
 */
#ifndef RONDO_SCENE_AFTER_DATA_H
#define RONDO_SCENE_AFTER_DATA_H

#include <stdbool.h>
#include <stdint.h>

#include "data/cutscene_tables.h"
#include "data/frame_list.h"
#include "data/scene_after_tables.h"
#include "data/video_tables.h"

#define AFTER_SCENES 2                  /* $58 (with its pair $59), then $5A (with $5B) */
#define AFTER_SLIDE_ARGUMENTS 11        /* the start arguments the scripts give a slide (0 to 10) */
#define AFTER_CYCLES 2
#define AFTER_CYCLE_SLOTS 6
#define AFTER_TEXT_PLACES 6             /* a spawn cycle's phases */
#define AFTER_LAYERS 5                  /* the scrolling layers' numbers (1 to 4 are used) */
#define AFTER_LISTS 15                  /* the frame lists' word table: scene $58 $8722 to $8740 = 15 ($5A: $863D to $8659 = 14) */
#define AFTER_TEXT_LINES 80             /* the lines' word table: $89E2 to the first line at $8A82 in scene $58, $88F4 to $8994 in $5A (80 words each); the cycles' steps reach $00 to $49, the rest stay NULL and stop loudly */
#define AFTER_TEXT_CODES 32             /* the pattern codes: $80 bytes each from $B000 to the end of the pattern bank at $C000 = 32 */
#define AFTER_BLANK_GLYPH_BYTES 32
#define AFTER_QUAKE_STEPS 16

/* One step of a spawn cycle: the wait until the next step (0 ends the cycle) and the text line the step spawns. */
typedef struct AfterCycleStep {
    uint8_t wait;
    uint8_t line;
} AfterCycleStep;

typedef struct AfterCycleData {
    uint8_t slots[AFTER_CYCLE_SLOTS];   /* the object slot each phase spawns in */
    const AfterCycleStep *steps;        /* from step 0 to the first step after step 0 whose wait is 0 */
    unsigned count;
} AfterCycleData;

/* What a text code gives: `reached` for the codes the lines hold; `pattern` is 0 where the code names none. */
typedef struct AfterTextCode {
    bool reached;
    const AfterPattern *pattern;
} AfterTextCode;

typedef struct AfterSceneData {
    const CutsceneStep *script;
    const CutsceneStep *branch;         /* $58 only */
    FrameList lists[AFTER_LISTS];       /* by the low seven bits; only the lists the scripts play */
    int16_t slide_speeds[2][AFTER_SLIDE_ARGUMENTS];     /* X speed, Y speed (8.8), by start argument */
    uint8_t shake[2][4];
    AfterCycleData cycles[AFTER_CYCLES];                /* the cycles the script's kinds start; the others have no steps */
    uint8_t sparkle_slots[16];
    uint32_t layer_speeds[AFTER_LAYERS];                /* 16.8, by layer; only the layers the scene scrolls */
    const AfterTextLine *lines[AFTER_TEXT_LINES];       /* only the lines the cycles' steps give */
    TileWord text_places[AFTER_TEXT_PLACES];
    uint8_t text_frames[AFTER_TEXT_PLACES];
    uint8_t text_sprite_sets[AFTER_TEXT_PLACES];
    uint8_t blank_glyph[AFTER_BLANK_GLYPH_BYTES];
    AfterTextCode text_patterns[AFTER_TEXT_CODES];
    const AfterPattern *pattern_rows[AFTER_PATTERN_ROWS];
} AfterSceneData;

typedef struct AfterData {
    AfterSceneData scenes[AFTER_SCENES];
    uint8_t quake_5a[AFTER_QUAKE_STEPS];
    TileWord pattern_destination;
} AfterData;

extern const AfterData after_data;

#endif
