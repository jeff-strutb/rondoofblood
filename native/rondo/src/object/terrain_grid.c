/*
 * terrain_grid.c: the stage's terrain cells (terrain_grid.h).
 */
#include <stdlib.h>
#include <string.h>

#include "data/camera_tables.h"
#include "data/terrain_tables.h"
#include "object/terrain_grid.h"
#include "system/dev_state.h"
#include "system/fault.h"
#include "system/state.h"
#include "world/place.h"
#include "world/world.h"

#define RING 64u                        /* the picture's map ring: the columns and rows a ring place names */
#define PIXELS_PER_CELL 8
#define SCREEN_CENTRE 128               /* terrain_anchor_screen_of: the middle of a screen of the world */
#define CELLS_PER_SCREEN TERRAIN_SCREEN_CELLS
#define WORLD_SCREENS 16u               /* the world's screens across and down (the level position's screen is four bits) */

/* The section's box in cells of the world, the kinds of its cells (row by row) and the kinds' values. */
typedef struct Box {
    unsigned column, row, columns, rows;
} Box;
static Box box;
STATE_KEEP(box);
static uint8_t cell[TERRAIN_GRID_CELLS];
STATE_KEEP(cell);
static uint8_t value[TERRAIN_KINDS_MAX];
STATE_KEEP(value);
static uint8_t blank_kind;                /* the kind of the empty screen */
STATE_KEEP(blank_kind);
static unsigned record_now;               /* the record of the stage lists whose values are loaded */
STATE_KEEP(record_now);

void terrain_record_load(unsigned record)
{
    const TerrainRoute *route = terrain_route_of(g.stage);
    const TerrainRecord *r = terrain_record(route, record);

    memcpy(value, r->values, route->kinds);
    blank_kind = route->blank;
    record_now = record;
}

static void screen_fill(const TerrainRoute *route, unsigned row, unsigned column, uint8_t map)
{
    const TerrainSet *set = terrain_set(route, map);

    for (unsigned i = 0; i < TERRAIN_SET_BLOCKS; i++) {
        const TerrainBlock *block = &route->blocks[set->block[i]];
        unsigned first_column = column * CELLS_PER_SCREEN + (i % TERRAIN_BLOCKS_ACROSS) * TERRAIN_BLOCK_SIDE;
        unsigned first_row = row * CELLS_PER_SCREEN + (i / TERRAIN_BLOCKS_ACROSS) * TERRAIN_BLOCK_SIDE;

        for (unsigned w = 0; w < TERRAIN_BLOCK_CELLS; w++)
            cell[(first_row + w / TERRAIN_BLOCK_SIDE - box.row) * box.columns + (first_column + w % TERRAIN_BLOCK_SIDE - box.column)] = block->kind[w];
    }
}

/* A screen the section's layout stores with a map byte past the route's block sets. The stage's tables hold no set for it: the numbers
   table has the route's `set_count` sets of 64 bytes and the bank-bit table of 8 bytes a set follows at once (stage $0C: numbers at
   $AD75, bank bits at $AEF5, 6 sets; stage $88: $A9EC and $AB2C, 5 sets). The layouts store map byte 6 in sections 1 and 2 of stages
   $0C and $8C and map byte 5 in section 0 of stage $88. The stage's data gives such a screen no terrain, so it reads as the empty
   screen does (a screen the layout does not store); a draw of it is a fault (camera_block_set). */
static void screen_blank(const TerrainRoute *route, unsigned row, unsigned column)
{
    for (unsigned r = 0; r < CELLS_PER_SCREEN; r++)
        for (unsigned c = 0; c < CELLS_PER_SCREEN; c++)
            cell[(row * CELLS_PER_SCREEN + r - box.row) * box.columns + (column * CELLS_PER_SCREEN + c - box.column)] = route->blank;
}

void terrain_layout_load(unsigned section)
{
    const TerrainRoute *route = terrain_route_of(g.stage);
    const TerrainSection *s = terrain_section(route, section);
    unsigned rows = s->rows;

    if (rows * s->columns * CELLS_PER_SCREEN * CELLS_PER_SCREEN > TERRAIN_GRID_CELLS) {     /* the rows that fit the grid */
        fault("terrain_layout_load", "section cells", rows * s->columns * CELLS_PER_SCREEN * CELLS_PER_SCREEN, TERRAIN_GRID_CELLS);
        rows = TERRAIN_GRID_CELLS / (s->columns * CELLS_PER_SCREEN * CELLS_PER_SCREEN);
    }
    box.column = s->origin_column * CELLS_PER_SCREEN;
    box.row = s->origin_row * CELLS_PER_SCREEN;
    box.columns = s->columns * CELLS_PER_SCREEN;
    box.rows = rows * CELLS_PER_SCREEN;
    for (unsigned r = 0; r < rows; r++)
        for (unsigned c = 0; c < s->columns; c++) {
            uint8_t map = s->screens[r * s->columns + c];

            if (map >= route->set_count)
                screen_blank(route, s->origin_row + r, s->origin_column + c);
            else
                screen_fill(route, s->origin_row + r, s->origin_column + c, map);
        }
}

