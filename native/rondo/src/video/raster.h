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
void split_plan_begin(uint8_t effect, uint8_t first_line);
/* Sends the bands: from each band's line on, its scroll (api.md 3.6). */
void split_plan_send(void);

/* For the raster effects of the later stages (each in its owner's file, called from split_plan_begin): band `band` of the game's scroll holds
   from picture line `line` on; the picture line of a compare value (compare less 64); the working band (band 8) takes band `x_from_band`'s X
   and the given Y (low, high); and the background layer switched off from `line`. */
void split_band_from(uint32_t line, unsigned band);
uint32_t split_line_of_compare(unsigned compare);
void split_work_band(unsigned x_from_band, uint8_t y_lo, uint8_t y_hi);
void split_layer_off_from(uint32_t line);
/* The sprites off or on from `line` (the VDC control's bit 6, which the handlers cleared and set), a palette entry changed (field
   NPCE_LINE_PALETTE + entry), or any other change by line: api.md 3.6. */
void split_sprites_off_from(uint32_t line);
void split_sprites_on_from(uint32_t line);
void split_line_event(uint32_t line, int field, int32_t value);

#endif
