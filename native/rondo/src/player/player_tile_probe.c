/*
 * player_tile_probe.c: the tile read of the stage overlays that hold their code at $9991 (the reference's ProbeTileRead9991: "Every
 * overlay that holds it holds the same bytes and the same table, so one routine serves them all"): what the map holds at a point,
 * and what the slope handlers of the attribute table do to the row.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "player/player_terrain.h"
#include "system/state.h"
#include "video/video.h"

enum {
    END_HANDLED = 0x9C,                 /* attributes $80 to here are slope handlers; from here an attribute is itself the answer */
    HANDLED_ANSWER = 0x81,              /* what a handled tile answers */
    NO_PAGE = 0x80                      /* a block's page with this bit has no attributes */
};

/*
 * What a slope handler does to the row (0 to 7) of the point in the tile, by the tile's attribute and the point's column across
 * the tile (0 to 7). The overlay held one handler for each attribute from $80 to $9B in a table of 28 addresses (at $9A2C); each
 * is a short routine of the overlay's code that adds to the row one byte of a table (by the column, by the row and column, or by
 * the tile and the half the column lies in) or a plain step, and ends with the answer $81. The reference converted the ones the
 * game ran (TileHalfStepAAt9A93, TileHalfStepBAt9AA7, TileNudgeAt9C82, TileLift7At9C87 and the six lifts after it) and runs the
 * overlay's own code for the others. Every handler is written here as the sum its code makes: each handler's code was read from
 * the 05C0 overlay's bytes on the disc (sector 05C0, the table at $9A2C and the routines it names) and its tables of bytes
 * ($9AEF, $9AFF, $9B07, $9B47, $9B87, $9B8F, $9BCF, $9C42, $9C7A), instruction by instruction ($2F and $AF at $9A98 and $9AAC are
 * BBR2 and BBS2 of the column, which skip the INY of the half), and each table row is the sum below for every column and row. The row is a byte: a sum
 * below 0 or past 255 wraps in it, as the original's add did (the attribute $81 with row 0 and column 0 leaves $F8).
 *
 * $80: row plus the column halved.  $81: that less 8.  $82: that less 4.  $83: 3 less the half, plus the row.  $84: the row less 5
 * and the half.  $85: the row less 1 and the half.  $86, $8B, $94: the row plus 1 (the table names the same code, an INC of the row,
 * for $86 and $8B and another copy of it for $94).  $87 to $8A: the row less 7 plus 2 for each tile past $87, plus 1 for the right
 * half; $8C to $8F the same with the 1 for the left half.  $90: the row less 1 and the column.  $91: the row plus 7 less the column.
 * $92: the row plus the column less 8.  $93: the row plus the column.  $95 to $9B: the row less 7 down to 1.
 */
static uint8_t slope_row(uint8_t tile, uint8_t across, uint8_t row)
{
    unsigned half = across >> 1;
    int right = (across & 4) != 0;

    switch (tile) {
    case 0x80: return (uint8_t)(row + half);
    case 0x81: return (uint8_t)(row + half - 8);
    case 0x82: return (uint8_t)(row + half - 4);
    case 0x83: return (uint8_t)(row + 3 - half);
    case 0x84: return (uint8_t)(row - 5 - half);
    case 0x85: return (uint8_t)(row - 1 - half);
    case 0x86:
    case 0x8B:
    case 0x94: return (uint8_t)(row + 1);                       /* the nudge: the row one lower */
    case 0x87: case 0x88: case 0x89: case 0x8A:                 /* a step by the tile and the half: the second for the right half */
        return (uint8_t)(row - 7 + 2 * (tile - 0x87) + right);
    case 0x8C: case 0x8D: case 0x8E: case 0x8F:                 /* the other way round: the second for the left half */
        return (uint8_t)(row - 7 + 2 * (tile - 0x8C) + !right);
    case 0x90: return (uint8_t)(row - 1 - across);
    case 0x91: return (uint8_t)(row + 7 - across);
    case 0x92: return (uint8_t)(row + across - 8);
    case 0x93: return (uint8_t)(row + across);
    case 0x95: case 0x96: case 0x97: case 0x98: case 0x99: case 0x9A: case 0x9B:   /* the row higher by 7 down to 1 */
        return (uint8_t)(row - (END_HANDLED - tile));
    default:
        /* the table at $9A2C has 28 words, the attributes $80 to $9B; the words
         * after them (00A4, FFB9) are not code. The caller sends only $80 to $9B. */
        fprintf(stderr, "slope_row: attribute $%02X, the table has 28 handlers ($80 to $9B)\n", tile);
        exit(1);
    }
}

/*
 * @routine 05C0:191 ProbeTileRead9991
 * WHAT IT DOES: Says what the map holds at a point: the attribute of the background tile there, 0 if its page has none, $81 for a
 * slope or step, which moves the row in the tile. `across` and `down` give where in the tile the point lies.
 * HOW: The point plus the scroll gives the tile's place in the 64 by 64 background (512 by 512 pixels); its entry is read from the map. The
 * entry's low byte, and a page by its bits 8 to 10, give the attribute. Attributes $80 to $9B are slope handlers (slope_row).
 * WAITS: no.
 */
TerrainPoint probe_tile_read(uint16_t x, uint16_t y)
{
    TerrainPoint point = { 0, 0, 0 };
    unsigned sx = (uint16_t)(x + scroll_px(g.scroll_x[0]));
    unsigned sy = (uint16_t)(y + scroll_px(g.scroll_y[0]));
    /* The original keeps bit 0 of each high byte of the sum alone (ProbeTileRead9991: x_high & 1, y_high & 1): the background is 64
     * tiles across and 64 down, 512 pixels each way, and a point wraps there. */
    unsigned column = (sx >> 3) & 0x3F;
    unsigned row = (sy >> 3) & 0x3F;
    npce_map_entry entry = map_get(column, row);
    uint8_t page, attribute;

    point.across = (uint8_t)(sx & 7);
    point.down = (uint8_t)(sy & 7);
    page = stage_tile_block_page((entry.tile >> 8) & 7);
    if (page & NO_PAGE)
        return point;
    attribute = stage_tile_attribute(page, (uint8_t)entry.tile);
    if (!(attribute & 0x80)) {
        point.answer = attribute;
        return point;
    }
    if (attribute >= END_HANDLED) {
        point.answer = attribute;
        return point;
    }
    point.down = slope_row(attribute, point.across, point.down);
    point.answer = HANDLED_ANSWER;
    return point;
}