void terrain_rewrite_at(TerrainRewriter rewriter, unsigned first, const uint8_t *values, unsigned count)
{
    const TerrainRoute *route = terrain_route_of(g.stage);
    const TerrainRecord *r = terrain_record(route, record_now);

    if (route->rewriter != rewriter) {      /* another route's rewrite: nothing is written */
        fault("terrain_rewrite_at", "rewriter", (unsigned)rewriter, (unsigned)route->rewriter);
        return;
    }
    if (first + count > route->rewrite_slots) {     /* the slots the route has */
        fault("terrain_rewrite_at", "rewrite slots", first + count, route->rewrite_slots);
        count = first < route->rewrite_slots ? route->rewrite_slots - first : 0;
    }
    for (unsigned i = 0; i < r->slot_count; i++)
        if (r->slots[i].slot >= first && r->slots[i].slot < first + count)
            value[r->slots[i].kind] = values[r->slots[i].slot - first];
}

void terrain_rewrite(TerrainRewriter rewriter, const uint8_t *values, unsigned count)
{
    const TerrainRoute *route = terrain_route_of(g.stage);

    if (count != route->rewrite_slots)
        fault("terrain_rewrite", "rewrite slots", count, route->rewrite_slots);
    terrain_rewrite_at(rewriter, 0, values, count);
}

void terrain_screen_set(unsigned row, unsigned column, uint8_t map)
{
    const TerrainRoute *route = terrain_route_of(g.stage);

    /* a screen outside the world or the section's box: nothing is set */
    if (row >= WORLD_SCREENS) {
        fault("terrain_screen_set", "screen row", row, WORLD_SCREENS);
        return;
    }
    if (column >= WORLD_SCREENS) {
        fault("terrain_screen_set", "screen column", column, WORLD_SCREENS);
        return;
    }
    if (row * CELLS_PER_SCREEN < box.row || row * CELLS_PER_SCREEN >= box.row + box.rows) {
        fault("terrain_screen_set", "screen row outside the section's box", row,
              box.row / CELLS_PER_SCREEN + box.rows / CELLS_PER_SCREEN);
        return;
    }
    if (column * CELLS_PER_SCREEN < box.column || column * CELLS_PER_SCREEN >= box.column + box.columns) {
        fault("terrain_screen_set", "screen column outside the section's box", column,
              box.column / CELLS_PER_SCREEN + box.columns / CELLS_PER_SCREEN);
        return;
    }
    screen_fill(route, row, column, map);
}

/* The stage's place of a scroll's edge (terrain_grid.h terrain_world_x): the level position, moved a screen where the scroll's own screen
   has the other parity. */
static int world_edge(int level, uint32_t scroll)
{
    int edge = level;

    if ((((unsigned)(level >> 8) ^ scroll_screen(scroll)) & 1u) != 0)
        edge += ((unsigned)level % 0x100u) >= 0x80u ? -0x100 : 0x100;
    return edge;
}

int terrain_world_x(int rel)
{
    return world_edge(world_joined() ? world_level_x(scroll_level_x(0)) : scroll_level_x(0), g.scroll_x[0]) + rel;
}

int terrain_world_y(int rel)
{
    return world_edge(scroll_level_y(0), g.scroll_y[0]) + rel;
}

int terrain_cell_of(int pixel)
{
    return pixel >= 0 ? pixel / PIXELS_PER_CELL : -((-pixel + PIXELS_PER_CELL - 1) / PIXELS_PER_CELL);
}

/* The index of a cell of the world in the grid, or -1 outside the section's box. */
static int index_of(int column, int row)
{
    if (column < (int)box.column || column >= (int)(box.column + box.columns) || row < (int)box.row || row >= (int)(box.row + box.rows))
        return -1;
    return (row - (int)box.row) * (int)box.columns + (column - (int)box.column);
}

void terrain_world_cell(int column, int row, uint8_t kind)
{
    int at = index_of(column, row);

    if (at >= 0)
        cell[at] = kind;
}

/* The writer's own place in the world (terrain_anchor_*): where the thing it draws or changes stands, in world pixels. */
static int anchor_x, anchor_y;
static bool anchored;

void terrain_anchor_world(int x, int y)
{
    anchor_x = x;
    anchor_y = y;
    anchored = true;
}

