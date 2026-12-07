/*
 * maria_objects_probe.c: Maria's objects' reads of the terrain around them (the stage's read of the map at a point, its
 * vector at $8006), and the stage's point steps her death runs (its vector at $8009).
 *
 * The probes' point is the object's place plus a signed offset across and down. Richter's twin is player_object_probe
 * (player_object_util.c), with the same quirk: a carry out of the low byte of the Y sum means "below the first screen", and the
 * read is nothing.
 */
#include <stddef.h>

#include "player/maria_e2.h"
#include "player/maria_objects_internal.h"
#include "video/picture_places.h"

enum {
    SOLID_BITS = 0x11,                                  /* the tile's bit 0 (solid) and bit 4 */
    SOLID_OR_LEDGE_BITS = 0x31,                         /* those and bit 5 */
    SLOPE_BIT = 0x80,
    SCREEN_ROWS = 0x100,                                /* the rows of the screen an object lies on */
    POINT_ROW_POINTS = 6, STAGE_STEP_DONE = 1
};

/*
 * @routine 01E2:451 MariaObjectProbe
 * WHAT IT DOES: Reads the terrain at a point offset from an object: `across` along X and `down` along Y (16-bit sums of the
 * object's place and the offsets). A carry out of the Y low byte (a point below the bottom of the first screen) reads as nothing:
 * the answer 0, and the depth the low byte of the sum. The Y high byte is the object's plus the offset's, without that carry.
 * WAITS: no.
 */
static uint8_t probe(unsigned slot, uint16_t across, uint16_t down, uint8_t *depth)
{
    Object *o = &g.objects[slot];
    unsigned low = (unsigned)object_px_y_in_screen(o) + (down & 0xFF);     /* her place in the screen plus the offset's low byte */
    uint16_t x = (uint16_t)(object_px_x(o) + across);
    TerrainPoint point;

    if (depth != NULL)
        *depth = (uint8_t)low;
    if (low >= SCREEN_ROWS)                             /* the point lies below the bottom of the screen the object is on */
        return 0;
    /* no carry out of the low byte (checked above), so the pixel's Y plus `down` as one 16-bit add is the original's low-byte add and
       the screen's add without that carry */
    point = stage_tile_read(x, (uint16_t)(object_px_y(o) + down));
    if (depth != NULL)
        *depth = point.down;
    return point.answer;
}

/*
 * @routine 01E2:480 MariaObjectProbeAt
 * WHAT IT DOES: Reads the terrain at a point offset from an object by `across` and `down`, each a signed byte (sign-extended to
 * the 16 bits of the point).
 * WAITS: no.
 */
uint8_t maria_object_probe_at(unsigned slot, int8_t across, int8_t down, uint8_t *depth)
{
    return probe(slot, (uint16_t)(int16_t)across, (uint16_t)(int16_t)down, depth);
}

/*
 * @routine 01E2:476 MariaObjectProbeAtBit1
 * WHAT IT DOES: MariaObjectProbeAt's answer, bit 1 only.
 * WAITS: no.
 */
uint8_t maria_object_probe_at_bit1(unsigned slot, int8_t across, int8_t down)
{
    return (uint8_t)(maria_object_probe_at(slot, across, down, NULL) & 0x02);
}

/*
 * @routine 01E2:47B MariaObjectProbeAtSolid
 * WHAT IT DOES: MariaObjectProbeAt's answer, bits 0 and 4 only.
 * WAITS: no.
 */
uint8_t maria_object_probe_at_solid(unsigned slot, int8_t across, int8_t down)
{
    return (uint8_t)(maria_object_probe_at(slot, across, down, NULL) & SOLID_BITS);
}

/* The read left the processor's negative flag set: for an answer of an ordinary tile the flag is the answer's bit 7, a slope (the
   reference's maria_tile_read, include/maria_objects.h, `default:` of its switch); a point past the bottom answers 0 either way. */
static bool answer_leaves_negative(uint8_t answer)
{
    return (answer & SLOPE_BIT) != 0;
}

/*
 * @routine 01E2:431 MariaObjectProbeBelow
 * WHAT IT DOES: Reads the terrain `down` rows (0 to 255, not signed) straight below an object: bits 0 and 4 of the answer, or
 * nothing when the read leaves its negative flag set (answer_leaves_negative).
 * WAITS: no.
 */
uint8_t maria_object_probe_below(unsigned slot, uint8_t down)
{
    uint8_t answer = probe(slot, 0, down, NULL);

    if (answer_leaves_negative(answer))
        return 0;
    return (uint8_t)(answer & SOLID_BITS);
}

/*
 * @routine 01E2:443 MariaObjectProbeBelowAny
 * WHAT IT DOES: Reads the terrain `down` rows (0 to 255, not signed) straight below an object: bits 0, 4 and 5 of the answer;
 * the depth is how far into the tile the point lies.
 * WAITS: no.
 */
uint8_t maria_object_probe_below_any(unsigned slot, uint8_t down, uint8_t *depth)
{
    return (uint8_t)(probe(slot, 0, down, depth) & SOLID_OR_LEDGE_BITS);
}

/*
 * @routine 01E1:473 MariaStagePointStep
 * @routine 01E1:456 MariaStagePointRow
 * WHAT IT DOES: Gives the stage's clearing of its bit rows (its vector at $8009) six points 4 tiles apart from tile 0x608, each with her
 * dissolve phase as the progress; what the stage leaves of it after the last point is her phase afterwards (the record reloads it from
 * the phase before every point and keeps the last's). Her dissolve clock counts one down; true when it reaches 0.
 * WAITS: no.
 */
static bool point_row(void)
{
    Object *she = maria();
    TileWord place = { DEATH_POINT_FIRST_TILE, 0 };
    uint8_t progress = OBJECT_DISSOLVE_PHASE(she);
    unsigned count;

    for (count = POINT_ROW_POINTS; count != 0; count--) {
        progress = stage_clear_bit_rows_at(place, OBJECT_DISSOLVE_PHASE(she));
        place.tile += DEATH_POINT_GAP_TILES;
    }
    OBJECT_DISSOLVE_PHASE(she) = progress;
    return --OBJECT_DISSOLVE_CLOCK(she) == 0;
}

/*
 * @routine 01E1:443 MariaStagePointFrame
 * WHAT IT DOES: A frame of her stage's point row in her death (step 2 of the state that runs it): the columns under her, the floor
 * and the landing, then the row of points; when her dissolve clock runs out, g.death_done becomes 1.
 * WAITS: no.
 */
void maria_stage_point_frame(void)
{
    maria_read_columns();
    (void)maria_floor_check(NULL);
    (void)maria_land_on_floor();
    if (point_row())
        g.death_done = STAGE_STEP_DONE;
}
