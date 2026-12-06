/*
 * terrain.c: what the stage's map holds at a point (src/rondo/object/terrain.c TerrainTileRead, 024F:67F): the attribute of the
 * background tile there, with the slope handlers of the attributes $80 to $9B. The probes the player and the objects make
 * are built on it (player/player_terrain.h).
 */
#include "data/object_tables.h"
#include "data/system_tables.h"
#include "object/object.h"
#include "player/player_terrain.h"
#include "system/stage.h"
#include "video/video.h"

#define NO_PAGE 0x80u                   /* a page byte with this bit set: the block has no attributes */
#define FIRST_HANDLED 0x80u
#define END_HANDLED 0x9Cu               /* from here an attribute is itself the answer */
#define HANDLED_ANSWER 0x81u            /* what a handled tile answers */

/*
 * @routine 050F:67F TerrainTileRead (the page byte of a block and the attribute of a tile, read from the stage's list buffer)
 * WHAT IT DOES: The block's page: the buffer's first eight bytes say, for each of a map entry's eight block numbers, the page
 * of attributes it uses ($80 or more: none).
 * WAITS: no.
 */
uint8_t stage_tile_block_page(unsigned block)
{
    return stage_terrain_block_page(block);
}

/*
 * WHAT IT DOES: The attribute of a tile: its page of the buffer (pages 0 to 2) and the map entry's low byte; a page past the
 * buffer reads nothing (the original read the RAM after it).
 * WAITS: no.
 */
uint8_t stage_tile_attribute(uint8_t page, uint8_t index)
{
    return stage_terrain_attribute(page, index);
}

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
    uint8_t offset;

    switch (handler) {
    case TILE_HANDLER_STEP_C: return (uint8_t)(row + tile_table_byte(TILE_TABLE_STEPS_C, column));
    case TILE_HANDLER_STEP_D: return (uint8_t)(row + tile_table_byte(TILE_TABLE_STEPS_D, column));
    case TILE_HANDLER_ROW_A: return tile_table_byte(TILE_TABLE_ROWS_A, (uint8_t)((row << 3) + column));
    case TILE_HANDLER_ROW_B: return tile_table_byte(TILE_TABLE_ROWS_B, (uint8_t)((row << 3) + column));
    case TILE_HANDLER_ROW_C: return tile_table_byte(TILE_TABLE_ROWS_C, (uint8_t)((row << 3) + column));
    case TILE_HANDLER_ROW_D: return tile_table_byte(TILE_TABLE_ROWS_D, (uint8_t)((row << 3) + column));
    case TILE_HANDLER_ROW_E: return tile_table_byte(TILE_TABLE_ROWS_E, (uint8_t)((row << 3) + column));
    case TILE_HANDLER_HALF_STEP_A:              /* the tiles $87 to $8A: the second byte of the tile's pair for the right half */
        pair = (unsigned)(uint8_t)((attribute - 0x83u) << 1);
        return (uint8_t)(row + tile_table_byte(TILE_TABLE_HALF_STEPS_A, (uint8_t)(pair + (right ? 1u : 0u))));
    case TILE_HANDLER_HALF_STEP_B:              /* the tiles $8C to $8F: the second byte for the left half */
        pair = (unsigned)(uint8_t)((attribute - 0x8Cu) << 1);
        return (uint8_t)(row + tile_table_byte(TILE_TABLE_HALF_STEPS_B, (uint8_t)(pair + (right ? 0u : 1u))));
    case TILE_HANDLER_NUDGE: return (uint8_t)(row + 1);
    case TILE_HANDLER_STEP_TWICE:               /* the offset found through the column's offset */
        offset = tile_table_byte(TILE_TABLE_OFFSETS, (uint8_t)(tile_table_byte(TILE_TABLE_OFFSETS, column) + 1));
        return (uint8_t)(row + offset + 1);
    case TILE_HANDLER_ROW_OFFSET:               /* a new row from the rows table, with the column's offset for its column */
        return tile_table_byte(TILE_TABLE_ROWS_E,
                               (uint8_t)((uint8_t)(row << 3) + tile_table_byte(TILE_TABLE_OFFSETS, column) + 1));
    case TILE_HANDLER_STEP_OFFSET: return (uint8_t)(row + tile_table_byte(TILE_TABLE_OFFSETS, column) + 1);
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
 * HOW: The point plus the scroll gives the tile's place in the 64 by 64 background; its entry is read from the map. The
 * entry's tile low byte and the page its bits 8 to 10 name (through the buffer's first eight bytes) give the attribute. Attributes $80
 * to $9B go through a table of handlers; `across` is the point's pixel across its tile and `down` how far into it, after the
 * handler.
 * WAITS: no.
 */
TerrainPoint stage_tile_read(uint16_t x, uint16_t y)
{
    TerrainPoint point = { 0, 0, 0 };
    unsigned sx = (uint16_t)(x + scroll_px(g.scroll_x[0]));
    unsigned sy = (uint16_t)(y + scroll_px(g.scroll_y[0]));
    npce_map_entry entry = map_get((sx >> 3) & 0x3Fu, (sy >> 3) & 0x3Fu);
    uint8_t page, attribute;

    point.across = (uint8_t)(sx & 7u);
    point.down = (uint8_t)(sy & 7u);
    page = stage_tile_block_page((entry.tile >> 8) & 7u);
    if (page & NO_PAGE)
        return point;
    attribute = stage_tile_attribute(page, (uint8_t)entry.tile);
    if (attribute < FIRST_HANDLED || attribute >= END_HANDLED) {
        point.answer = attribute;
        return point;
    }
    point.down = slope_row(attribute, point.across, point.down);
    point.answer = HANDLED_ANSWER;
    return point;
}
