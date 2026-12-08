/*
 * menu_tables.c: the readers of the front end's overlay's tables (menu_tables.h), over the tables as the game holds them
 * (menu_data.h, written by tools/tablegen/gen_menu.c). Each indexes as the original's code did; an index the game cannot give (the
 * generator's reasons are in gen_menu.c) ends the run with a message. The font is not an overlay table: it is the package's own
 * file.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/data.h"
#include "data/data_internal.h"
#include "data/menu_data.h"
#include "data/menu_tables.h"

/* A reader's index outside its table, or a list the game does not reach: said, and the run ends. */
static void unreached(const char *what, unsigned index)
{
    fprintf(stderr, "rondo: the front end has no %s %u\n", what, index);
    exit(1);
}

unsigned menu_script_start(ScriptStart which)
{
    return menu_data.script_starts[which == SCRIPT_ATTRACT ? 0 : 1];
}

const CutsceneStep *menu_script_step(unsigned position)
{
    return &menu_data.script[position];
}

/* ObjectFrameListAt: the word at twice the list number in the table at $8EED; only the lists the scene's objects play are there. */
FrameList menu_frame_list(unsigned list)
{
    FrameList l = list < FRAME_LIST_COUNT ? menu_data.frame_lists[list] : 0;

    if (!l)
        unreached("frame list", list);
    return l;
}

DebrisPiece menu_debris(unsigned piece)
{
    if (piece >= DEBRIS_PIECES)
        unreached("debris piece", piece);
    return menu_data.debris[piece];
}

int16_t menu_slide_speed(unsigned axis, unsigned argument)
{
    if (axis >= 2u || argument >= MENU_SLIDE_ARGUMENTS)
        unreached("slide speed (axis, argument)", axis * 16u + argument);
    return menu_data.slide_speeds[axis][argument];
}

StageId menu_stage_select_stage(unsigned entry)
{
    if (entry >= STAGE_SELECT_ENTRIES)
        unreached("stage select entry", entry);
    return menu_data.stage_select_stages[entry];
}

const FileMenuText *menu_stage_select_text(unsigned entry)
{
    if (entry >= STAGE_SELECT_ENTRIES)
        unreached("stage select entry", entry);
    return &menu_data.stage_select_texts[entry];
}

uint8_t menu_stage_select_voice(unsigned character)
{
    if (character >= MENU_VOICES)
        unreached("stage select character", character);
    return menu_data.stage_select_voices[character];
}

/* ---- the palette effects' lists: indexed by the list number, as the original's tables were (a number with its top bit set picked
   from the overlay's table of negative numbers: both are in the one array) ---- */

const EffectPaletteList *menu_effect_list(uint8_t list)
{
    const EffectPaletteList *l = menu_data.effect_lists[list < MENU_LISTS ? list : (unreached("palette effect list", list), 0u)];

    if (!l)
        unreached("palette effect list", list);
    return l;
}

const EffectFadeList *menu_effect_fade_list(uint8_t list)
{
    const EffectFadeList *l = menu_data.fade_lists[list < MENU_LISTS ? list : (unreached("palette fade list", list), 0u)];

    if (!l)
        unreached("palette fade list", list);
    return l;
}

const EffectShadeList *menu_effect_shade_list(uint8_t list)
{
    const EffectShadeList *l = menu_data.shade_lists[list < MENU_LISTS ? list : (unreached("palette shade list", list), 0u)];

    if (!l)
        unreached("palette shade list", list);
    return l;
}

const EffectColour *menu_effect_colour(uint8_t list)
{
    const EffectColour *c = menu_data.colours[list < MENU_LISTS ? list : (unreached("palette colour", list), 0u)];

    if (!c)
        unreached("palette colour", list);
    return c;
}

/* The list of copies at the word of the table at $829F, indexed by the list number doubled in a byte: 128 words. */
const OverlayCopyList *menu_copy_list(uint8_t list)
{
    const OverlayCopyList *l = menu_data.copy_lists[data_index(list, 128u, __func__)];

    if (!l)
        unreached("list of copies", list);
    return l;
}

