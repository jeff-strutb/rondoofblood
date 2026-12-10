/*
 * dev_terrain.h: the recorded runs' terrain check (system/dev_terrain.c), a development aid, not part of the game: off unless the
 * test mode runs (system/dev_trace.h) and RONDO_TRACE_TERRAIN names the original's terrain reads of the run (rondoplay trace
 * --terrain: every read its logic made, the point, the place of its 64 by 64 map ring it read and the attribute found).
 *
 * The game reads true terrain: the stage's own cells (object/terrain_grid.h). The original read its picture's map ring, which holds
 * only 64 by 64 cells: a point whose cell the camera had not drawn there read whatever cell the ring held at that place, 64 cells
 * (512 pixels) away. Where the two differ, the read is a WRAP when it is proven to be that: the original read the ring place of the
 * port's own cell, and its attribute is the port's own value at a cell 64 cells away. Only then, in the test mode, the original's
 * attribute is given in place of the port's, so that the run can be compared past it; every such read is logged
 * (docs/rondo/native/DEPARTURES.md, "The terrain ring"). Any other difference is logged as UNPROVEN and the port's value kept.
 */
#ifndef RONDO_DEV_TERRAIN_H
#define RONDO_DEV_TERRAIN_H

#include <stdint.h>

#ifdef RONDO_DEV
/* A read of the stage's terrain at the screen-relative point (x, y), whose cell in the world is at world pixel (wx, wy) and whose
   attribute the port found to be `attribute`: the attribute the game goes on with. */
uint8_t dev_terrain_read(uint16_t x, uint16_t y, int wx, int wy, uint8_t attribute);
#else
static inline uint8_t dev_terrain_read(uint16_t x, uint16_t y, int wx, int wy, uint8_t attribute)
{
    (void)x; (void)y; (void)wx; (void)wy;
    return attribute;
}
#endif

#endif
