/*
 * tile_script.c: the tile scripts (the record's src/rondo/system/tile_script.c, 0047:405 to 0047:550). A script is read from the
 * overlay's bytes, wherever its pointers lead, through data/tile_script_tables.h.
 */
#include <stdio.h>

#include "data/tile_script_tables.h"
#include "system/tile_script.h"
#include "video/video.h"

#define MAX_OPS 4096u                   /* no script of the game has more ops than this: a script that has is not one (a bad pointer) */

enum {
    OP_LITERAL_WORD = 0x00, OP_REPEATED = 0x20, OP_ASCENDING = 0x40, OP_ALTERNATE_UP = 0x60, OP_ALTERNATE_DOWN = 0x80,
    OP_PALETTE = 0xC0, OP_ATTRIBUTE_LOW = 0xD0, OP_JUMP = 0xE0, OP_NEXT_LINE = 0xF0, OP_SET_ADDRESS = 0xFE, OP_END = 0xFF
};

/* The attribute byte tiles are written with: the palette in its high nibble, the tile number's high bits in its low. */
static uint8_t attribute;

typedef struct Script {
    TileScript at;                      /* the byte the script is at */
    MapPlace place;                     /* the map entry the next tile goes to */
    MapPlace line;                      /* the first entry of the line being drawn */
} Script;

static uint8_t next_byte(Script *s)
{
    return tile_script_next(&s->at);
}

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

/* @routine 0047:51E SetVramFromScript: the script's next two bytes are the map entry to draw from, and the line's start. */
static void set_address(Script *s)
{
    s->place = tile_script_map_place(&s->at);
    s->line = s->place;
}

/* @routine 0047:538 NextVramLine: drawing goes on at the start of the next map line. */
static void next_line(Script *s)
{
    s->line.row++;
    s->place = s->line;
}

/* The count of a run of tiles: the op's low bits, where 0 is the whole 256 (the original counted down to zero). */
static unsigned run_count(unsigned bits)
{
    return bits == 0 ? 256u : bits;
}

/*
 * @routine 0047:476 RunTileScript
 * WHAT IT DOES: Runs a tile script until op $FF. Ops: $00 a literal tile word; $01-$1F a tile repeated; $20-$3F tiles ascending;
 * $40-$5F two tiles alternating up and $60-$7F down; $80-$BF literal tiles; $C0-$CF the palette; $E0 jump; $F0 next line; $FE a
 * new map place; the rest of $D0-$FD the attribute's low nibble.
 * WAITS: no.
 */
static void run_script(Script *s)
{
    for (unsigned ops = 0;; ops++) {
        if (ops >= MAX_OPS) {
            fprintf(stderr, "rondo: a tile script ran %u ops without ending: stopped\n", ops);
            return;
        }
        uint8_t op = next_byte(s);
        unsigned count;
        uint8_t tile;

        if (op == OP_END)
            return;
        if (op == OP_SET_ADDRESS) {
            set_address(s);
        } else if (op == OP_NEXT_LINE) {
            next_line(s);
        } else if (op == OP_LITERAL_WORD) {
            unsigned low = next_byte(s);
            unsigned high = next_byte(s);

            put_entry(s, map_entry_of((uint8_t)high, (uint8_t)low));
        } else if (op == OP_JUMP) {
            tile_script_jump(&s->at);
        } else if (op >= OP_ATTRIBUTE_LOW) {
            attribute = (uint8_t)((attribute & 0xF0u) | (op & 0x0Fu));
        } else if (op >= OP_PALETTE) {
            attribute = (uint8_t)((op << 4) | (attribute & 0x0Fu));
        } else if (op < OP_REPEATED) {
            tile = next_byte(s);
            for (count = op & 0x1Fu; count != 0; count--)
                write_tile(s, tile);
        } else if (op < OP_ASCENDING) {
            tile = next_byte(s);
            for (count = run_count(op & 0x1Fu); count != 0; count--)
                write_tile(s, tile++);
        } else if (op < OP_ALTERNATE_UP) {
            tile = next_byte(s);
            for (count = run_count(op & 0x1Fu); count != 0; count--)
                write_tile(s, (uint8_t)(tile + ((run_count(op & 0x1Fu) - count) & 1u)));
        } else if (op < OP_ALTERNATE_DOWN) {
            tile = next_byte(s);
            for (count = run_count(op & 0x1Fu); count != 0; count--)
                write_tile(s, (uint8_t)(tile - ((run_count(op & 0x1Fu) - count) & 1u)));
        } else {
            for (count = run_count(op & 0x3Fu); count != 0; count--)
                write_tile(s, next_byte(s));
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
    Script s = { tile_script_find(group, item), { 0, 0 }, { 0, 0 } };

    set_address(&s);
    run_script(&s);
}
