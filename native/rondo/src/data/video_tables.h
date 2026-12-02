/*
 * video_tables.h: the resident kernel's tables of the screen's timing, read from the disc's bytes
 * (WriteScreenTiming, src/rondo/system/video.c:273; FrameInterrupt's colour encoder control, interrupt.c:148).
 * Written from the routines that read them, as every reader in data/ is.
 */
#ifndef RONDO_VIDEO_TABLES_H
#define RONDO_VIDEO_TABLES_H

#include <stdint.h>

#define SCREEN_MODES 2          /* the timing tables hold a word for each of two modes */

/* The colour encoder's control byte for screen mode `mode` (< SCREEN_MODES); its bits 0 and 1 are the dot clock:
   0 the 256 clock, 1 the 341, 2 and 3 the 512. */
uint8_t screen_encoder_control(unsigned mode);
/* The video controller's horizontal sync register (HSR) and display register (HDR) words for the mode: HDR's low seven
   bits are the display's width in tiles less one. */
uint16_t screen_hsr(unsigned mode);
uint16_t screen_hdr(unsigned mode);

/* A byte of the resident kernel the raster effects read their tables from, by the address the original's code read it at. */
uint8_t band_effect_byte(unsigned address);

#endif
