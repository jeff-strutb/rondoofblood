/*
 * tally_tables.c: the tally's tables (tally_tables.h), over the tables as the game holds them (tally_data.h, written by
 * tools/tablegen/gen_tally.c): the board's cells, whether the stage loaded has the tally, and the glyph pictures of the last scene
 * loaded that holds them.
 */
#include "data/tally_data.h"
#include "data/tally_tables.h"
#include "system/dev_state.h"
#include "system/stage.h"
#include "system/state.h"
#include "data/data_internal.h"
#include "system/fault.h"

static uint8_t glyph_scene;             /* the last scene loaded that holds the glyph pictures */
STATE_KEEP(glyph_scene);
static uint8_t glyph_loaded;            /* 1 once one has been loaded */
STATE_KEEP(glyph_loaded);

bool tally_present(void)
{
    for (unsigned i = 0; i < TALLY_STAGES + TALLY_SECRET_STAGES; i++)
        if (stage_same_route(tally_stages[i].stage, g.stage))
            return tally_stages[i].present;
    fault("tally_present", "level", g.stage.level, TALLY_STAGES + TALLY_SECRET_STAGES);
    return tally_stages[0].present;
}

uint8_t tally_cell_start(unsigned cell)
{
    return tally_data.cell_starts[data_index(cell, TALLY_CELLS, __func__)];
}

void tally_scene_loaded(uint8_t scene)
{
    if (scene < SCENES && tally_glyphs_by_scene[scene]) {
        glyph_scene = scene;
        glyph_loaded = 1;
    }
}

static const TallyGlyphs *glyphs(void)
{
    if (!glyph_loaded) {                /* read before any scene that holds them was loaded: the first scene's that does */
        fault("tally_glyphs", "glyphs loaded", glyph_loaded, 1u);
        for (unsigned scene = 0; scene < SCENES; scene++)
            if (tally_glyphs_by_scene[scene])
                return tally_glyphs_by_scene[scene];
    }
    return tally_glyphs_by_scene[glyph_scene];
}

uint8_t tally_cell_glyph_byte(unsigned glyph, unsigned row)
{
    row = fault_index("tally_cell_glyph_byte", "row", row, 8u);
    return glyphs()->cells[data_index(glyph, TALLY_GLYPHS, __func__)][row];
}

uint16_t tally_digit_glyph_word(unsigned glyph, unsigned row)
{
    row = fault_index("tally_digit_glyph_word", "row", row, 16u);
    return glyphs()->digits[data_index(glyph, TALLY_GLYPHS, __func__)][row];
}
