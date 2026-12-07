/*
 * probe.c: what the ground does to an object (src/rondo/object/sensing.c and terrain.c): the lookups that read the map at an
 * object's probe columns, the probes that ask about floor, walls and deadly ground and act on the answer, and the movers that
 * use them (an object that falls, lands and is stopped by walls).
 */
#include "data/object_tables.h"
#include "object/object.h"
#include "player/player_terrain.h"

#define COLUMNS 4u                      /* the columns of a probe */
#define FLOOR_COLUMNS 3u                /* the floor is looked for in the first three */
#define COLUMNS_ON_LEFT 2u              /* columns 0 and 1 face left, 2 and 3 right */
#define TILE_SOLID_TOP 0x21u            /* the attribute bits of a floor */
#define TILE_SOLID_SIDE 0x02u           /* of a wall */
#define TILE_FLOOR_ANY 0x01u
#define TILE_DEADLY 0x10u
#define LOOK_AGAIN 0xA1u                /* an answer with one of these bits is looked at again, eight pixels higher */
#define LOOK_AGAIN_SKIP 0x80u
#define LOOK_AGAIN_SOLID 0x01u
#define LOOK_AGAIN_KEEPS 0x5Eu          /* what a second solid look leaves of the answer */
#define LOOK_AGAIN_RISE 8u
#define DEADLY_THROW 0x40               /* the Y speed deadly ground sets (8.8): a quarter pixel a frame, downward */
#define REQUEST_FLOOR_LIFT (PROBE_FLOOR | PROBE_FLOOR_PUSH)
#define REQUEST_WALL_PUSH (PROBE_WALL | PROBE_WALL_PUSH)

/*
 * @routine 024F:5AB TerrainLookupB
 * @routine 050F:5AB TerrainLookup (and the other overlays' copies)
 * @routine 050F:60B TerrainLookupAlt
 * @routine 07CF:5AB TerrainLookupC
 * @routine 07CF:60B TerrainLookupAltC
 * @routine 092F:5AB TerrainLookupD
 * @routine 092F:60B TerrainLookupAltD
 * @routine 0A8F:5AB TerrainLookupE
 * @routine 0A8F:60B TerrainLookupAltE
 * @routine 0BEF:5AB TerrainLookupF
 * @routine 0BEF:60B TerrainLookupAltF
 * @routine 0D4F:5AB TerrainLookupG
 * @routine 0D4F:60B TerrainLookupAltG
 * @routine 0EAF:5AB TerrainLookupH
 * @routine 0EAF:60B TerrainLookupAltH
 * @routine 100F:5AB TerrainLookupI
 * @routine 100F:60B TerrainLookupAltI
 * @routine 116F:5AB TerrainLookupJ
 * @routine 116F:60B TerrainLookupAltJ
 * @routine 160F:5AB TerrainLookupK
 * @routine 160F:60B TerrainLookupAltK
 * WHAT IT DOES: Reads the terrain at the four columns of a probe around an object: the attribute (g.tile_hit), and how far into the
 * tile across and down (g.tile_depth_x, g.tile_depth_y), for each. A column the probe marks absent reads as nothing.
 * WAITS: no.
 */
static void lookup(unsigned probe, unsigned slot)
{
    const Object *o = &g.objects[slot];

    for (unsigned c = 0; c < COLUMNS; c++) {
        ObjectProbeColumn col = object_probe_column(probe, c);
        TerrainPoint read = { 0, 0, 0 };

        if (col.present)
            read = stage_tile_read((uint16_t)(col.dx + object_px_x(o)), (uint16_t)(col.dy + object_px_y(o)));
        g.tile_hit[c] = read.answer;
        g.tile_depth_x[c] = read.across;
        g.tile_depth_y[c] = (int8_t)read.down;
    }
}

/* The Y of the second look: the point's Y low byte less 8, and when that byte was under 8 one more (the reference adds $F8 and then $FF
   with the first add's carry to the low byte alone: terrain.c terrain_lookup_alt_columns lines 1032-1036), the screen row of the
   point kept. A point whose low byte is 0 to 7 is read at low byte + 247 on the same row, not one row up. */
static uint16_t raised_point_y(uint16_t y)
{
    uint8_t low = (uint8_t)y;
    uint8_t raised = low >= LOOK_AGAIN_RISE ? (uint8_t)(low - LOOK_AGAIN_RISE) : (uint8_t)(low + 0x100u - LOOK_AGAIN_RISE - 1u);

    return (uint16_t)(y - low + raised);
}

