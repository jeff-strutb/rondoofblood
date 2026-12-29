/*
 * horse.h: the horses at the start of stage 1, whole. The original draws them from the shoulder on, at the left edge of its screen; the
 * wide picture shows the place where the rest of them stands.
 */
#ifndef RONDO_HORSE_H
#define RONDO_HORSE_H

#include <stdint.h>

#define HORSE_X (-48)                   /* where its first dot stands in the field's level */
#define HORSE_Y 138
#define HORSE_WIDTH 41                  /* up to the original's own first dots of them */
#define HORSE_HEIGHT 64
#define HORSE_PALETTE 14                /* the original's sprite palette for them */

/* The dots, row by row, in that palette; 0 where nothing is. Made at the first call. */
const uint8_t *horse_dots(void);

#endif
