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
 *   effect blocks: the effect is g.raster_effect added to the table's address: the table's 29 entries (effects 0 to 28; the byte after
 *     them is code, the same in every route).
 *   block set: the map byte picks one of the route's sets: its numbers (64 bytes a set) lie in front of its bank bits (8 bytes a set),
 *     so a route holds (bitmaps place - numbers place) / 64 sets (route_set_count; 3 for the first stage, 24 for the second ...).
 *   block entries: the block is a byte and the bank bit is a bit of a block set (0 or 1): 2 banks of 256 blocks of 16 words.
 */
#include <string.h>

#include "data/camera_tables.h"
#include "data/data_internal.h"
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
#define SETS 256u                      /* the most a route is read for: the map byte */
#define BLOCKS 256u
#define BANKS 2u
#define EFFECTS 29u                     /* src/data/camera_data.h CAMERA_EFFECTS */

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

/* How many block sets the loaded route holds: the camera overlay (bank 7, run at $A000) has each set's 64 block numbers one after the
   other and then each set's 8 bank-bit bytes (SelectBlockTables), so the sets are the span from the numbers to the bank bits in
   64s. The two places are those the stage's SelectBlockTables names (its ADC immediates at its code, found as the extraction reader
   finds them: camera_tables.c camera_tables_select). */
#define CAMERA_BANK 7
#define BANK_BASE 0xA000u
#define CAMERA_BYTES 0x2000u
#define FIRST_OFFSET_TABLE 0xA780u
#define SELECT_CODE 0x080Fu
#define IMM_BITMAPS_LOW 14u
#define IMM_BITMAPS_HIGH 20u
#define IMM_NUMBERS_LOW 36u
#define IMM_NUMBERS_HIGH 42u
static const uint8_t offset_signature[] = { 0x40, 0xC0, 0x01, 0xFF };

static unsigned route_set_count(const Route *r)
{
    const uint8_t *bank = loaded_bank(CAMERA_BANK);
    unsigned offsets = 0, code, bitmaps, numbers;

    for (unsigned i = 0; i + sizeof offset_signature <= CAMERA_BYTES && offsets == 0; i++)
        if (memcmp(bank + i, offset_signature, sizeof offset_signature) == 0)
            offsets = BANK_BASE + i;
    if (offsets == 0)
        tg_fail("camera: stage %u%s has no scroll offset table", r->stage, r->secret ? " (secret)" : "");
    code = SELECT_CODE + (offsets - FIRST_OFFSET_TABLE);
    bitmaps = (unsigned)(bank[code + IMM_BITMAPS_LOW] | bank[code + IMM_BITMAPS_HIGH] << 8);
    numbers = (unsigned)(bank[code + IMM_NUMBERS_LOW] | bank[code + IMM_NUMBERS_HIGH] << 8);
    if (bitmaps <= numbers || (bitmaps - numbers) % 64u != 0 || (bitmaps - numbers) / 64u > SETS)
        tg_fail("camera: stage %u%s: numbers at %04X, bank bits at %04X are not whole sets apart", r->stage, r->secret ? " (secret)" : "",
                numbers, bitmaps);
    return (bitmaps - numbers) / 64u;
}

static unsigned set_counts[ROUTE_COUNT];

static void read_route(const Route *r, Read *out)
{
    tg_load_stage(r->stage, r->secret, the_character, the_fill);
    camera_tables_select();
    set_counts[r - routes] = route_set_count(r);
    for (unsigned i = 0; i < 2; i++)
        out->offsets[i] = camera_scroll_offset(i);
    for (unsigned e = 0; e < EFFECTS; e++)
        out->effect_blocks[e] = camera_effect_blocks(e);
    for (unsigned m = 0; m < set_counts[r - routes]; m++)
        out->sets[m] = camera_block_set((uint8_t)m);
    for (unsigned bit = 0; bit < BANKS; bit++)
        for (unsigned b = 0; b < BLOCKS; b++) {
            npce_map_entry entries[CAMERA_BLOCK_WORDS];

            camera_block_entries((uint8_t)b, bit, entries);
            for (unsigned w = 0; w < CAMERA_BLOCK_WORDS; w++)
                out->words[bit][b][w] = map_entry_word(entries[w]);
        }
}

/* The tile number of a map word is its low 12 bits (video_tables.c MAP_WORD_TILE_MASK) and the engine's tiles are 0 to 2047
   (video.h TILE_COUNT): bit 11 would name a tile the engine does not have. */
#define TILE_BIT_11 0x0800u

/* Bit 11 of a block's entries. The block graphics of the banks hold blocks no block set of the route names (the data in the
   cartridge is not all used). The only reader of a block's entries is layers.c copy_block, called with a block number from a set's
   `numbers` and the bank bit of the same position of the set's `bank_bits` (draw_block_column, draw_block_row: bank_bit(set, i),
   set.numbers[i]); camera_block_set stops for a set number past the route's count. So the blocks a route can ever copy are the
   (bank bit, number) pairs of its sets' 64 positions. The build fails if one of those blocks has an entry with bit 11. A block no
   set names is never read, and is written as zeros (all its entries, so no tile number past the engine's remains in the tables). */
