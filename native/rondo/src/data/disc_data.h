/*
 * disc_data.h: the loaders' tables as the game holds them (disc_tables.c): the schema of gen/disc_data.c, which tools/tablegen
 * writes (gen_disc.c) from the resident kernel's tables: each stage's scenes, ADPCM and CD track, each packaged
 * sound's sectors, the save slots' places, the sine and the arctangent.
 */
#ifndef RONDO_DISC_DATA_H
#define RONDO_DISC_DATA_H

#include <stdint.h>

#include "data/data.h"

#define DISC_SAVE_SLOTS 3u
#define DISC_SINE_WORDS 128u            /* ScaleBySine's index: the step in seven bits */
#define DISC_ATAN_BYTES 256u

typedef struct DiscData {
    uint8_t stage_scenes[STAGES], secret_stage_scenes[SECRET_STAGES];
    uint8_t stage_adpcm[STAGES], secret_stage_adpcm[SECRET_STAGES];
    uint8_t stage_tracks[STAGES], secret_stage_tracks[SECRET_STAGES];
    uint8_t adpcm_sound_sectors[ADPCM_SOUNDS];          /* 0: the record names no packaged sound */
    uint16_t adpcm_stream_sectors[ADPCM_STREAMS];
    uint8_t save_slot_offsets[DISC_SAVE_SLOTS];
    uint16_t sine[DISC_SINE_WORDS];
    uint8_t arctangent[DISC_ATAN_BYTES];
} DiscData;

extern const DiscData disc_data;

#endif
