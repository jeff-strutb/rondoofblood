/*
 * terrain_grid.h: the stage's terrain, kept in the stage's own cells (its world: 16 screens across and down, 32 cells a screen), apart
 * from the picture and from the camera. A cell holds a terrain KIND (data/terrain_data.h): the class of tiles that behave alike on the
 * route; a table of the kinds' current values (the attributes) is kept beside it. The section's grid is built from the stage's data
 * alone when the section starts (terrain_layout_load): the layout of its screens, each screen's block set, each block's cells' kinds.
 * Nothing in it comes from what the camera has drawn or what the screen shows.
 *
 * The grid covers the section's box (the bounding box of the screens its layout stores, with its own origin); what lies outside it has
 * the value of the stage's empty screen (the original's map holds nothing else where no screen is stored).
 *
 * Collision reads the value by the world position (terrain_value_at). Every change of terrain is one of the named operations below.
 * A writer that names a place of the picture's 64 by 64 map ring (a MapPlace, as the game's data gives it) is given the cell the place
 * stands for at the camera (ring_cell_of, below); a writer that has a world position names the cell itself.
 */
#ifndef RONDO_TERRAIN_GRID_H
#define RONDO_TERRAIN_GRID_H

#include <stdint.h>

#include "data/terrain_data.h"
#include "data/video_places.h"

/* The values of the route's record `record` of the stage lists become the kinds' values (ExpandStageLists's rebuild of the attribute
   buffer): every rewrite made since is undone. The layout is kept. */
void terrain_record_load(unsigned record);
/* The section's grid built from its layout: its box, and the kinds of every screen's block set. */
void terrain_layout_load(unsigned section);

/* A rewriter of the route (data/terrain_data.h TerrainRewriter) sets the values of the kinds at its slots: values[0 .. count - 1]. The
   route must have that rewriter, with that many slots. It lasts until the next terrain_record_load. */
void terrain_rewrite(TerrainRewriter rewriter, const uint8_t *values, unsigned count);
/* The same for the slots first .. first + count - 1 only (a writer that stores some of the rewriter's bytes). */
void terrain_rewrite_at(TerrainRewriter rewriter, unsigned first, const uint8_t *values, unsigned count);

/* The screen at `row`, `column` of the world (0 to 15) takes the block set of map byte `map`: the layout the section's screen map changes
   (a write of g.screen_map). The screen must lie in the section's box. */
void terrain_screen_set(unsigned row, unsigned column, uint8_t map);

/* Cells written. The place of a script or list is a ring place (a MapPlace, as the game's data gives it: the original's map is the
   64 by 64 ring); the world cell it means is the one of the ring's 64 cells with the WRITER's own cell in the middle: the writer says
   where it stands in the world (terrain_anchor_world, in world pixels) before it writes, and nothing the camera has drawn is looked at.
   A ring write with no writer's place takes the one cell the section's box holds for that ring place; where the box holds several, it is a stop. A cell outside the section's box is not stored (there is no terrain there). */
void terrain_anchor_world(int x, int y);
/* The writer is a scene of one screen of the world (its row and column in screens): the middle of that screen. */
void terrain_anchor_screen_of(unsigned row, unsigned column);
void terrain_anchor_clear(void);
void terrain_cell(MapPlace place, uint8_t kind);
void terrain_cells(MapPlace place, const uint8_t *kinds, unsigned count);
void terrain_world_cell(int column, int row, uint8_t kind);
/* The kind held by the cell a ring place stands for (resolved as terrain_cell does, by the writer's place given in terrain_anchor_*): what
   a reader of the original's picture at that place asks of the cell's tile, answered by the cell the writers of the place have set. A
   place outside the section's box has the kind of the empty screen. */
uint8_t terrain_kind_near(MapPlace place);

/* The world position in pixels of a point `rel` pixels (signed, as the game's objects hold it) from the screen's left (_x) or top (_y) edge:
   the edge's place in the stage plus the point's. The original added the point to the scroll's own pixel and read the picture's ring at
   it; the stage's place of the edge is the level position (the level's screen and the scroll's pixel in it). The two agree in the ring
   (an even number of screens apart) except where the scroll's own pixel has crossed a screen edge that the level's screen did not count
   (a camera shake across the top of the level: pixel $FE in the scroll's screen $FF, the level's screen 0): then the scroll's screen
   has the other parity and the edge is the neighbouring screen, the one before it when the pixel in the screen is $80 or more, else
   the one after. */
int terrain_world_x(int rel);
int terrain_world_y(int rel);

/* The cell of a world position in pixels (rounding down). */
int terrain_cell_of(int pixel);
/* The value (attribute) at the world position (x, y) in pixels. */
uint8_t terrain_value_at(int x, int y);
/* The same of a room of a joined map that is kept (world/place.h). */
uint8_t terrain_value_in_place(unsigned place, int x, int y);

#endif