/*
 * @routine 024F:60B TerrainLookupAltB
 * WHAT IT DOES: The lookup, then a second look at each column that found something solid (and no bit 7): eight pixels above it
 * (raised_point_y), and if that too is solid the floor bits come off the column's answer.
 * WAITS: no.
 */
static void lookup_alt(unsigned probe, unsigned slot)
{
    const Object *o = &g.objects[slot];

    lookup(probe, slot);
    for (unsigned c = 0; c < COLUMNS; c++) {
        uint8_t wanted = (uint8_t)(g.tile_hit[c] & LOOK_AGAIN);
        ObjectProbeColumn col;
        TerrainPoint read;

        if ((wanted & LOOK_AGAIN_SKIP) != 0 || wanted == 0)
            continue;
        col = object_probe_column(probe, c);
        read = stage_tile_read((uint16_t)(col.dx + object_px_x(o)), raised_point_y((uint16_t)(col.dy + object_px_y(o))));
        if (read.answer & LOOK_AGAIN_SOLID)
            g.tile_hit[c] &= LOOK_AGAIN_KEEPS;
    }
}

/*
 * @routine 0047:225 ProbeWalls
 * WHAT IT DOES: The wall half of a probe: when the request asks about walls, looks the terrain up a row lower (the probe height plus
 * one), reads the two columns on the side the object is moving to (by its X speed's sign) and, if one is solid at its side, sets the
 * answer's wall bit and, when asked, pushes the object out of the wall: right by the kernel's table of pixels by depth for the left
 * columns, left by the depth for the right ones.
 * WAITS: no.
 */
static uint8_t probe_walls(uint8_t request, unsigned slot, uint8_t height, uint8_t answer)
{
    Object *o = &g.objects[slot];
    unsigned column;

    if ((request & PROBE_WALL) == 0)
        return answer;
    lookup(height + 1u, slot);
    column = o->vx < 0 ? 0 : COLUMNS_ON_LEFT;
    if ((g.tile_hit[column] & TILE_SOLID_SIDE) == 0) {
        column++;
        if ((g.tile_hit[column] & TILE_SOLID_SIDE) == 0)
            return answer;
    }
    answer |= PROBE_WALL;
    if (request & PROBE_WALL_PUSH) {
        uint8_t depth = g.tile_depth_x[column];

        if (column < COLUMNS_ON_LEFT)
            object_set_px_x(o, (uint16_t)(object_px_x(o) + wall_push_pixels(depth)));
        else
            object_set_px_x(o, (uint16_t)(object_px_x(o) - depth));
    }
    return answer;
}

/*
 * @routine 0047:1FB ProbeFloorHit
 * WHAT IT DOES: Standing on a floor in a column: sets the answer's floor bit and, when the request asks to lift the object, lifts it
 * onto the floor by the column's depth (a signed byte). Then the wall half.
 * WAITS: no.
 */
static uint8_t floor_hit(uint8_t request, unsigned slot, unsigned column, uint8_t height, uint8_t answer)
{
    Object *o = &g.objects[slot];

    answer |= PROBE_FLOOR;
    if (request & PROBE_FLOOR_PUSH)
        object_set_px_y(o, (uint16_t)(object_px_y(o) - g.tile_depth_y[column]));
    return probe_walls(request, slot, height, answer);
}

/* Deadly ground sets the object's Y speed to DEADLY_THROW (8.8; positive is downward: gravity adds to vy and a landing needs vy >= 0)
   and its X speed to 0. */
static uint8_t deadly_hit(unsigned slot, uint8_t answer)
{
    Object *o = &g.objects[slot];

    o->vx = 0;
    o->vy = DEADLY_THROW;
    return answer | PROBE_SPIKES;
}

/*
 * @routine 0047:1C9 ProbeFloorRead
 * WHAT IT DOES: After a floor lookup: reads the three columns it filled; deadly ground in any of them sets the object's Y speed
 * (deadly_hit) and the answer's spikes bit; otherwise the first column with a solid top is the floor. Then the wall half.
 * WAITS: no.
 */
