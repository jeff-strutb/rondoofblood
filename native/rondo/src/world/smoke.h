/*
 * smoke.h: the smoke of the burning town, high over the field and the street, where a wide picture shows the sky past the ends of the
 * upper street; and the smoke and the flames between the field and the town. The original has no more of that sky than its one red and the
 * sparks in it.
 */
#ifndef RONDO_SMOKE_H
#define RONDO_SMOKE_H

#include <stdint.h>

#define SMOKE_WIDTH 224
#define SMOKE_HEIGHT 224

/* The sky past the street's left end, and past its right: a background colour for each dot, row by row, 0 where the sky is clear. */
const uint16_t *smoke_left(void);
const uint16_t *smoke_right(void);

/* Where the field ends and the town begins the town's first house burns: its flames stand on what is left of its walls, and its smoke before
   the place where the one's sky goes over into the other's. */
#define JOIN_WIDTH 96
#define JOIN_SMOKE_HEIGHT 176
#define JOIN_FLAMES_HEIGHT 84           /* down to the roofs of the houses after it */

/* The broken top of the burning house, which goes down to those roofs: the first line of its wall in the town's level, for each two dots. */
#define HOUSE_CREST_X (-64)
#define HOUSE_CREST_DOTS 2
#define HOUSE_CREST_COUNT 32
extern const int16_t house_crest[HOUSE_CREST_COUNT];

const uint16_t *join_smoke(void);
const uint16_t *join_flames(void);

#endif
