/*
 * player_probe_boxes.c: the terrain lookups of the thirteen stage overlays of the 05BF group: for an object, the map at the
 * four columns of one of the stage's probes. The same instructions as the stage terrain's lookups of the other group, with this
 * group's tile read (probe_tile_read); each overlay differs only in its table of probes, so one function takes the table.
 *
 * The first reads, for the object, the four columns of a probe and reads the map at each point, leaving the answer, how far
 * across and how far down the tile each point lay in g.tile_hit, g.tile_depth_x and g.tile_depth_y; a column absent from the
 * table reads as nothing. The second runs the first, then looks again 8 pixels above each column whose answer has no bit 7 and
 * some of the bits $A1, and clears the answer's bits but $5E when that look finds bit 0.
 */
#include <stdint.h>

#include "object/object.h"
#include "player/player_terrain.h"
#include "system/state.h"

enum {
    SECOND_LOOK_WANTED = 0xA1,          /* the answer's bits that ask for a second look */
    SECOND_LOOK_SKIP = 0x80,            /* ... unless bit 7 is set */
    SECOND_LOOK_RAISE = 0xF8,           /* the second look's Y, 8 pixels up (see the note in the function) */
    SECOND_LOOK_SOLID = 0x01,           /* what that look must find */
    SECOND_LOOK_KEEPS = 0x5E            /* the answer's bits that stay when it does */
};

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
        g.tile_depth_y[c] = point.down;
    }
}

/*
 * @routine 05C0:11D ProbeBoxesFlagged05C0
 * @routine 0720:11D ProbeBoxesFlagged0720
 * @routine 0880:11D ProbeBoxesFlagged0880
 * @routine 09E0:11D ProbeBoxesFlagged09E0
 * @routine 0B40:11D ProbeBoxesFlagged0B40
 * @routine 0CA0:11D ProbeBoxesFlagged0CA0
 * @routine 0E00:11D ProbeBoxesFlagged0E00
 * @routine 0F60:11D ProbeBoxesFlagged0F60
 * @routine 10C0:11D ProbeBoxesFlagged10C0
 * @routine 12D0:11D ProbeBoxesFlagged12D0
 * @routine 13F0:11D ProbeBoxesFlagged13F0
 * @routine 16C0:11D ProbeBoxesFlagged16C0
 * @routine 18D0:11D ProbeBoxesFlagged18D0
 * WHAT IT DOES: TerrainLookupAlt in the overlays of the 05BF group: terrain_probe_boxes, then a second look at each column that
 * found floor (an answer with bit 5 or bit 0, and not bit 7): 8 pixels above its point; if that too is solid (bit 0), the answer
 * keeps only its bits $5E.
 * HOW: The second look's Y low byte is made as the original makes it: the point's Y low byte plus $F8, then that plus $FF and
 * the first add's carry, back into the low byte; the high byte is the point's, unchanged. That is the point's Y less 8 when the
 * first add carries (the low byte is 8 or more), and less 9 when it does not.
 * WAITS: no.
 */
void terrain_probe_boxes_flagged(const ProbeBox *probes, unsigned probe, unsigned object)
{
    const Object *o = &g.objects[object];
    const ProbeBox *box = &probes[probe];
    unsigned c;

    terrain_probe_boxes(probes, probe, object);
    for (c = 0; c < PROBE_COLUMNS; c++) {
        const ProbeColumn *column = &box->column[c];
        uint8_t wanted = (uint8_t)(g.tile_hit[c] & SECOND_LOOK_WANTED);
        uint16_t y;
        uint8_t low, look;
        TerrainPoint point;

        if ((wanted & SECOND_LOOK_SKIP) || wanted == 0)
            continue;
        y = object_y(o, column);
        /* the original's byte chain: low + $F8, then that + $FF + the first carry: for low >= 8 the carry is 1 and the result is low - 8;
           for low < 8 it is 0 and the result is low - 9 (mod 256). The screen number above the low byte stays the point's. */
        low = (uint8_t)y;
        look = (uint8_t)(low - 8 - (low < 8 ? 1 : 0));
        point = probe_tile_read(object_x(o, column), (uint16_t)(y - low + look));
        if (point.answer & SECOND_LOOK_SOLID)
            g.tile_hit[c] &= SECOND_LOOK_KEEPS;
    }
}
