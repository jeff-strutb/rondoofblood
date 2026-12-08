/*
 * tally_data.h: the tally's table the game holds (tally_tables.h): the schema of gen/tally_data.c, which tools/tablegen writes from the
 * disc (gen_tally.c says where each was read). The board's cells are indexed by the reader modulo TALLY_CELLS, so the length is
 * TALLY_CELLS; the glyphs by the glyph number in six bits.
 */
#ifndef RONDO_TALLY_DATA_H
#define RONDO_TALLY_DATA_H

#include <stdint.h>

#include "data/data.h"
#include "data/tally_tables.h"

#define TALLY_STAGES 17u                /* data.h STAGES */
#define TALLY_SECRET_STAGES 15u         /* data.h SECRET_STAGES */
#define TALLY_GLYPHS 64u

typedef struct TallyGlyphs {
    uint8_t cells[TALLY_GLYPHS][8];             /* a cell's glyph: a byte a row */
    uint16_t digits[TALLY_GLYPHS][16];          /* one of the first ten cells' glyphs: a word a row */
} TallyGlyphs;

typedef struct TallyData {
    uint8_t cell_starts[TALLY_CELLS];           /* a glyph number in the low six bits, 0 an empty cell */
} TallyData;

extern const TallyData tally_data;
/* By the stage's key, the main stages (17) and the secret stages (15): the stage StageLoad loaded has the tally (its overlay is the
   long build). */
typedef struct TallyStage {
    StageId stage;
    bool present;
} TallyStage;
extern const TallyStage tally_stages[TALLY_STAGES + TALLY_SECRET_STAGES];
/* The glyph pictures each scene that writes them leaves; NULL for one that does not (data/tally_tables.c). */
extern const TallyGlyphs *const tally_glyphs_by_scene[SCENES];

#endif
