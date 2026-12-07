/*
 * tally_tables.c: the tally's tables (tally_tables.h), over the tables as the game holds them (tally_data.h, written by
 * tools/tablegen/gen_tally.c): the board's cells, whether the stage loaded has the tally, and the glyph pictures of the last scene
 * loaded that holds them.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/tally_data.h"
#include "data/tally_tables.h"
#include "system/dev_state.h"
#include "system/stage.h"
#include "system/state.h"
#include "data/data_internal.h"

static uint8_t glyph_scene;             /* the last scene loaded that holds the glyph pictures */
STATE_KEEP(glyph_scene);
static uint8_t glyph_loaded;            /* 1 once one has been loaded */
STATE_KEEP(glyph_loaded);

bool tally_present(void)
{
    unsigned stage = g.stage & STAGE_INDEX_MASK;
    unsigned secret = (g.stage & STAGE_SECRET_BIT) != 0;

    if (stage >= (secret ? SECRET_STAGES : STAGES)) {
        fprintf(stderr, "rondo: the tally is asked of stage %u%s, which is not a stage\n", stage, secret ? " (secret)" : "");
        exit(1);
    }
    return (secret ? tally_present_secret_stages[stage] : tally_present_stages[stage]) != 0;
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
    if (!glyph_loaded) {
        fprintf(stderr, "rondo: the tally's glyphs are read before any scene that holds them was loaded\n");
        exit(1);
    }
    return tally_glyphs_by_scene[glyph_scene];
}

uint8_t tally_cell_glyph_byte(unsigned glyph, unsigned row)
{
    if (row >= 8u) {
        fprintf(stderr, "rondo: a tally cell glyph has 8 rows, none at %u\n", row);
        exit(1);
    }
    return glyphs()->cells[data_index(glyph, TALLY_GLYPHS, __func__)][row];
}

uint16_t tally_digit_glyph_word(unsigned glyph, unsigned row)
{
    if (row >= 16u) {
        fprintf(stderr, "rondo: a tally digit glyph has 16 rows, none at %u\n", row);
        exit(1);
    }
    return glyphs()->digits[data_index(glyph, TALLY_GLYPHS, __func__)][row];
}
