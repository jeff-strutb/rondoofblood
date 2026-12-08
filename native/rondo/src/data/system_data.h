/*
 * system_data.h: the tables of data/system_tables.c as the game holds them: the schema of gen/system_data.c, which tools/tablegen
 * writes from the disc (tools/tablegen/gen_system.c names the contexts and the domains). The resident kernel's table (the demo's
 * stages) is one array; the stage overlay's tables and the flash effect's are one set for each stage route the game runs (index
 * and secret flag, as StageLoad takes them from g.stage). An array's length is every index its reader can give.
 */
#ifndef RONDO_SYSTEM_DATA_H
#define RONDO_SYSTEM_DATA_H

#include <stdbool.h>
#include <stdint.h>

#include "data/stage_id.h"

#include "data/system_tables.h"
#include "data/video_tables.h"

#define SYSTEM_STAGES 24
#define SYSTEM_SPAWN_ROWS 8
#define SYSTEM_ENDING_STEPS 7               /* the ending's steps 0 to 6 (stage_ending.c LAST_STEP 6; step 7 ends before a read) */
#define SYSTEM_FADE_ROWS 4
#define SYSTEM_MASK_OFFSETS 8
#define SYSTEM_RASTER_EFFECTS 30            /* the second set-up flags: effects $00 to $1D, the bytes $88CE up to InitStage 024E:0EC at $88EC */
#define SYSTEM_CHARACTER_OFFSETS 4
#define SYSTEM_SECTIONS 256                 /* the section is a byte */
#define SYSTEM_SECTION_SCRIPTS 512          /* two a section: one for each character */
#define SYSTEM_FLASH_COLOURS 64             /* the flash's colour words: EffectFlashColours $8612 to the palettes list $8692, 128 bytes; read at the even byte offset (script << 5) + 2 * round, held by offset / 2 */

typedef struct SystemSpawnRow {
    uint8_t slot, frame, sprite_set, x_in_screen, y_in_screen;
} SystemSpawnRow;

typedef struct SystemStage {
    StageId stage;                      /* the route: the stage's level, route and secret flag */
    SystemSpawnRow spawn_rows[SYSTEM_SPAWN_ROWS];
    uint8_t ending_speeds[SYSTEM_ENDING_STEPS];
    uint8_t ending_timers[SYSTEM_ENDING_STEPS];
    StageEndingFade ending_fade[SYSTEM_FADE_ROWS];
    uint8_t mask_offsets[SYSTEM_MASK_OFFSETS];
    uint8_t flash_frames[2];                /* by the flash's kind's bit 0 */
    uint8_t flash_lists[2];
    uint8_t raster_second_setup[SYSTEM_RASTER_EFFECTS];     /* non-zero: the raster effect's camera has a second set-up */
    uint8_t character_offsets[SYSTEM_CHARACTER_OFFSETS];
    uint8_t forced_walk_pads[2];            /* by the side the player faces */
    uint8_t start_frames[2];                /* by the character */
    uint8_t section_lists[SYSTEM_SECTIONS];
    uint8_t section_scripts[SYSTEM_SECTION_SCRIPTS];    /* by twice the section plus the character */
    uint8_t section_orders[SYSTEM_SECTIONS];
    uint16_t flash_colours[SYSTEM_FLASH_COLOURS];       /* the word at each even byte offset of the flash's colours, by offset / 2 */
    const uint16_t *flash_palettes;         /* the colour addresses the flash writes over, to the list's end */
    unsigned flash_palette_count;
} SystemStage;

extern const StageId system_attract_stages[ATTRACT_STAGES];
extern const SystemStage system_stages[SYSTEM_STAGES];

#endif
