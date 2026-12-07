/*
 * player_probe_boxes.c: the terrain lookups of the thirteen stage overlays of the 05BF group: for an object, the map at the
 * four columns of one of the stage's probes. The same instructions as the stage terrain's lookups of the other group, with this
 * group's tile read (probe_tile_read); each overlay differs only in its table of probes, so one function takes the table.
 *
 * It reads, for the object, the four columns of a probe and reads the map at each point, leaving the answer, how far across and how
 * far down the tile each point lay in g.tile_hit, g.tile_depth_x and g.tile_depth_y; a column absent from the table reads as nothing.
 * The reference's second routine of each overlay (ProbeBoxesFlagged*, the lookup with a second look 8 pixels higher) has no caller
 * here: the object probes (src/object/probe.c) make both lookups over the stage's tile read.
 */
#include <stdint.h>

#include "object/object.h"
#include "player/player_terrain.h"
#include "system/state.h"

/* The object's position plus a column's offset, each a 16-bit wrap. */
static uint16_t object_x(const Object *o, const ProbeColumn *column)
{
    return (uint16_t)(object_px_x(o) + column->dx);
}

static uint16_t object_y(const Object *o, const ProbeColumn *column)
{
    return (uint16_t)(object_px_y(o) + column->dy);
}

/*
 * @routine 05C0:0BD ProbeBoxes05C0
 * @routine 0720:0BD ProbeBoxes0720
 * @routine 0880:0BD ProbeBoxes0880
 * @routine 09E0:0BD ProbeBoxes09E0
 * @routine 0B40:0BD ProbeBoxes0B40
 * @routine 0CA0:0BD ProbeBoxes0CA0
 * @routine 0E00:0BD ProbeBoxes0E00
 * @routine 0F60:0BD ProbeBoxes0F60
 * @routine 10C0:0BD ProbeBoxes10C0
 * @routine 12D0:0BD ProbeBoxes12D0
 * @routine 13F0:0BD ProbeBoxes13F0
 * @routine 16C0:0BD ProbeBoxes16C0
 * @routine 18D0:0BD ProbeBoxes18D0
 * WHAT IT DOES: TerrainLookup in the overlays of the 05BF group: reads the terrain at the four columns of probe `probe` of the
 * stage's table around object `object`: the attribute and how far into the tile for each; a column marked as absent reads as
 * nothing (all three 0). The overlays differ only in the table (the stage passes its own).
 * WAITS: no.
 */
void terrain_probe_boxes(const ProbeBox *probes, unsigned probe, unsigned object)
{
    const Object *o = &g.objects[object];
    const ProbeBox *box = &probes[probe];
    unsigned c;

    for (c = 0; c < PROBE_COLUMNS; c++) {
        const ProbeColumn *column = &box->column[c];
        TerrainPoint point = { 0, 0, 0 };

        if (column->present)
            point = probe_tile_read(object_x(o, column), object_y(o, column));
        g.tile_hit[c] = point.answer;
        g.tile_depth_x[c] = point.across;
        g.tile_depth_y[c] = (int8_t)point.down;
    }
}
