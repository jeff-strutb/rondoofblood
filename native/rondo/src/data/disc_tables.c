/*
 * disc_tables.c: the loaders' tables (data.h), over the tables as the game holds them (disc_data.h, written by tools/tablegen
 * gen_disc.c from the resident kernel), and the packaged sounds and sectors they name.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/data.h"
#include "data/data_internal.h"
#include "data/disc_data.h"

#define ADPCM_SECTOR_BYTES 2048u          /* a disc sector: the streams' lengths are counted in them */

/* ---- the stage tables: StageLoad. The stages and the secret stages, by their typed key. ---- */
static const DiscStage *stage_record(StageId stage)
{
    for (unsigned i = 0; i < STAGES + SECRET_STAGES; i++)
        if (stage_same_route(disc_data.stages[i].stage, stage))
            return &disc_data.stages[i];
    fprintf(stderr, "data: stage %u%s%s is not a stage\n", (unsigned)stage.level, stage.route_second ? " (second route)" : "", stage.secret ? " (secret)" : "");
    exit(1);
}

#define STAGE_SECOND_SCENE 2u           /* the stage's second scene is the table's number plus this, whatever the character */

uint8_t stage_scene(StageId stage, unsigned character)
{
    return (uint8_t)(stage_record(stage)->scene + character);
}

uint8_t stage_second_scene(StageId stage)
{
    return (uint8_t)(stage_record(stage)->scene + STAGE_SECOND_SCENE);
}

uint8_t stage_adpcm(StageId stage, unsigned character)
{
    return (uint8_t)(stage_record(stage)->adpcm + character);
}

#define DISC_NO_CD_TRACK 0xFFu          /* the tables' byte for a stage with no track of its own */

bool stage_cd_track(StageId stage, unsigned *entry)
{
    uint8_t track = stage_record(stage)->track;

    if (track == DISC_NO_CD_TRACK)
        return false;
    *entry = track;
    return true;
}

/* ---- ADPCM: AdpcmLoad, AdpcmPlayFromDisc, AdpcmLoadFixed ---- */
static void adpcm_path(char *path, unsigned size, const char *kind, unsigned sound)
{
    snprintf(path, size, "adpcm/%s.%02x.adpcm", kind, sound);
}

static uint32_t adpcm_read(const char *kind, unsigned sound, unsigned limit, void *out, uint32_t max)
{
    char path[40];
    uint32_t n;

    if (sound >= limit)
        return 0;
    adpcm_path(path, sizeof path, kind, sound);
    n = asset_load(path, out, max);
    return n == UINT32_MAX ? 0 : n;
}

uint32_t adpcm_sound_read(unsigned sound, void *out, uint32_t max)
{
    return adpcm_read("adpcm", sound, ADPCM_SOUNDS, out, max);
}

unsigned adpcm_stream_bytes(unsigned sound)
{
    if (sound >= ADPCM_STREAMS) {
        fprintf(stderr, "data: adpcm_stream_bytes: stream %u, the table has %u\n", sound, (unsigned)ADPCM_STREAMS);
        exit(1);
    }
    return disc_data.adpcm_stream_sectors[sound] * ADPCM_SECTOR_BYTES;
}

uint32_t adpcm_stream_read(unsigned sound, void *out, uint32_t max)
{
    if (sound >= ADPCM_STREAMS) {
        fprintf(stderr, "data: adpcm_stream_read: stream %u, the table has %u\n", sound, (unsigned)ADPCM_STREAMS);
        exit(1);
    }
    return adpcm_read("adpcm_stream", sound, ADPCM_STREAMS, out, max);
}

uint32_t adpcm_fixed_read(void *out, uint32_t max)
{
    uint32_t n = asset_load("data/adpcm_fixed.bin", out, max);

    if (n == UINT32_MAX) {
        fprintf(stderr, "data/adpcm_fixed.bin is not in the package: run tools/extract_assets.py again\n");
        exit(1);
    }
    return n;
}

/* ---- the sine and the arctangent: ScaleBySine and AngleOfFirstQuadrant ---- */
uint16_t sine_word(unsigned step)
{
    return disc_data.sine[data_index(step, 128u, __func__)];
}

uint8_t arctangent(unsigned y, unsigned x)
{
    return disc_data.arctangent[data_index(y, DISC_ATAN_SIDE, __func__)][data_index(x, DISC_ATAN_SIDE, __func__)];
}