static uint8_t floor_read(uint8_t request, unsigned slot, uint8_t height, uint8_t answer)
{
    if (((g.tile_hit[0] | g.tile_hit[1] | g.tile_hit[2]) & TILE_DEADLY) != 0)
        return probe_walls(request, slot, height, deadly_hit(slot, answer));
    for (unsigned c = 0; c < FLOOR_COLUMNS; c++)
        if (g.tile_hit[c] & TILE_SOLID_TOP)
            return floor_hit(request, slot, c, height, answer);
    return probe_walls(request, slot, height, answer);
}

/*
 * @routine 0047:1BC ProbeTerrain
 * @routine 0047:282 ProbeTerrainAlt
 * @routine 0047:295 ProbeTerrainFrontColumn
 * WHAT IT DOES: Asks what terrain an object touches, and on request acts on it. Bit 0 asks about the floor, bit 3 lifts the object
 * out of it; bit 1 asks about walls, bit 5 pushes the object out. The answer has bit 0 for floor, bit 1 for wall, bit 4 for deadly
 * ground, which also sets the object's Y speed (deadly_hit). `height` picks the probe of the overlay's table. The second routine looks the floor up with
 * the lookup that looks again; the third does that too and reads only the first column: deadly sets the speed, any floor bit is floor.
 * WAITS: no.
 */
uint8_t object_probe_terrain(uint8_t request, unsigned slot, uint8_t height, ProbeLook look)
{
    uint8_t answer = 0;

    if ((request & PROBE_FLOOR) == 0)
        return probe_walls(request, slot, height, answer);
    if (look == PROBE_LOOK_PLAIN)
        lookup(height, slot);
    else
        lookup_alt(height, slot);
    if (look == PROBE_LOOK_FRONT_COLUMN) {
        if (g.tile_hit[0] & TILE_DEADLY)
            return probe_walls(request, slot, height, deadly_hit(slot, answer));
        if (g.tile_hit[0] & TILE_FLOOR_ANY)
            return floor_hit(request, slot, 0, height, answer);
        return probe_walls(request, slot, height, answer);
    }
    return floor_read(request, slot, height, answer);
}

/*
 * @routine 0047:32D MoveAndLand
 * WHAT IT DOES: One frame of a falling, walking object: moves it, applies gravity, lands it on floor (stopping its fall) when it is
 * not rising, and pushes it out of walls. Returns bit 0 when it landed and bit 1 when it was against a wall.
 * WAITS: no.
 */
unsigned object_move_and_land(unsigned slot, uint8_t height)
{
    Object *o = &g.objects[slot];
    unsigned hits = 0;

    object_apply_velocity(slot);
    object_apply_gravity(slot);
    if (o->vy >= 0 && (object_probe_terrain(REQUEST_FLOOR_LIFT, slot, height, PROBE_LOOK_PLAIN) & PROBE_FLOOR) != 0) {
        hits = 1;
        o->vy = 0;
    }
    if (object_probe_terrain(REQUEST_WALL_PUSH, slot, height, PROBE_LOOK_PLAIN) & PROBE_WALL)
        hits |= PROBE_WALL;
    return hits;
}

/*
 * @routine 0047:367 StopOnLanding
 * @routine 0047:375 StopOnLandingNoMove
 * @routine 0047:3AB StopOnLandingFrontColumn
 * WHAT IT DOES: One frame of a thrown object that stops dead where it lands: moves it and applies gravity (not in the NoMove form,
 * for a caller that moved it itself), and when it is not rising probes the floor with the lookup that looks again (the front
 * column only in the third form); then the wall probe; when it landed it loses all its speed. Returns bit 0 when it landed and bit 1
 * when it was against a wall.
 * WAITS: no.
 */
unsigned object_stop_on_landing(unsigned slot, uint8_t height, bool move, bool front_column_only)
{
    Object *o = &g.objects[slot];
    uint8_t floor_answer = 0;
    unsigned hits;

    if (move) {
        object_apply_velocity(slot);
        object_apply_gravity(slot);
    }
    if (o->vy >= 0)
        floor_answer = object_probe_terrain(REQUEST_FLOOR_LIFT, slot, height,
                                            front_column_only ? PROBE_LOOK_FRONT_COLUMN : PROBE_LOOK_ALT);
    hits = (object_probe_terrain(REQUEST_WALL_PUSH, slot, height, PROBE_LOOK_PLAIN) & PROBE_WALL);
    if (floor_answer & PROBE_FLOOR) {
        o->vx = 0;
        o->vy = 0;
        hits |= PROBE_FLOOR;
    }
    return hits;
}
