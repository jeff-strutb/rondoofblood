/*
 * menu_tables.c: the readers of the front end's overlay's tables (menu_tables.h), over the tables as the game holds them
 * (menu_data.h, written by tools/tablegen/gen_menu.c). Each indexes as the original's code did; an index the game cannot give (the
 * generator's reasons are in gen_menu.c) is a fault (system/fault.h), and the reader gives the table's first entry, or for a list
 * the tables have none of, an empty list. The font is not an overlay table: it is the package's own file.
 */
#include <stdlib.h>
#include <string.h>

#include "data/data.h"
#include "data/data_internal.h"
#include "data/menu_data.h"
#include "data/menu_tables.h"
#include "system/fault.h"

/* The lists a reader gives for one the tables have none of: no entries, and a colour of 0 at colour 0. */
static const FrameListData no_list[1] = { { NULL, 0, NULL, 0 } };
static const EffectPaletteList no_effect_list = { 0 };
static const EffectFadeList no_fade_list = { 0 };
static const EffectShadeList no_shade_list = { 0 };
static const EffectColour no_colour = { 0 };
static const OverlayCopyList no_copy_list = { 0 };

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

    if (!l) {
        fault("menu_frame_list", "frame list", list, FRAME_LIST_COUNT);
        l = no_list;
    }
    return l;
}

DebrisPiece menu_debris(unsigned piece)
{
    piece = fault_index("menu_debris", "debris piece", piece, DEBRIS_PIECES);
    return menu_data.debris[piece];
}

int16_t menu_slide_speed(unsigned axis, unsigned argument)
{
    axis = fault_index("menu_slide_speed", "axis", axis, 2u);
    argument = fault_index("menu_slide_speed", "argument", argument, MENU_SLIDE_ARGUMENTS);
    return menu_data.slide_speeds[axis][argument];
}

StageId menu_stage_select_stage(unsigned entry)
{
    entry = fault_index("menu_stage_select_stage", "stage select entry", entry, STAGE_SELECT_ENTRIES);
    return menu_data.stage_select_stages[entry];
}

const FileMenuText *menu_stage_select_text(unsigned entry)
{
    entry = fault_index("menu_stage_select_text", "stage select entry", entry, STAGE_SELECT_ENTRIES);
    return &menu_data.stage_select_texts[entry];
}

uint8_t menu_stage_select_voice(unsigned character)
{
    character = fault_index("menu_stage_select_voice", "stage select character", character, MENU_VOICES);
    return menu_data.stage_select_voices[character];
}

/* ---- the palette effects' lists: indexed by the list number, as the original's tables were (a number with its top bit set picked
   from the overlay's table of negative numbers: both are in the one array) ---- */

const EffectPaletteList *menu_effect_list(uint8_t list)
{
    const EffectPaletteList *l = menu_data.effect_lists[fault_index("menu_effect_list", "palette effect list", list, MENU_LISTS)];

    if (!l) {
        fault("menu_effect_list", "palette effect list", list, MENU_LISTS);
        l = &no_effect_list;
    }
    return l;
}

const EffectFadeList *menu_effect_fade_list(uint8_t list)
{
    const EffectFadeList *l = menu_data.fade_lists[fault_index("menu_effect_fade_list", "palette fade list", list, MENU_LISTS)];

    if (!l) {
        fault("menu_effect_fade_list", "palette fade list", list, MENU_LISTS);
        l = &no_fade_list;
    }
    return l;
}

const EffectShadeList *menu_effect_shade_list(uint8_t list)
{
    const EffectShadeList *l = menu_data.shade_lists[fault_index("menu_effect_shade_list", "palette shade list", list, MENU_LISTS)];

    if (!l) {
        fault("menu_effect_shade_list", "palette shade list", list, MENU_LISTS);
        l = &no_shade_list;
    }
    return l;
}

const EffectColour *menu_effect_colour(uint8_t list)
{
    const EffectColour *c = menu_data.colours[fault_index("menu_effect_colour", "palette colour", list, MENU_LISTS)];

    if (!c) {
        fault("menu_effect_colour", "palette colour", list, MENU_LISTS);
        c = &no_colour;
    }
    return c;
}

/* The list of copies at the word of the table at $829F, indexed by the list number doubled in a byte: 128 words. */
const OverlayCopyList *menu_copy_list(uint8_t list)
{
    const OverlayCopyList *l = menu_data.copy_lists[data_index(list, 128u, __func__)];

    if (!l) {
        fault("menu_copy_list", "list of copies", list, 128u);
        l = &no_copy_list;
    }
    return l;
}

/*
 * @routine 00C5:142 VramListFromTableA
 * @routine 00C5:151 VramListFromIndex
 * WHAT IT DOES: A video-memory list by number; only the lists a channel runs are there.
 */
VramPieceList menu_vram_list(uint8_t number)
{
    VramPieceList l = menu_data.vram_lists[fault_index("menu_vram_list", "video-memory list", number, MENU_LISTS)];

    if (!l.busy) {
        fault("menu_vram_list", "video-memory list", number, MENU_LISTS);
        l.idle = 0;                     /* no pieces: vram_pieces_run puts nothing */
    }
    return l;
}

StageId menu_start_stage(unsigned progress, bool held_code)
{
    progress = fault_index("menu_start_stage", "start stage for progress", progress, START_STAGE_ENTRIES);
    return menu_data.start_stages[held_code ? 1 : 0][progress];
}

/* ---- the glyph objects' tables ---- */

const MenuGlyphString *menu_glyph_string(uint8_t index)
{
    const MenuGlyphString *s = menu_data.glyph_strings[fault_index("menu_glyph_string", "glyph string", index, MENU_GLYPH_STRINGS)];

    if (!s) {
        fault("menu_glyph_string", "glyph string", index, MENU_GLYPH_STRINGS);
        s = menu_data.glyph_strings[0];
    }
    return s;
}

TileWord menu_glyph_place(unsigned argument)
{
    argument = fault_index("menu_glyph_place", "glyph object start argument", argument, MENU_GLYPH_ARGUMENTS);
    return menu_data.glyph_places[argument];
}

uint8_t menu_glyph_number(unsigned step)
{
    step = fault_index("menu_glyph_number", "glyph step", step, MENU_GLYPH_STEPS);
    return menu_data.glyph_numbers[step];
}

uint8_t menu_glyph_frame(unsigned argument)
{
    argument = fault_index("menu_glyph_frame", "glyph object start argument", argument, MENU_GLYPH_ARGUMENTS);
    return menu_data.glyph_frames[argument];
}

uint8_t menu_glyph_sprite_set(unsigned argument)
{
    argument = fault_index("menu_glyph_sprite_set", "glyph object start argument", argument, MENU_GLYPH_ARGUMENTS);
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
        fault_fatal("load_font", "out of memory");
    size = asset_load(path, file, 64 * 1024);
    if (size == UINT32_MAX || size < 2)
        fault_fatal(path, "no font: run tools/extract_assets.py on your disc and System Card again");
    glyphs = file[0] | file[1] << 8;
    if (size != 2 + glyphs * 2 + glyphs * 32)
        fault_fatal(path, "the font is the wrong size: run tools/extract_assets.py again");
    codes = malloc(glyphs * sizeof *codes + 1);
    index = malloc(glyphs * sizeof *index + 1);
    bits = malloc(glyphs * row_bytes + 1);
    if (codes == 0 || index == 0 || bits == 0)
        fault_fatal("load_font", "out of memory");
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
