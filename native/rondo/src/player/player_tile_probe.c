/*
 * player_tile_probe.c: the tile read of the thirteen stage overlays that hold their code at $9991 (the same logic as the other
 * overlays' own copy, which belongs to the stage's terrain): what the map holds at a point, and what the slope handlers of the
 * attribute table do to the row. Every one of the thirteen holds the same bytes and the same table, so one function serves them
 * all.
 */
#include <stdint.h>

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
 * the tile (0 to 7). The overlay held one handler for each attribute in a table of addresses ($80 to $9B); each is a step of the
 * row by a table of bytes by column, a table of 8 by 8 by row and column, or a plain nudge. The tables of the bytes are all
 * plain sums of the row and the column, which is what is written here (checked against all 64 row and column pairs of every
 * handler in the 05C0 overlay; the 13 hold the same bytes). The sums wrap in a byte.
 *
 * Traced by the scripts: $87 to $8A and $8C to $8F (the two half steps), $94 (the nudge), $95 to $9B (the lifts by 7 down to 1).
 * The others ($80 to $86, $8B, $90 to $93) no script ran: the record left them to the overlay's own code, and they are written
 * from the overlay's bytes (the ones marked untraced).
 */
static uint8_t slope_row(uint8_t tile, uint8_t across, uint8_t row)
{
    unsigned half = across >> 1;
    int right = (across & 4) != 0;

    switch (tile) {
    case 0x80: return (uint8_t)(row + half);                    /* untraced */
    case 0x81: return (uint8_t)(row + half - 8);                /* untraced */
    case 0x82: return (uint8_t)(row + half - 4);                /* untraced */
    case 0x83: return (uint8_t)(row + 3 - half);                /* untraced */
    case 0x84: return (uint8_t)(row - 5 - half);                /* untraced */
    case 0x85: return (uint8_t)(row - 1 - half);                /* untraced */
    case 0x86:                                                  /* untraced */
    case 0x8B:                                                  /* untraced */
    case 0x94: return (uint8_t)(row + 1);                       /* the nudge: the row one lower */
    case 0x87: case 0x88: case 0x89: case 0x8A:                 /* a step by the tile and the half: the second for the right half */
        return (uint8_t)(row - 7 + 2 * (tile - 0x87) + right);
    case 0x8C: case 0x8D: case 0x8E: case 0x8F:                 /* the other way round: the second for the left half */
        return (uint8_t)(row - 7 + 2 * (tile - 0x8C) + !right);
    case 0x90: return (uint8_t)(row - 1 - across);              /* untraced */
    case 0x91: return (uint8_t)(row + 7 - across);              /* untraced */
    case 0x92: return (uint8_t)(row + across - 8);              /* untraced */
    case 0x93: return (uint8_t)(row + across);                  /* untraced */
    default:                                                    /* $95 to $9B: the row higher by 7 down to 1 */
        return (uint8_t)(row - (END_HANDLED - tile));
    }
}

/*
 * @routine 05C0:191 ProbeTileRead9991
 * WHAT IT DOES: Says what the map holds at a point: the attribute of the background tile there, 0 if its page has none, $81 for a
 * slope or step, which moves the row in the tile. `across` and `down` give where in the tile the point lies.
 * HOW: The point plus the scroll gives the tile's place in the 64 by 128 background; its entry is read from the video memory. The
 * entry's low byte, and a page by its bits 8 to 10, give the attribute. Attributes $80 to $9B are slope handlers (slope_row).
 * WAITS: no.
 */
TerrainPoint probe_tile_read(uint16_t x, uint16_t y)
{
    TerrainPoint point = { 0, 0, 0 };
    unsigned sx = (uint16_t)(x + ((g.scroll_x_hi[0] << 8) | g.scroll_x_lo[0]));
    unsigned sy = (uint16_t)(y + ((g.scroll_y_hi[0] << 8) | g.scroll_y_lo[0]));
    unsigned column = (sx >> 3) & 0x3F;                         /* 64 tiles across the background */
    unsigned row = (sy >> 3) & 0x3F;                            /* and 64 rows (the map's 9 bits of Y) */
    uint16_t entry = vram_read((uint16_t)((row << 6) | column));
    uint8_t page, attribute;

    point.across = (uint8_t)(sx & 7);
    point.down = (uint8_t)(sy & 7);
    page = stage_tile_block_page((entry >> 8) & 7);
    if (page & NO_PAGE)
        return point;
    attribute = stage_tile_attribute(page, (uint8_t)entry);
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
