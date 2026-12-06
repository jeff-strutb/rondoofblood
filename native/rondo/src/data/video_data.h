/*
 * video_data.h: the resident kernel's screen timing and raster effect tables as the game holds them: the schema of
 * gen/video_data.c, which tools/tablegen writes (gen_video.c). Each table holds the entries its effect's code can index
 * (src/video/raster.c, raster_more.c): the bands, Y adds and lines by step (the steps from 1, entry 0 the byte the original's table
 * starts with), the word tables by word.
 */
#ifndef RONDO_VIDEO_DATA_H
#define RONDO_VIDEO_DATA_H

#include <stdint.h>

#include "data/video_tables.h"


typedef struct VideoData {
    ScreenSetup screens[SCREEN_MODES];
    RasterSteps effect6, effect7, effect8, effect12, effect13, effect16, effect17, effect30;
    uint8_t flicker_masks[2];           /* by the frame count's bit 0 */
    uint16_t water_wave[RASTER_WAVE_WORDS];
    uint16_t deep_wave[RASTER_WAVE_WORDS];
} VideoData;

extern const VideoData video_data;

#endif