void terrain_anchor_screen_of(unsigned row, unsigned column)
{
    terrain_anchor_world((int)(column * CELLS_PER_SCREEN * PIXELS_PER_CELL) + SCREEN_CENTRE, (int)(row * CELLS_PER_SCREEN * PIXELS_PER_CELL) + SCREEN_CENTRE);
}

void terrain_anchor_clear(void)
{
    anchored = false;
}

/* The cell a ring column or row (0 to 63) of a script's or list's place names, within the section's box (origin, span in cells): the ring
   place stands for every 64th cell of the axis, and the writer's place says which one. With the writer's place: the one of them nearest
   to it. Without it: the one the box holds, when the box holds only one (a section of two screens or less along the axis, or a place
   the rest of the box lacks); the box holding several is a fault, and the first of them. -1 where the box holds none (there is no
   terrain there). */
static int cell_in_box(unsigned ring, int origin, int span, int anchor_pixel, const char *axis)
{
    int first = origin + (int)((ring + RING - (unsigned)(((origin % (int)RING) + (int)RING) % (int)RING)) % RING);
    int best = -1, found = 0;

    for (int c = first; c < origin + span; c += (int)RING) {
        found++;
        if (best < 0 || (anchored && abs(terrain_cell_of(anchor_pixel) - c) < abs(terrain_cell_of(anchor_pixel) - best)))
            best = c;
    }
    if (found > 1 && !anchored)     /* the first of them */
        fault("cell_in_box", axis, ring, (unsigned)found);
    return best;
}

static MapPlace ring_after(MapPlace place, unsigned count)
{
    unsigned column = place.column + count;
    MapPlace p = { column % RING, place.row + column / RING };

    return p;
}

void terrain_cell(MapPlace place, uint8_t kind)
{
    int column = cell_in_box(place.column, (int)box.column, (int)box.columns, anchor_x, "ring column in a section of several candidates, no writer's place"),
        row = cell_in_box(place.row, (int)box.row, (int)box.rows, anchor_y, "ring row in a section of several candidates, no writer's place");

    if (column >= 0 && row >= 0)
        terrain_world_cell(column, row, kind);
}

uint8_t terrain_kind_near(MapPlace place)
{
    int column = cell_in_box(place.column, (int)box.column, (int)box.columns, anchor_x, "ring column in a section of several candidates, no writer's place"),
        row = cell_in_box(place.row, (int)box.row, (int)box.rows, anchor_y, "ring row in a section of several candidates, no writer's place");
    int at = (column >= 0 && row >= 0) ? index_of(column, row) : -1;

    return at >= 0 ? cell[at] : blank_kind;
}

void terrain_cells(MapPlace place, const uint8_t *kinds, unsigned count)
{
    for (unsigned i = 0; i < count; i++)
        terrain_cell(ring_after(place, i), kinds[i]);
}

uint8_t terrain_value_at(int x, int y)
{
    int at = index_of(terrain_cell_of(x), terrain_cell_of(y));

    return value[at >= 0 ? cell[at] : blank_kind];
}

/* What of this is a room's own (world/place.h). */
/* Where each kept room's terrain is, so that the ground of a room can be read in another's turn. */
static struct {
    Box box;
    const uint8_t *cell;
    uint8_t value[TERRAIN_KINDS_MAX];
    uint8_t blank;
} kept_ground[PLACE_COUNT];

uint8_t terrain_value_in_place(unsigned place, int x, int y)
{
    int column = terrain_cell_of(x), row = terrain_cell_of(y);
    const Box *b;

    place = fault_index("terrain_value_in_place", "place", place, PLACE_COUNT);
    b = &kept_ground[place].box;
    if (kept_ground[place].cell == NULL || column < (int)b->column || column >= (int)(b->column + b->columns) || row < (int)b->row
        || row >= (int)(b->row + b->rows))
        return kept_ground[place].value[kept_ground[place].blank];
    return kept_ground[place].value[kept_ground[place].cell[(row - (int)b->row) * (int)b->columns + column - (int)b->column]];
}

void terrain_place_parts(void)
{
    unsigned place;

    if (place_being_kept(&place)) {
        kept_ground[place].box = box;
        kept_ground[place].cell = place_next() + sizeof box;
        memcpy(kept_ground[place].value, value, sizeof value);
        kept_ground[place].blank = blank_kind;
    }
    place_part(&box, sizeof box);
    place_part(cell, (size_t)box.columns * box.rows);       /* the box is in place first, as it says how many there are */
    place_part(&value, sizeof value);
    place_part(&blank_kind, sizeof blank_kind);
    place_part(&record_now, sizeof record_now);
}