static unsigned entries_with_bit_11, entries_in_named_blocks_with_bit_11, entries_total;

static void clear_unnamed_blocks(unsigned n)
{
    bool named[BANKS][BLOCKS] = { { false } };

    for (unsigned m = 0; m < set_counts[n]; m++)
        for (unsigned i = 0; i < 64; i++)
            named[(reads[n].sets[m].bank_bits[i >> 3] >> (i & 7u)) & 1u][reads[n].sets[m].numbers[i]] = true;
    for (unsigned bit = 0; bit < BANKS; bit++)
        for (unsigned b = 0; b < BLOCKS; b++)
            for (unsigned w = 0; w < CAMERA_BLOCK_WORDS; w++) {
                uint32_t *word = &reads[n].words[bit][b][w];

                entries_total++;
                if (*word & TILE_BIT_11)
                    entries_with_bit_11++;
                if (named[bit][b]) {
                    if (*word & TILE_BIT_11) {
                        entries_in_named_blocks_with_bit_11++;
                        tg_fail("camera: stage %u%s: block %u of bank %u is named by a block set and its entry %u has tile bit 11 (%04X)",
                                routes[n].stage, routes[n].secret ? " (secret)" : "", b, bit, w, (unsigned)*word);
                    }
                } else {
                    *word = 0;
                }
            }
}


/* The route's block sets and block graphics' tiles as the terrain generator reads them (tablegen.h TgCamera): the same reads as the
   camera tables' own (read_route), in the context given. */
void tg_camera_route(unsigned stage, bool secret, unsigned character, uint8_t fill, TgCamera *out)
{
    unsigned n = 0;
    static Read one;
    unsigned saved_character = the_character;
    uint8_t saved_fill = the_fill;

    while (n < ROUTE_COUNT && !(routes[n].stage == stage && routes[n].secret == secret))
        n++;
    if (n == ROUTE_COUNT)
        tg_fail("tg_camera_route: no route for stage %u%s", stage, secret ? " (secret)" : "");
    the_character = character;
    the_fill = fill;
    read_route(&routes[n], &one);
    the_character = saved_character;
    the_fill = saved_fill;
    memset(out, 0, sizeof *out);
    out->set_count = set_counts[n];
    for (unsigned m = 0; m < set_counts[n]; m++) {
        memcpy(out->bank_bits[m], one.sets[m].bank_bits, sizeof out->bank_bits[m]);
        memcpy(out->numbers[m], one.sets[m].numbers, sizeof out->numbers[m]);
    }
    for (unsigned bit = 0; bit < BANKS; bit++)
        for (unsigned b = 0; b < BLOCKS; b++)
            for (unsigned w = 0; w < CAMERA_BLOCK_WORDS; w++)
                out->tile[bit][b][w] = (uint16_t)one.words[bit][b][w];
}

static void emit(void)
{
    entries_with_bit_11 = entries_in_named_blocks_with_bit_11 = entries_total = 0;
    for (unsigned n = 0; n < ROUTE_COUNT; n++)
        read_route(&routes[n], &reads[n]);
    for (unsigned n = 0; n < ROUTE_COUNT; n++)
        clear_unnamed_blocks(n);
    tg_print("/* %u of the %u entries of the routes' block graphics had tile bit 11; %u of them in a block a block set names. */\n\n",
             entries_with_bit_11, entries_total, entries_in_named_blocks_with_bit_11);
    for (unsigned n = 0; n < ROUTE_COUNT; n++) {
        set_owner[n] = n;
        for (unsigned k = 0; k < n; k++)
            if (set_counts[k] == set_counts[n] && memcmp(reads[k].sets, reads[n].sets, set_counts[n] * sizeof reads[n].sets[0]) == 0) {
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
            tg_print("static const CameraBlockSet sets_%u[%u] = {", n, set_counts[n]);
            for (unsigned m = 0; m < set_counts[n]; m++) {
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

        tg_print("    { ");
        tg_stage_id(r->stage, r->secret, false);
        tg_print(",\n        { 0x%04X, 0x%04X },\n",
                 reads[n].offsets[0].high << 8 | reads[n].offsets[0].low, reads[n].offsets[1].high << 8 | reads[n].offsets[1].low);
        tg_print("        {");
        for (unsigned e = 0; e < EFFECTS; e++)
            tg_print("%s0x%02X,", e % 16 == 0 ? "\n            " : " ", reads[n].effect_blocks[e]);
        tg_print("\n        },\n        sets_%u, %u,\n", set_owner[n], set_counts[n]);
        tg_print("        { &blocks_%u, &blocks_%u } },\n", bank_owner[n * BANKS], bank_owner[n * BANKS + 1]);
    }
    tg_print("};\n");
}

TG_UNIT(tg_camera, "camera_data", "data/camera_data.h", load, emit, false);
