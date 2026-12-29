/*
 * raster.h: the frame's raster splits. The original ran a handler at each raster interrupt, which wrote the next band's
 * scroll and the next compare line; here the whole frame's bands are worked out at its start, one step at a time as the
 * handler's steps were, and sent in video_draw() with npce_line (FRAME.md section 4).
 */
#ifndef RONDO_RASTER_H
#define RONDO_RASTER_H

#include <stdbool.h>
#include <stdint.h>

/*
 * The picture line at which a handler's write shows, relative to N, the line the effects here name for an interrupt (compare less 64).
 * Evidence: the paltrace emulator core's vdc.cpp (mednafen PCE, instrumented copy, line numbers of that copy) raises the compare when
 * RCRCount == RCR - 0x40 (vdc.cpp:415), at the end of line N-1 (HDS(N-1)+276 dots); a line is drawn from the control CR_cache latched at
 * HDS_Start (vdc.cpp:471, used at 718..742: bit 7 background, bit 6 sprites), its Y offset latched at HPHASE_HDS_PART2 (vdc.cpp:676..688, the
 * Y+1 rule at 348..357) and X offset at PART3 (vdc.cpp:691); the palette (VCE, pce/vce.cpp case 4/5 writes) takes effect from the pixel being
 * drawn at the write. Events logged for every write of BXR/BYR/CR (VDC register 5, 7, 8) and every palette data write against the compare, in
 * VDC clocks (the .ev files of the fix5 work folder):
 *   - scroll X and Y written by a handler: first drawn on line N+1 (k=1) in every effect and frame sampled (titles, boot, stages 2, 4, 5, 6, 9, 10, 11);
 *   - sprite enable (CR bit 6) written by flatten_colours (effects 23, 14, 29: 660..666 clocks after the compare; effect 8's second step: 670):
 *     first drawn on line N+2 (k=2); effect 8's first step (sprites off, compare $DF, 110 clocks after it): N+1;
 *   - palette colours 1..15 of the flatten: written 431..620 clocks after the compare, i.e. during line N+1 (pixel 1 to 190): N+1.
 * Not measured (no trace reaches them): the sprite on/off of effects 11, 13, 19, 20, 21, 31 and any other; they take the least the core allows,
 * N+1 (a write cannot come earlier than the compare plus the interrupt entry, over 65 clocks, the time to the next line's start).
 */
#define RASTER_SCROLL_LAG 1u
#define RASTER_SPRITE_LAG 1u            /* unmeasured effects and effect 8's first step */
#define RASTER_FLATTEN_PALETTE_LAG 1u
#define RASTER_FLATTEN_CONTROL_LAG 2u

/* Works out the frame's bands for `effect` (0: none) whose first interrupt is at picture line `first_line`
   (the original's RasterLine gave the compare, the line plus 64; the lines here are picture lines). */
void split_plan_begin(uint8_t effect, uint8_t first_line);
/* Sends the bands: from each band's line on, its scroll (api.md 3.6). */
void split_plan_send(void);
/* What the plan and the first band give each line of a picture `height` lines high: the map's place at column 0 (map_x, map_y), and
   whether sprites show there. The rule is the console's, as split_plan_send's changes have it: line 0 shows the first band's row, a
   band from line n shows the row after its Y at n, and each line after that the next row. */
void split_plan_lines(int height, int map_x[], int map_y[], bool sprites_shown[]);

/* For the raster effects of the later stages (each in its owner's file, called from split_plan_begin): band `band` of the game's scroll holds
   from picture line `line` on; the working band (band 8) takes band `x_from_band`'s X
   and the given Y pixel; and the background layer switched off from `line`. */
void split_band_from(uint32_t line, unsigned band);
void split_work_band(unsigned x_from_band, uint16_t y);
/* The sprites off or on from `line` (the VDC control's bit 6, which the handlers cleared and set), a palette entry changed (field
   NPCE_LINE_PALETTE + entry), or any other change by line: api.md 3.6. */
void split_sprites_off_from(uint32_t line);
void split_sprites_on_from(uint32_t line);
void split_line_event(uint32_t line, int field, int32_t value);

#endif
