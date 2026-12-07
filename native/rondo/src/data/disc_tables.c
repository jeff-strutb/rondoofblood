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

/* ---- the stage tables: StageLoad. Two of each: the stages and the secret stages. ---- */
static void stage_check(unsigned stage, bool secret)
{
    if (stage >= (secret ? SECRET_STAGES : STAGES)) {
        fprintf(stderr, "data: stage %u%s is not a stage\n", stage, secret ? " (secret)" : "");
        exit(1);
    }
}

#define STAGE_SECOND_SCENE 2u           /* the stage's second scene is the table's number plus this, whatever the character */

uint8_t stage_scene(unsigned stage, bool secret, unsigned character)
{
    stage_check(stage, secret);
    return (uint8_t)((secret ? disc_data.secret_stage_scenes[stage] : disc_data.stage_scenes[stage]) + character);
}

uint8_t stage_second_scene(unsigned stage, bool secret)
{
    stage_check(stage, secret);
    return (uint8_t)((secret ? disc_data.secret_stage_scenes[stage] : disc_data.stage_scenes[stage]) + STAGE_SECOND_SCENE);
}

uint8_t stage_adpcm(unsigned stage, bool secret, unsigned character)
{
    stage_check(stage, secret);
    return (uint8_t)((secret ? disc_data.secret_stage_adpcm[stage] : disc_data.stage_adpcm[stage]) + character);
}

#define DISC_NO_CD_TRACK 0xFFu          /* the tables' byte for a stage with no track of its own */

bool stage_cd_track(unsigned stage, bool secret, unsigned *entry)
{
    uint8_t track;

    stage_check(stage, secret);
    track = secret ? disc_data.secret_stage_tracks[stage] : disc_data.stage_tracks[stage];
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
