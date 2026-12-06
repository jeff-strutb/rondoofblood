/*
 * video_data.h: the resident kernel's screen timing and raster effect tables as the game holds them: the schema of
 * gen/video_data.c, which tools/tablegen writes (gen_video.c). Each table holds the entries its effect's code can index
 * (src/video/raster.c, raster_more.c): the steps (band, Y add, line) of each effect (from 1, entry 0 what the original's tables
 * start with), the word tables by word.
 */
#ifndef RONDO_VIDEO_DATA_H
#define RONDO_VIDEO_DATA_H

#include <stdint.h>

#include "data/video_tables.h"


/* An effect's table: entry 0 (what the original's table starts with, never read) and its steps 1 to n. */
#define RASTER_TABLE_6 6
#define RASTER_TABLE_8 3
#define RASTER_TABLE_12 4
#define RASTER_TABLE_13 5
#define RASTER_TABLE_16 5
#define RASTER_TABLE_30 4

typedef struct VideoData {
    ScreenSetup screens[SCREEN_MODES];
    RasterStep effect6[RASTER_TABLE_6], effect7[RASTER_TABLE_6], effect8[RASTER_TABLE_8], effect12[RASTER_TABLE_12];
    RasterStep effect13[RASTER_TABLE_13], effect16[RASTER_TABLE_16], effect17[RASTER_TABLE_16], effect30[RASTER_TABLE_30];
    uint8_t flicker_masks[2];           /* by the frame count's bit 0 */
    uint16_t water_wave[RASTER_WAVE_WORDS];
    uint16_t deep_wave[RASTER_WAVE_WORDS];
} VideoData;

extern const VideoData video_data;

#endif
