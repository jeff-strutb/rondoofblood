/*
 * disc_data.h: the loaders' tables as the game holds them (disc_tables.c): the schema of gen/disc_data.c, which tools/tablegen
 * writes (gen_disc.c) from the resident kernel's tables: each stage's scenes, ADPCM and CD track, each packaged
 * sound's sectors, the sine and the arctangent.
 */
#ifndef RONDO_DISC_DATA_H
#define RONDO_DISC_DATA_H

#include <stdint.h>

#include "data/data.h"

#define DISC_SINE_WORDS 128u            /* ScaleBySine's index: the step in seven bits */
#define DISC_ATAN_SIDE 16u              /* AngleOfFirstQuadrant's four-bit values */

typedef struct DiscData {
    uint8_t stage_scenes[STAGES], secret_stage_scenes[SECRET_STAGES];
    uint8_t stage_adpcm[STAGES], secret_stage_adpcm[SECRET_STAGES];
    uint8_t stage_tracks[STAGES], secret_stage_tracks[SECRET_STAGES];
    uint16_t adpcm_stream_sectors[ADPCM_STREAMS];
    uint16_t sine[DISC_SINE_WORDS];
    uint8_t arctangent[DISC_ATAN_SIDE][DISC_ATAN_SIDE];  /* [Y][X] */
} DiscData;

extern const DiscData disc_data;

#endif
