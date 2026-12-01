/*
 * raster.h: the frame's raster splits. The original ran a handler at each raster interrupt, which wrote the next band's
 * scroll and the next compare line; here the whole frame's bands are worked out at its start, one step at a time as the
 * handler's steps were, and sent in video_draw() with npce_line (FRAME.md section 4).
 */
#ifndef RONDO_RASTER_H
#define RONDO_RASTER_H

#include <stdint.h>

/* Works out the frame's bands for `effect` (0: none) whose first interrupt is at picture line `first_line`
   (the original's RasterLine: the compare is the line plus 64). */
void raster_plan_begin(uint8_t effect, uint8_t first_line);
/* Sends the bands: from each band's line on, its scroll (api.md 3.6). */
void raster_plan_send(void);

#endif
