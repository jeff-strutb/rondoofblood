/*
 * gen_tally.c: the stage tally's board table (src/data/tally_data.h), read with the extraction reader
 * (read/data/tally_tables.c tally_cell_start).
 *
 * Context (METHOD.md rule 1): the board's 62 cells are bytes of the stage overlay (relative bank 3, run at $8000: TallyBoard12CF's copy
 * loop reads $9613,X), so a stage's load holds them (tg_load_stage). Only the long build of the overlay (stages 12 and 16 and the secret
 * routes: bytes from $933F on lie $312 further, so the first build's $9613 is other data) has the tally: stage_frame.c runs
 * stage_sub_tally only when tally_present() holds, and tally_cell_start is called only from there (system/stage_tally.c tally_board).
 * It is read in stage 12's context (not secret) and the unit stops unless every other long-build stage the game loads (every stage
 * with scenes of its own, secret or not, whose tally_present holds) gives the same 62 bytes.
 *
 * Domain (rule 2): tally_board loops the cell below TALLY_CELLS (62); the reader takes it modulo TALLY_CELLS.
 *
 * Whether the tally is there (tally_present: the stage overlay is the long build) is a property of the stage StageLoad loaded: it
 * is read for every stage index, secret or not, after tg_load_stage of it, and the reader picks it by g.stage.
 *
 * The glyph pictures (tally_cell_glyph_byte, tally_digit_glyph_word) are bytes of relative banks $10 and $11 as MapStageBanks maps
 * them at $A000: the cells' 64 glyphs of 8 bytes at $BF54 (TallyCell12CF: (value - 1) & $3F, eight bytes), the first ten cells' 64
 * glyphs of 32 bytes at $C034 (16 high bytes then 16 low bytes). No stage scene writes them. Ten scenes do, each the whole region
 * (scene 5, which every StageLoad but ModeStageCleared's follows, the screens' and the clear scenes), and they hold different
 * pictures: the tally shows those of the last of them loaded, so they are decoded for each scene that writes them (alone, over two
 * fills: a scene that writes part of the region fails), and the game picks by the last such scene loaded (tally_scene_loaded).
 */
#include <string.h>

#include "data/data.h"
#include "data/data_internal.h"
#include "data/tally_tables.h"
#include "tablegen.h"

void loaded_fill(uint8_t value);        /* read/data/loaded.c */

#define PICTURE_FIRST 0xBF54u           /* the cells' glyphs */
#define DIGIT_FIRST 0xC034u             /* the digits' glyphs */
#define GLYPHS 64u
#define CELL_GLYPH_BYTES 8u
#define DIGIT_GLYPH_BYTES 32u
#define PICTURE_END (DIGIT_FIRST + GLYPHS * DIGIT_GLYPH_BYTES)
#define STAGE_BANK_FIRST 0x10u          /* relative banks $10 and $11 at $A000 and $C000 */
#define WINDOW_FIRST 0xA000u

#define STAGE 12u

static unsigned chosen_character;
static uint8_t chosen_fill;

static void load(unsigned character, uint8_t fill)
{
    chosen_character = character;
    chosen_fill = fill;
    tg_load_stage(STAGE, false, character, fill);
}

/* Every stage with scenes of its own (the menu's stages 1, 3, 13 and 15 and the secret 1, 11 and 13 load the menu's scenes) that has
   the tally must hold the same cells. */
static void check_other_stages(const uint8_t *cells)
{
    for (unsigned secret = 0; secret < 2; secret++)
        for (unsigned stage = 0; stage < (secret ? SECRET_STAGES : STAGES); stage++) {
            if (stage_scene_base(stage, secret != 0) == 0)
                continue;
            tg_load_stage(stage, secret != 0, chosen_character, chosen_fill);
            if (!tally_present())
                continue;
            for (unsigned i = 0; i < TALLY_CELLS; i++)
                if (tally_cell_start(i) != cells[i])
                    tg_fail("tally cell %u differs in stage %u%s", i, stage, secret ? " (secret)" : "");
        }
}

static uint8_t picture_byte(unsigned address)
{
    unsigned place = address - WINDOW_FIRST;

    return loaded_bank((uint8_t)(STAGE_BANK_FIRST + place / BANK_BYTES))[place % BANK_BYTES];
}

