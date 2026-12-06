/*
 * disc_tables.c: the loaders' tables (data.h), over the tables as the game holds them (disc_data.h, written by tools/tablegen
 * gen_disc.c from the resident kernel), and the packaged sounds and sectors they name.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/data.h"
#include "data/data_internal.h"
#include "data/disc_data.h"

/* ---- the stage tables: StageLoad. Two of each: the stages and the secret stages. ---- */
static void stage_check(unsigned stage, bool secret)
{
    if (stage >= (secret ? SECRET_STAGES : STAGES)) {
        fprintf(stderr, "data: stage %u%s is not a stage\n", stage, secret ? " (secret)" : "");
        exit(1);
    }
}

uint8_t stage_scene_base(unsigned stage, bool secret)
{
    stage_check(stage, secret);
    return secret ? disc_data.secret_stage_scenes[stage] : disc_data.stage_scenes[stage];
}

uint8_t stage_adpcm_base(unsigned stage, bool secret)
{
    stage_check(stage, secret);
    return secret ? disc_data.secret_stage_adpcm[stage] : disc_data.stage_adpcm[stage];
}

uint8_t stage_cd_track(unsigned stage, bool secret)
{
    stage_check(stage, secret);
    return secret ? disc_data.secret_stage_tracks[stage] : disc_data.stage_tracks[stage];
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

unsigned adpcm_sound_sectors(unsigned sound)
{
    return sound < ADPCM_SOUNDS ? disc_data.adpcm_sound_sectors[sound] : 0;
}

uint32_t adpcm_sound_read(unsigned sound, void *out, uint32_t max)
{
    return adpcm_read("adpcm", sound, ADPCM_SOUNDS, out, max);
}

unsigned adpcm_stream_sectors(unsigned sound)
{
    return sound < ADPCM_STREAMS ? disc_data.adpcm_stream_sectors[sound] : 0;
}

uint32_t adpcm_stream_read(unsigned sound, void *out, uint32_t max)
{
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

/* ---- the save file's slots: SaveProgress ---- */
uint8_t save_slot_offset(unsigned slot)
{
    if (slot >= DISC_SAVE_SLOTS) {
        fprintf(stderr, "data: save slot %u is not a slot\n", slot);
        exit(1);
    }
    return disc_data.save_slot_offsets[slot];
}

/* ---- the sine and the arctangent: ScaleBySine and AngleOfFirstQuadrant ---- */
uint16_t sine_word(unsigned step)
{
    return disc_data.sine[step & 0x7Fu];
}

uint8_t arctangent_nibbles(uint8_t y_and_x)
{
    return disc_data.arctangent[y_and_x];
}
