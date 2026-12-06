/*
 * tile_script.c: the tile scripts (the record's src/rondo/system/tile_script.c, 0047:405 to 0047:550). A script is its ops, typed,
 * from data/tile_script_tables.h (its jump ops are followed where the tables are generated).
 */
#include "data/tile_script_tables.h"
#include "system/dev_state.h"
#include "system/tile_script.h"
#include "video/video.h"

/* The attribute byte tiles are written with: the palette in its high nibble, the tile number's high bits in its low. */
static uint8_t attribute;
STATE_KEEP(attribute);

typedef struct Script {
    MapPlace place;                     /* the map entry the next tile goes to */
    MapPlace line;                      /* the first entry of the line being drawn */
} Script;

/* One map entry written at the script's place, which moves on one. */
static void put_entry(Script *s, npce_map_entry entry)
{
    map_put(s->place.column, s->place.row, entry);
    s->place = map_place_after(s->place, 1);
}

/* @routine 0047:513 WriteTile: one tile, with the attribute, written and the place moved on. */
static void write_tile(Script *s, uint8_t tile)
{
    put_entry(s, map_entry_of(attribute, tile));
}

/* @routine 0047:51E SetVramFromScript: a map entry to draw from, and the line's start. */
static void set_address(Script *s, MapPlace place)
{
    s->place = place;
    s->line = place;
}

/* @routine 0047:538 NextVramLine: drawing goes on at the start of the next map line. */
static void next_line(Script *s)
{
    s->line.row++;
    s->place = s->line;
}

/*
 * @routine 0047:476 RunTileScript
 * @routine 0047:405 TileOpAttributeHigh
 * @routine 0047:417 TileOpAttributeLow
 * @routine 0047:420 TileScriptReturn
 * @routine 0047:421 TileOpAlternateUp
 * @routine 0047:437 TileOpAlternateDown
 * @routine 0047:509 WriteTileAscending
 * @routine 0047:50E WriteTileDescending
 * @routine 0047:550 AdvanceTileScript
 * WHAT IT DOES: Runs a tile script until op $FF. Ops: $00 a literal tile word; $01-$1F a tile repeated; $20-$3F tiles ascending;
 * $40-$5F two tiles alternating up and $60-$7F down; $80-$BF literal tiles; $C0-$CF the palette; $E0 jump; $F0 next line; $FE a
 * new map place; the rest of $D0-$FD the attribute's low nibble.
 * WAITS: no.
 */
static void run_script(Script *s, const TileScript *script)
{
    for (const TileOp *op = script->ops;; op++) {
        switch ((TileOpKind)op->kind) {
        case TILE_OP_END:
            return;
        case TILE_OP_SET_ADDRESS:
            set_address(s, op->place);
            break;
        case TILE_OP_NEXT_LINE:
            next_line(s);
            break;
        case TILE_OP_LITERAL:
            put_entry(s, map_entry_of(op->high, op->value));
            break;
        case TILE_OP_ATTRIBUTE_LOW:
            attribute = (uint8_t)((attribute & 0xF0u) | (op->value & 0x0Fu));
            break;
        case TILE_OP_PALETTE:
            attribute = (uint8_t)((op->value << 4) | (attribute & 0x0Fu));
            break;
        case TILE_OP_REPEAT:
            for (unsigned count = op->count; count != 0; count--)
                write_tile(s, op->value);
            break;
        case TILE_OP_ASCENDING: {
            uint8_t tile = op->value;

            for (unsigned count = op->count; count != 0; count--)
                write_tile(s, tile++);
            break;
        }
        case TILE_OP_ALTERNATE_UP:
            for (unsigned count = op->count; count != 0; count--)
                write_tile(s, (uint8_t)(op->value + ((op->count - count) & 1u)));
            break;
        case TILE_OP_ALTERNATE_DOWN:
            for (unsigned count = op->count; count != 0; count--)
                write_tile(s, (uint8_t)(op->value - ((op->count - count) & 1u)));
            break;
        case TILE_OP_TILES:
            for (unsigned i = 0; i < op->count; i++)
                write_tile(s, op->tiles[i]);
            break;
        }
    }
}

/*
 * @routine 0047:44D DrawTileScript
 * WHAT IT DOES: Draws one of the stage's tile scripts: a group and an item within it. The overlay's pointer at $8014 leads to a
 * table of groups, each a table of scripts; the script's first two bytes are the map entry it draws from.
 * WAITS: no.
 */
void draw_tile_script(uint8_t item, uint8_t group)
{
    const TileScript *script = tile_script_find(group, item);
    Script s = { { 0, 0 }, { 0, 0 } };

    set_address(&s, script->start);
    run_script(&s, script);
}
