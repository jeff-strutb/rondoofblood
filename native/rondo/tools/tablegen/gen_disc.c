/*
 * gen_disc.c: the loaders' tables (src/data/disc_data.h), from the extraction reader read/data/disc_tables.c over the resident
 * kernel. No stage context: the kernel is resident.
 *
 * Domains: the stage tables by stage below STAGES or SECRET_STAGES (the old reader stopped past them); every sound below
 * ADPCM_SOUNDS and stream below STREAMS (0 for a record with no packaged sound, as the old reader gave); the sine's 128 words (step & $7F); the arctangent's 16 by 16 bytes (the vector's Y high nibble, X low).
 */
#include "data/data.h"
#include "tablegen.h"

#define STREAMS 7u                      /* src/data/data.h ADPCM_STREAMS: the stream records between 0x720D and StageAdpcm 0x7230 */

static void load(unsigned character, uint8_t fill)
{
    (void)character;
    (void)fill;
}

/* A stage's record: its typed key and its scene, ADPCM and track. */
static void stage_rows(unsigned count, bool secret)
{
    for (unsigned i = 0; i < count; i++) {
        tg_print("        { ");
        tg_stage_id(i, secret, false);
        tg_print(", 0x%02X, 0x%02X, 0x%02X },\n", stage_scene_base(i, secret), stage_adpcm_base(i, secret), stage_cd_track(i, secret));
    }
}

static void emit(void)
{
    tg_print("const DiscData disc_data = {\n    .stages = {\n");
    stage_rows(STAGES, false);
    stage_rows(SECRET_STAGES, true);
    tg_print("    },\n");
    tg_print("    .adpcm_stream_sectors = {");
    for (unsigned i = 0; i < STREAMS; i++)
        tg_print(" %u,", adpcm_stream_sectors(i));
    tg_print(" },\n    .sine = {");
    for (unsigned i = 0; i < 128u; i++)
        tg_print("%s0x%04X,", i % 12 == 0 ? "\n        " : " ", sine_word(i));
    tg_print("\n    },\n    .arctangent = {");
    for (unsigned y = 0; y < 16u; y++) {
        tg_print("\n        {");
        for (unsigned x = 0; x < 16u; x++)
            tg_print(" 0x%02X,", arctangent_nibbles((uint8_t)((y << 4) | x)));
        tg_print(" },");
    }
    tg_print("\n    },\n};\n");
}

TG_UNIT(tg_disc, "disc_data", "data/disc_data.h", load, emit, false);
