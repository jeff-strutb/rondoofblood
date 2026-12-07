/*
 * raster_more.h: the raster effects past the first stage's (3 to 11, 13 to 17, 19, 20, 22 to 31), as plans (raster.h).
 */
#ifndef RONDO_RASTER_MORE_H
#define RONDO_RASTER_MORE_H

#include <stdbool.h>
#include <stdint.h>

/* Works out the plan of `effect` whose first interrupt is at picture line `first`; an effect that is not one of these stops the run. */
void plan_more_effects(uint8_t effect, uint32_t first);

#endif
