/*
 * gen_camera.c: the camera overlay's tables (src/data/camera_data.h) for every stage the game runs, read with the extraction
 * readers (read/data/camera_tables.c).
 *
 * Context: the tables lie in the camera overlay (bank 7), found by the old reader's own search (camera_tables_select) once the stage
 * is loaded, and the block graphics in banks $0B and $0C; all are written by the stage's own StageLoad (tg_load_stage of its index
 * and secret flag; no scene is loaded after it that the camera reads: the one scene loaded in a stage afterwards, the boss scene, is
 * followed by no frame). A table set is written for each route object/loop.c objects_stage_bind binds objects for: stages 0, 2, 4
 * to 12, 14 and 16, and the secret stages 2 to 10, 12 and 14. The game picks the one of the stage it holds (g.stage). The block
 * sets and the block graphics are the same for many routes: each distinct one is written once and the routes point at it.
 *
 * Domains:
 *   scroll offset: index is sign_of() of a step, or a constant 0 or 1 (system/layers.c callers, system/stage_camera_modes.c): 2.
 *   effect blocks: the effect is g.raster_effect, a byte, added to the table's address: 256 entries.
 *   block set: the map byte is a byte: 256 sets.
 *   block entries: the block is a byte and the bank bit is a bit of a block set (0 or 1): 2 banks of 256 blocks of 16 words.
 */
#include <string.h>

#include "data/camera_tables.h"
#include "data/video_tables.h"
#include "tablegen.h"

typedef struct Route {
    unsigned stage;
    bool secret;
} Route;

/* The stages objects_stage_bind binds objects for. */
static const Route routes[] = {
    { 0, false }, { 2, false }, { 4, false }, { 5, false }, { 6, false }, { 7, false }, { 8, false }, { 9, false },
    { 10, false }, { 11, false }, { 12, false }, { 14, false }, { 16, false },
    { 2, true }, { 3, true }, { 4, true }, { 5, true }, { 6, true }, { 7, true }, { 8, true }, { 9, true }, { 10, true },
    { 12, true }, { 14, true },
};
#define ROUTE_COUNT (sizeof routes / sizeof routes[0])
#define SETS 256u
#define BLOCKS 256u
#define BANKS 2u

static unsigned the_character;
static uint8_t the_fill;

static void load(unsigned character, uint8_t fill)
{
    the_character = character;
    the_fill = fill;
}

/* One route's tables, as the readers give them. */
typedef struct Read {
    CameraOffset offsets[2];
    uint8_t effect_blocks[256];
    CameraBlockSet sets[SETS];
    uint32_t words[BANKS][BLOCKS][CAMERA_BLOCK_WORDS];     /* a map word each: the tile in bits 0 to 11, the palette in 12 to 15 */
} Read;

static Read reads[ROUTE_COUNT];

/* The block sets and the banks of block graphics (route n's bank `bit` is number n * BANKS + bit) the routes share: the first that
   has each distinct one names it. */
static unsigned set_owner[ROUTE_COUNT], bank_owner[ROUTE_COUNT * BANKS];

static void read_route(const Route *r, Read *out)
{
    tg_load_stage(r->stage, r->secret, the_character, the_fill);
    camera_tables_select();
    for (unsigned i = 0; i < 2; i++)
        out->offsets[i] = camera_scroll_offset(i);
    for (unsigned e = 0; e < 256; e++)
        out->effect_blocks[e] = camera_effect_blocks(e);
    for (unsigned m = 0; m < SETS; m++)
        out->sets[m] = camera_block_set((uint8_t)m);
    for (unsigned bit = 0; bit < BANKS; bit++)
        for (unsigned b = 0; b < BLOCKS; b++) {
            npce_map_entry entries[CAMERA_BLOCK_WORDS];

            camera_block_entries((uint8_t)b, bit, entries);
            for (unsigned w = 0; w < CAMERA_BLOCK_WORDS; w++)
                out->words[bit][b][w] = map_entry_word(entries[w]);
        }
}

static void emit(void)
{
    for (unsigned n = 0; n < ROUTE_COUNT; n++)
        read_route(&routes[n], &reads[n]);
    for (unsigned n = 0; n < ROUTE_COUNT; n++) {
        set_owner[n] = n;
        for (unsigned k = 0; k < n; k++)
            if (memcmp(reads[k].sets, reads[n].sets, sizeof reads[n].sets) == 0) {
                set_owner[n] = set_owner[k];
                break;
            }
    }
    for (unsigned f = 0; f < ROUTE_COUNT * BANKS; f++) {
        bank_owner[f] = f;
        for (unsigned k = 0; k < f; k++)
            if (memcmp(reads[k / BANKS].words[k % BANKS], reads[f / BANKS].words[f % BANKS], sizeof reads[0].words[0]) == 0) {
                bank_owner[f] = bank_owner[k];
                break;
            }
    }
    for (unsigned n = 0; n < ROUTE_COUNT; n++) {
        if (set_owner[n] == n) {
            tg_print("static const CameraBlockSet sets_%u[CAMERA_SETS] = {", n);
            for (unsigned m = 0; m < SETS; m++) {
                tg_print("\n    { { ");
                for (unsigned i = 0; i < 8; i++)
                    tg_print("0x%02X, ", reads[n].sets[m].bank_bits[i]);
                tg_print("}, {");
                for (unsigned i = 0; i < 64; i++)
                    tg_print("%s0x%02X,", i % 16 == 0 ? "\n        " : " ", reads[n].sets[m].numbers[i]);
                tg_print("\n    } },");
            }
            tg_print("\n};\n");
        }
        for (unsigned bit = 0; bit < BANKS; bit++) {
            unsigned f = n * BANKS + bit;

            if (bank_owner[f] != f)
                continue;
            tg_print("static const CameraBlockBank blocks_%u = { {", f);
            for (unsigned b = 0; b < BLOCKS; b++) {
                tg_print("\n    {");
                for (unsigned w = 0; w < CAMERA_BLOCK_WORDS; w++)
                    tg_print("%s{ %u, %u },", w % 4 == 0 ? "\n        " : " ", reads[n].words[bit][b][w] & 0x0FFFu,
                             reads[n].words[bit][b][w] >> 12);
                tg_print("\n    },");
            }
            tg_print("\n} };\n");
        }
    }
    tg_print("\nconst CameraStage camera_stages[CAMERA_STAGES] = {\n");
    for (unsigned n = 0; n < ROUTE_COUNT; n++) {
        const Route *r = &routes[n];

        tg_print("    { %u, %s,\n        { { 0x%02X, 0x%02X }, { 0x%02X, 0x%02X } },\n", r->stage, r->secret ? "true" : "false",
                 reads[n].offsets[0].low, reads[n].offsets[0].high, reads[n].offsets[1].low, reads[n].offsets[1].high);
        tg_print("        {");
        for (unsigned e = 0; e < 256; e++)
            tg_print("%s0x%02X,", e % 16 == 0 ? "\n            " : " ", reads[n].effect_blocks[e]);
        tg_print("\n        },\n        sets_%u,\n", set_owner[n]);
        tg_print("        { &blocks_%u, &blocks_%u } },\n", bank_owner[n * BANKS], bank_owner[n * BANKS + 1]);
    }
    tg_print("};\n");
}

TG_UNIT(tg_camera, "camera_data", "data/camera_data.h", load, emit, false);