/*
 * @routine 00C5:142 VramListFromTableA
 * @routine 00C5:151 VramListFromIndex
 * WHAT IT DOES: A video-memory list by number; only the lists a channel runs are there.
 */
VramPieceList menu_vram_list(uint8_t number)
{
    VramPieceList l = menu_data.vram_lists[number < MENU_LISTS ? number : (unreached("video-memory list", number), 0u)];

    if (!l.busy)
        unreached("video-memory list", number);
    return l;
}

StageId menu_start_stage(unsigned progress, bool held_code)
{
    if (progress >= START_STAGE_ENTRIES)
        unreached("start stage for progress", progress);
    return menu_data.start_stages[held_code ? 1 : 0][progress];
}

/* ---- the glyph objects' tables ---- */

const MenuGlyphString *menu_glyph_string(uint8_t index)
{
    const MenuGlyphString *s = menu_data.glyph_strings[index < MENU_GLYPH_STRINGS ? index : (unreached("glyph string", index), 0u)];

    if (!s)
        unreached("glyph string", index);
    return s;
}

TileWord menu_glyph_place(unsigned argument)
{
    if (argument >= MENU_GLYPH_ARGUMENTS)
        unreached("glyph object start argument", argument);
    return menu_data.glyph_places[argument];
}

uint8_t menu_glyph_number(unsigned step)
{
    if (step >= MENU_GLYPH_STEPS)
        unreached("glyph step", step);
    return menu_data.glyph_numbers[step];
}

uint8_t menu_glyph_frame(unsigned argument)
{
    if (argument >= MENU_GLYPH_ARGUMENTS)
        unreached("glyph object start argument", argument);
    return menu_data.glyph_frames[argument];
}

uint8_t menu_glyph_sprite_set(unsigned argument)
{
    if (argument >= MENU_GLYPH_ARGUMENTS)
        unreached("glyph object start argument", argument);
    return menu_data.glyph_sprite_sets[argument];
}

/* ---- the font ---- */

static npce_font fonts[2];              /* the 12-dot font and the 16-dot font */
static bool font_loaded[2];

/* font/<dots>.bin: a count, the codes (rising), and for each code a glyph in the canvas's form, 16 rows of two
   bytes; npce_font keeps `dots` rows of each. */
static const npce_font *load_font(unsigned slot, unsigned dots, const char *path)
{
    uint8_t *file = malloc(64 * 1024);
    uint32_t size, glyphs, i;
    uint16_t *codes;
    uint32_t *index;
    uint8_t *bits;
    unsigned row_bytes = 2 * dots;

    if (font_loaded[slot])
        return &fonts[slot];
    if (file == 0)
        exit(1);
    size = asset_load(path, file, 64 * 1024);
    if (size == UINT32_MAX || size < 2) {
        fprintf(stderr, "%s: no font: run tools/extract_assets.py on your disc and System Card again\n", path);
        exit(1);
    }
    glyphs = file[0] | file[1] << 8;
    if (size != 2 + glyphs * 2 + glyphs * 32) {
        fprintf(stderr, "%s: the font is the wrong size: run tools/extract_assets.py again\n", path);
        exit(1);
    }
    codes = malloc(glyphs * sizeof *codes + 1);
    index = malloc(glyphs * sizeof *index + 1);
    bits = malloc(glyphs * row_bytes + 1);
    if (codes == 0 || index == 0 || bits == 0)
        exit(1);
    for (i = 0; i < glyphs; i++) {
        codes[i] = (uint16_t)(file[2 + 2 * i] | file[3 + 2 * i] << 8);
        index[i] = i;
        memcpy(bits + i * row_bytes, file + 2 + glyphs * 2 + i * 32, row_bytes);
    }
    fonts[slot] = (npce_font){ (uint8_t)dots, (uint8_t)dots, glyphs, bits, glyphs, codes, index };
    font_loaded[slot] = true;
    free(file);
    return &fonts[slot];
}

const npce_font *menu_font(unsigned dots)
{
    return dots == 12 ? load_font(0, 12, "font/12.bin") : load_font(1, 16, "font/16.bin");
}
