/*
 * disc_tables.c: the tables the original's loaders read from the resident kernel's bytes, and the packaged sounds and
 * sectors they name. Each place is the one the routine named in its reader's comment reads it at.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/data.h"
#include "data/data_internal.h"

/* ---- the stage tables: StageLoad, src/rondo/system/stage_load.c:176. Two of each: the stages and the secret stages. ---- */
#define STAGE_SCENES 0x74B1u            /* StageScenes: 17 bytes */
#define STAGE_SCENES_SECRET 0x74C2u     /* 15 bytes */
#define STAGE_ADPCM 0x7230u             /* StageAdpcm: 17 */
#define STAGE_ADPCM_SECRET 0x7241u      /* 15 */
#define STAGE_TRACK 0x7115u             /* StageTrack: 17 */
#define STAGE_TRACK_SECRET 0x7126u      /* 15 */

static uint32_t stage_entry(unsigned stage, bool secret, uint32_t table, uint32_t table_secret)
{
    if (stage >= (secret ? SECRET_STAGES : STAGES)) {
        fprintf(stderr, "data: stage %u%s is not a stage\n", stage, secret ? " (secret)" : "");
        exit(1);
    }
    return (secret ? table_secret : table) + stage;
}

uint8_t stage_scene_base(unsigned stage, bool secret)
{
    return kernel8(stage_entry(stage, secret, STAGE_SCENES, STAGE_SCENES_SECRET));
}

uint8_t stage_adpcm_base(unsigned stage, bool secret)
{
    return kernel8(stage_entry(stage, secret, STAGE_ADPCM, STAGE_ADPCM_SECRET));
}

uint8_t stage_cd_track(unsigned stage, bool secret)
{
    return kernel8(stage_entry(stage, secret, STAGE_TRACK, STAGE_TRACK_SECRET));
}

/* ---- the scenes: LoadSceneScript and scene_ops, src/rondo/system/disc_load.c:982 and :1064 ---- */
#define SCENE_RECORDS 0x74D1u           /* SceneRecords: SCENES records of 5 bytes */
#define SCENE_RECORD_BYTES 5u           /* a 24-bit disc address, then the address of the scene's op list (16 bits) */
#define SCENE_MAX_STEPS 256u            /* a list that has not ended by then loops (the loader would too) */

enum { OP_MAP_BANKS = 0, OP_CALL_TWO = 0x80, OP_COPY_TILES = 0x81, OP_CALL_BY_SCENE = 0x82, OP_CALL_ONE = 0x83,
       OP_GOTO = 0xC0 };

unsigned scene_steps(unsigned scene, SceneStep *out, unsigned max)
{
    uint32_t record, first_sector, list;
    unsigned count = 0;

    if (scene >= SCENES) {
        fprintf(stderr, "data: scene %u is not a scene\n", scene);
        exit(1);
    }
    record = SCENE_RECORDS + scene * SCENE_RECORD_BYTES;
    first_sector = kernel24(record) - TRACK_START;
    list = kernel16(record + 3);
    for (unsigned visited = 0; visited < SCENE_MAX_STEPS; visited++) {
        uint8_t op = kernel8(list);
        SceneStep step = { SCENE_STEP_MAP_BANKS, 0, 0, "" };

        if (op == OP_GOTO) {
            list = kernel16(list + 1);
            continue;
        } else if (op == OP_MAP_BANKS) {
            step.kind = SCENE_STEP_MAP_BANKS;
            list += 4;
        } else if (op < 0x80) {
            uint8_t offset = kernel8(list + 1);

            step.kind = SCENE_STEP_READ;
            step.destination = op;
            step.sectors = kernel8(list + 2);
            snprintf(step.asset, sizeof step.asset, "data/s%05X_%02X.bin", (unsigned)(first_sector + offset),
                     (unsigned)step.sectors);
            list += 3;
        } else if (op == OP_CALL_TWO || op == OP_COPY_TILES || op == OP_CALL_BY_SCENE || op == OP_CALL_ONE) {
            step.kind = op == OP_CALL_TWO ? SCENE_STEP_CALL_TWO
                      : op == OP_COPY_TILES ? SCENE_STEP_COPY_TILES
                      : op == OP_CALL_BY_SCENE ? SCENE_STEP_CALL_BY_SCENE : SCENE_STEP_CALL_ONE;
            list += 1;
        } else {
            break;                      /* an op the loader does not know ends the scene */
        }
        if (count < max)
            out[count] = step;
        count++;
    }
    return count;
}

