/*
 * banner.h: the message banner the stages' text objects type out a glyph at a time (stage 5's kind $33, stage 9's kind $4A), whose
 * clearing and glyph writing are the same code in both overlays (object/stage5_a.c).
 */
#ifndef RONDO_OBJECT_BANNER_H
#define RONDO_OBJECT_BANNER_H

#include <stdint.h>

#include "data/video_tables.h"

/* @routine 093B:001 ClearBannerArea093A
   @routine 0ECC:2A5 ClearBannerArea0ECC: $400 words of tiles cleared from tile $0C0. */
void banner_clear_area(void);
/* @routine 093B:022 WriteBannerGlyph093A
   @routine 0ECC:2C6 DrawGlyph0ECC: the font's glyph for the Shift-JIS pair `code`, its lines shifted
   three pixels, written at `place`, its shadow plane half a line on. */
void banner_write_glyph(uint16_t code, TileWord place);
/* Whether a banner's object is alive: from its clearing of the area until it goes (banner_end). The stage's camera block copy
   (system/layers.c) writes tiles $C0..$FF's words only then: they are the banner's glyph cells. */
unsigned banner_alive(void);
void banner_end(void);

#endif
