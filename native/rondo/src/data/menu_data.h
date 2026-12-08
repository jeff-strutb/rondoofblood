/*
 * menu_data.h: the front end's overlay's tables as the game holds them: the schema of gen/menu_data.c, which tools/tablegen/
 * gen_menu.c writes from the disc. data/menu_tables.c reads them for the rest of the game (menu_tables.h says what each is).
 * An array's length is every index its reader can give, the reasons being in gen_menu.c.
 */
#ifndef RONDO_MENU_DATA_H
#define RONDO_MENU_DATA_H

#include <stdint.h>

#include "data/menu_tables.h"

#define MENU_VOICES 2                   /* the stage select's characters */
#define MENU_SLIDE_ARGUMENTS 2          /* the start arguments SlideForCount's table has: 0 up, 1 left */
#define MENU_LISTS 29                   /* a list number: the video-memory table's disc extent, $9809 to the first list at $9843 = 29 (effect 16, fade 10, shade 5, colour 7 entries, all inside) */
#define MENU_COPY_LISTS 128             /* a copy list's number doubled in a byte */
#define MENU_GLYPH_STRINGS 29           /* a glyph object's string number: the word table $A230 to the first string at $A26A = 29 */
#define MENU_GLYPH_ARGUMENTS 5          /* the start arguments the script gives the title's glyph objects: 0 to 4 */
#define MENU_GLYPH_STEPS 17             /* the most glyphs a reached string draws */

typedef struct MenuData {
    const CutsceneStep *script;                         /* the attract script, then the restart script */
    unsigned script_starts[2];                          /* the index each starts at, by ScriptStart */
    FrameList frame_lists[FRAME_LIST_COUNT];            /* only the lists the scene's objects play */
    DebrisPiece debris[DEBRIS_PIECES];
    int16_t slide_speeds[2][MENU_SLIDE_ARGUMENTS];      /* by axis, then start argument */
    StageId stage_select_stages[STAGE_SELECT_ENTRIES];
    FileMenuText stage_select_texts[STAGE_SELECT_ENTRIES];
    uint8_t stage_select_voices[MENU_VOICES];
    /* The palette effects' lists by list number, only those the front end starts (NULL for the others). */
    const EffectPaletteList *effect_lists[MENU_LISTS];  /* kind 1 */
    const EffectFadeList *fade_lists[MENU_LISTS];       /* kind 2 */
    const EffectShadeList *shade_lists[MENU_LISTS];     /* kind 3 */
    const EffectColour *colours[MENU_LISTS];            /* kind 4 */
    const OverlayCopyList *copy_lists[MENU_COPY_LISTS]; /* kind 3 channels', by the list number's low seven bits */
    VramPieceList vram_lists[MENU_LISTS];               /* by number; busy NULL for a list no channel runs */
    StageId start_stages[2][START_STAGE_ENTRIES];       /* by whether the held code is on, then progress */
    const MenuGlyphString *glyph_strings[MENU_GLYPH_STRINGS];
    TileWord glyph_places[MENU_GLYPH_ARGUMENTS];
    uint8_t glyph_numbers[MENU_GLYPH_STEPS];
    uint8_t glyph_frames[MENU_GLYPH_ARGUMENTS];
    uint8_t glyph_sprite_sets[MENU_GLYPH_ARGUMENTS];
} MenuData;

extern const MenuData menu_data;

#endif