uint32_t scene_read(const SceneStep *step, void *out, uint32_t max)
{
    uint32_t n;

    if (step->kind != SCENE_STEP_READ)
        return 0;
    n = asset_load(step->asset, out, max);
    if (n == UINT32_MAX) {
        fprintf(stderr, "%s is not in the package: run tools/extract_assets.py again\n", step->asset);
        exit(1);
    }
    return n;
}

/* ---- ADPCM: AdpcmLoad src/rondo/system/disc_load.c:370, AdpcmPlayFromDisc :492, AdpcmLoadFixed :442 ---- */
#define ADPCM_RECORDS 0x7135u           /* AdpcmRecords: 4 bytes each: a 24-bit disc address, a sector count (one byte) */
#define ADPCM_RECORD_BYTES 4u
#define ADPCM_STREAM_RECORDS 0x720Du    /* AdpcmStreamRecords: 5 bytes: a 24-bit address, a sector count (two bytes, low first) */
#define ADPCM_STREAM_RECORD_BYTES 5u

/* A record that names no sector on the disc's data track has no packaged file (the extractor skips it). */
static void adpcm_path(char *path, unsigned size, const char *kind, unsigned sound)
{
    snprintf(path, size, "adpcm/%s.%02x.adpcm", kind, sound);
}

static unsigned adpcm_sectors(const char *kind, unsigned sound, unsigned limit, uint32_t table, uint32_t record_bytes,
                              bool wide_count)
{
    char path[40];
    uint32_t record;

    if (sound >= limit)
        return 0;
    adpcm_path(path, sizeof path, kind, sound);
    if (!asset_exists(path))
        return 0;
    record = table + sound * record_bytes;
    return wide_count ? (unsigned)(kernel8(record + 3) | kernel8(record + 4) << 8) : kernel8(record + 3);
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
    return adpcm_sectors("adpcm", sound, ADPCM_SOUNDS, ADPCM_RECORDS, ADPCM_RECORD_BYTES, false);
}

uint32_t adpcm_sound_read(unsigned sound, void *out, uint32_t max)
{
    return adpcm_read("adpcm", sound, ADPCM_SOUNDS, out, max);
}

unsigned adpcm_stream_sectors(unsigned sound)
{
    return adpcm_sectors("adpcm_stream", sound, ADPCM_STREAMS, ADPCM_STREAM_RECORDS, ADPCM_STREAM_RECORD_BYTES, true);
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

/* ---- the save file's slots: SaveProgress, src/rondo/system/game_mode.c:758 ---- */
#define SAVE_SLOT_OFFSETS 0x53D4u       /* SaveSlotOffsets: one byte a slot, where the slot lies in the backup file */
#define SAVE_SLOT_COUNT 3u              /* the file menu keeps its per-slot bytes three at a time (MenuSlotMusic) */

uint8_t save_slot_offset(unsigned slot)
{
    if (slot >= SAVE_SLOT_COUNT) {
        fprintf(stderr, "data: save slot %u is not a slot\n", slot);
        exit(1);
    }
    return kernel8(SAVE_SLOT_OFFSETS + slot);
}

/* ---- the sine and the arctangent: math/trig.c ScaleBySine and AngleOfFirstQuadrant ---- */
#define SINE_TABLE 0x56CFu              /* SineTable: words, 8.8, by half-wave step; ScaleBySine doubles the angle for its index */
#define ATAN_TABLE 0x58E7u              /* AtanTable: 256 bytes, the angle by (Y << 4 | X) of four bits each */

uint16_t sine_word(unsigned step)
{
    return kernel16(SINE_TABLE + 2u * (step & 0x7Fu));
}

uint8_t arctangent_nibbles(uint8_t y_and_x)
{
    return kernel8(ATAN_TABLE + y_and_x);
}
