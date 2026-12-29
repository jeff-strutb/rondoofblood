/*
 * terrain.c: what the stage's map holds at a point (src/rondo/object/terrain.c TerrainTileRead, 024F:67F): the attribute of the
 * background tile there, with the slope handlers of the attributes $80 to $9B. The probes the player and the objects make
 * are built on it (player/player_terrain.h).
 */
#include "data/object_tables.h"
#include "object/object.h"
#include "player/player_terrain.h"
#include "object/terrain_grid.h"
#include "system/dev_terrain.h"
#include "system/stage.h"
#include "world/world.h"

#define FIRST_HANDLED 0x80u
#define END_HANDLED 0x9Cu               /* from here an attribute is itself the answer */
#define HANDLED_ANSWER 0x81u            /* what a handled tile answers */

/*
 * @routine 10C0:482 TileNudgeAt9C82 (TILE_HANDLER_NUDGE)
 * @routine 10C0:487 TileLift7At9C87 to 10C0:4C3 TileLift1At9CC3 (TILE_HANDLER_LIFT_7 to _1: the row that many higher)
 * @routine 10C0:293 TileHalfStepAAt9A93, 10C0:2A7 TileHalfStepBAt9AA7 (the half steps: a pair of bytes by tile, one per half)
 * @routine 12D0:264 TileColumnAdd12D0_264
 * @routine 12D0:271 TileRowStep12D0_271
 * @routine 12D0:282 TileRowStep12D0_282
 * @routine 12D0:2C0 TileColumnAdd12D0_2C0
 * @routine 12D0:2CD TileRowStep12D0_2CD
 * @routine 12D0:2DE TileRowStep12D0_2DE
 * @routine 12D0:431 TileRowStep12D0_431
 * @routine 12D0:439 TileRowFromIndex12D0
 * @routine 12D0:43D TileRowStore12D0
 * @routine 10C0:491 TileLift6At9C91
 * @routine 10C0:49B TileLift5At9C9B
 * @routine 10C0:4A5 TileLift4At9CA5
 * @routine 10C0:4AF TileLift3At9CAF
 * @routine 10C0:4B9 TileLift2At9CB9
 * @routine 050F:752 TileStepC
 * @routine 050F:75F TileRowA
 * @routine 050F:770 TileRowB
 * @routine 050F:781 TileHalfStepA
 * @routine 050F:795 TileHalfStepB
 * @routine 050F:7A9 TileNudgeA
 * @routine 050F:7AE TileStepD
 * @routine 050F:7BB TileRowC
 * @routine 050F:7CC TileRowD
 * @routine 0510:0FD TileStepTwice
 * @routine 0510:106 TileRowOffset
 * @routine 0510:114 TileStepOffset
 * @routine 0510:11F TileRowE
 * @routine 0510:170 TileNudgeB
 * @routine 0510:175 TileLift7
 * @routine 0510:17F TileLift6
 * @routine 0510:189 TileLift5
 * @routine 0510:193 TileLift4
 * @routine 0510:19D TileLift3
 * @routine 0510:1A7 TileLift2
 * @routine 0510:1B1 TileLift1
 * @routine 12D0:40F TileAddRowByColumnByte12D0
 * @routine 12D0:418 TileIndexRowColumn12D0
 * @routine 12D0:426 TileAddRowAtColumn12D0
 * @routine 12D0:428 TileAddRow12D0
 * WHAT IT DOES: What a slope handler does to the row (0 to 7) of the point in the tile, by the tile's attribute and the point's column.
 * WAITS: no.
 */
