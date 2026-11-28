/* The file menu's glyph-writing object: src/rondo/menu/glyph_reveal.c. */
#ifndef RONDO_GLYPH_REVEAL_H
#define RONDO_GLYPH_REVEAL_H

#include <stdint.h>
#include "front_end.h"

void GlyphObjectByState(uint8_t object);
Exit GlyphRevealNext(uint8_t object);

#endif