/* The scene's glyph pictures into `out` (PICTURE_FIRST to PICTURE_END): true when it writes them all, false when none; a part fails. */
static bool scene_pictures(unsigned scene, uint8_t *out)
{
    static uint8_t first[PICTURE_END - PICTURE_FIRST];
    unsigned same = 0;

    for (unsigned f = 0; f < 2; f++) {
        loaded_fill((uint8_t)((f ? 0xA5u : 0x00u) ^ chosen_fill));
        tg_load_scene(scene);
        for (unsigned a = PICTURE_FIRST; a < PICTURE_END; a++)
            if (f == 0)
                first[a - PICTURE_FIRST] = picture_byte(a);
            else
                same += first[a - PICTURE_FIRST] == picture_byte(a);
    }
    if (same == 0)
        return false;
    if (same != PICTURE_END - PICTURE_FIRST)
        tg_fail("scene %u writes part of the tally's glyph pictures", scene);
    memcpy(out, first, sizeof first);
    return true;
}

static void pictures(void)
{
    static uint8_t by_scene[SCENES][PICTURE_END - PICTURE_FIRST];
    int named[SCENES];                  /* the scene whose pictures a scene's are (the first with the same), -1 none */

    for (unsigned s = 0; s < SCENES; s++) {
        named[s] = -1;
        if (!scene_pictures(s, by_scene[s]))
            continue;
        for (unsigned t = 0; t < s && named[s] < 0; t++)
            if (named[t] == (int)t && memcmp(by_scene[s], by_scene[t], sizeof by_scene[s]) == 0)
                named[s] = (int)t;
        if (named[s] >= 0)
            continue;
        named[s] = (int)s;
        tg_print("\nstatic const TallyGlyphs tally_glyphs_%02X = {\n    .cells = {", s);
        for (unsigned g = 0; g < GLYPHS; g++) {
            tg_print("\n        {");
            for (unsigned k = 0; k < CELL_GLYPH_BYTES; k++)
                tg_print(" 0x%02X,", by_scene[s][PICTURE_FIRST - PICTURE_FIRST + g * CELL_GLYPH_BYTES + k]);
            tg_print(" },");
        }
        tg_print("\n    },\n    .digits = {");
        for (unsigned g = 0; g < GLYPHS; g++) {
            const uint8_t *d = &by_scene[s][DIGIT_FIRST - PICTURE_FIRST + g * DIGIT_GLYPH_BYTES];

            tg_print("\n        {");
            for (unsigned k = 0; k < DIGIT_GLYPH_BYTES / 2u; k++)       /* a word: the low byte 16 on, the high byte here */
                tg_print(" 0x%04X,", (unsigned)(d[16u + k] | d[k] << 8));
            tg_print(" },");
        }
        tg_print("\n    },\n};\n");
    }
    tg_print("\nconst TallyGlyphs *const tally_glyphs_by_scene[SCENES] = {\n");
    for (unsigned s = 0; s < SCENES; s++)
        if (named[s] >= 0)
            tg_print("    [0x%02X] = &tally_glyphs_%02X,\n", s, (unsigned)named[s]);
    tg_print("};\n");
}

static void emit(void)
{
    uint8_t cells[TALLY_CELLS];

    if (!tally_present())
        tg_fail("stage %u has no tally", STAGE);
    for (unsigned i = 0; i < TALLY_CELLS; i++)
        cells[i] = tally_cell_start(i);
    check_other_stages(cells);
    for (unsigned secret = 0; secret < 2; secret++) {
        tg_print("const uint8_t %s[%s] = {", secret ? "tally_present_secret_stages" : "tally_present_stages",
                 secret ? "TALLY_SECRET_STAGES" : "TALLY_STAGES");
        for (unsigned stage = 0; stage < (secret ? SECRET_STAGES : STAGES); stage++) {
            tg_load_stage(stage, secret != 0, chosen_character, chosen_fill);
            tg_print(" %u,", tally_present() ? 1u : 0u);
        }
        tg_print(" };\n");
    }
    pictures();
    tg_print("_Static_assert(TALLY_CELLS == %uu, \"cells\");\n", (unsigned)TALLY_CELLS);
    tg_print("\nconst TallyData tally_data = {\n    .cell_starts = {");
    for (unsigned i = 0; i < TALLY_CELLS; i++)
        tg_print("%s0x%02X,", i % 16 == 0 ? "\n        " : " ", cells[i]);
    tg_print("\n    },\n};\n");
}

TG_UNIT(tg_tally, "tally_data", "data/tally_data.h", load, emit, false);