static uint8_t slope_row(uint8_t attribute, uint8_t column, uint8_t row)
{
    TileHandler handler = tile_handler(attribute);
    unsigned right = (column & 4u) != 0;
    unsigned pair;
    int8_t offset;

    switch (handler) {
    case TILE_HANDLER_STEP_C: return (uint8_t)(row + tile_step_c(column));
    case TILE_HANDLER_STEP_D: return (uint8_t)(row + tile_step_d(column));
    case TILE_HANDLER_ROW_A: return (uint8_t)tile_row_a((uint8_t)((row << 3) + column));
    case TILE_HANDLER_ROW_B: return (uint8_t)tile_row_b((uint8_t)((row << 3) + column));
    case TILE_HANDLER_ROW_C: return (uint8_t)tile_row_c((uint8_t)((row << 3) + column));
    case TILE_HANDLER_ROW_D: return (uint8_t)tile_row_d((uint8_t)((row << 3) + column));
    case TILE_HANDLER_ROW_E: return (uint8_t)tile_row_e((uint8_t)((row << 3) + column));
    case TILE_HANDLER_HALF_STEP_A:              /* the tiles $87 to $8A: the second byte of the tile's pair for the right half */
        pair = (unsigned)(uint8_t)((attribute - 0x83u) << 1);
        return (uint8_t)(row + tile_half_step_a((uint8_t)(pair + (right ? 1u : 0u))));
    case TILE_HANDLER_HALF_STEP_B:              /* the tiles $8C to $8F: the second byte for the left half */
        pair = (unsigned)(uint8_t)((attribute - 0x8Cu) << 1);
        return (uint8_t)(row + tile_half_step_b((uint8_t)(pair + (right ? 0u : 1u))));
    case TILE_HANDLER_NUDGE: return (uint8_t)(row + 1);
    case TILE_HANDLER_STEP_TWICE:               /* the offset found through the column's offset */
        offset = tile_row_offset((uint8_t)(tile_row_offset(column) + 1));
        return (uint8_t)(row + offset + 1);
    case TILE_HANDLER_ROW_OFFSET:               /* a new row from the rows table, with the column's offset for its column */
        return (uint8_t)tile_row_e((uint8_t)((uint8_t)(row << 3) + tile_row_offset(column) + 1));
    case TILE_HANDLER_STEP_OFFSET: return (uint8_t)(row + tile_row_offset(column) + 1);
    case TILE_HANDLER_LIFT_7: return (uint8_t)(row - 7);
    case TILE_HANDLER_LIFT_6: return (uint8_t)(row - 6);
    case TILE_HANDLER_LIFT_5: return (uint8_t)(row - 5);
    case TILE_HANDLER_LIFT_4: return (uint8_t)(row - 4);
    case TILE_HANDLER_LIFT_3: return (uint8_t)(row - 3);
    case TILE_HANDLER_LIFT_2: return (uint8_t)(row - 2);
    case TILE_HANDLER_LIFT_1: return (uint8_t)(row - 1);
    case TILE_HANDLER_NO_HANDLER: break;
    }
    return row;
}

/*
 * @routine 050F:67F TerrainTileRead
 * @routine 024F:67F TerrainTileRead (the stage 1 overlay's copy)
 * WHAT IT DOES: Says what the map holds at a point (the screen-relative 16-bit pixel x, y; the scroll is added here): the attribute
 * of the background tile there, 0 if its page has none, $81 for a slope or step, which moves the row in the tile.
 * HOW: The point plus the scroll's place in the stage (terrain_world_x, _y) gives the cell of the stage's terrain there (object/terrain_grid.h), which holds the
 * attribute. Attributes $80 to $9B go through a table of handlers; `across` is the point's pixel across its tile and `down` how far into it, after the
 * handler.
 * WAITS: no.
 */
TerrainPoint stage_tile_read(uint16_t x, uint16_t y)
{
    TerrainPoint point = { 0, 0, 0 };
    int sx = terrain_world_x((int16_t)x);               /* the point's place in the stage's world, in pixels */
    int sy = terrain_world_y((int16_t)y);
    /* the recorded runs' terrain check may give the original's attribute where its map ring held another cell (a development aid:
       nothing without RONDO_DEV, system/dev_terrain.h) */
    uint8_t attribute = dev_terrain_read(x, y, sx, sy, world_ground(sx, sy));

    point.across = (uint8_t)((unsigned)sx & 7u);
    point.down = (uint8_t)((unsigned)sy & 7u);
    if (attribute < FIRST_HANDLED || attribute >= END_HANDLED) {
        point.answer = attribute;
        return point;
    }
    point.down = slope_row(attribute, point.across, point.down);
    point.answer = HANDLED_ANSWER;
    return point;
}
