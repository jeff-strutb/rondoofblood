/*
 * glow.h: the firelight of a joined map. The original lights its burning sky by writing one flat colour of it over again, brighter and
 * darker by turns, several times a second. On a screen of 256 dots that is a flicker; over the whole of a wide picture it is a strobe.
 * Here the same colours go from one to the next without a step: the sky's own colour swells and sinks once in about four seconds, while
 * the sparks in it rise as they did, and the fires' colours flow. Only what is shown changes: the game's palette holds what it always did.
 */
#ifndef RONDO_GLOW_H
#define RONDO_GLOW_H

#include <stdint.h>

#include "data/stage_id.h"

typedef enum GlowKind {
    GLOW_NONE,                          /* shown as the original writes it */
    GLOW_FLOWS,                         /* each of the list's palettes goes over into the next */
    GLOW_SKY                            /* the colour that fills the list's palettes swells slowly; the others in it are its sparks */
} GlowKind;

/* How a palette list of the stage is shown, and how long each of its palettes stands. */
GlowKind glow_of_list(StageId stage, uint8_t list);
unsigned glow_hold(StageId stage, uint8_t list, unsigned hold);

/* A list of that kind is about to write `count` colours from `first` on, to stand for `frames`. */
void glow_written(GlowKind kind, unsigned first, unsigned count, const uint16_t *colours, unsigned frames);
/* A frame of the room's colours. */
void glow_frame(void);
/* The palette's entry `index`, which holds `colour`, as it shows now. */
uint32_t glow_colour(unsigned index, uint16_t colour);

void glow_place_parts(void);

#endif
