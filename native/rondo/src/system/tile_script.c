/*
 * tile_script.c: the tile scripts (the record's src/rondo/system/tile_script.c, 0047:405 to 0047:550). A script is read from the
 * overlay's bytes, wherever its pointers lead: the stage overlay's bank ($8000 to $9FFF) or the objects' banks ($A000 up).
 */
#include "data/object_tables.h"
#include "system/scene.h"
#include "system/tile_script.h"
#include "video/video.h"

#define STAGE_OVERLAY_BANK 3u           /* the stage overlay's bank, counted from the first RAM bank, mapped at $8000 */
#define OVERLAY_TILE_SCRIPTS 0x8014u    /* the stage overlay's pointer to its tile scripts */
#define OBJECT_ADDRESS_FIRST 0xA000u    /* from here an address is in the objects' two banks */
#define LINE_WORDS 0x40u                /* the map is 64 tiles across */

enum {
    OP_LITERAL_WORD = 0x00, OP_REPEATED = 0x20, OP_ASCENDING = 0x40, OP_ALTERNATE_UP = 0x60, OP_ALTERNATE_DOWN = 0x80,
    OP_PALETTE = 0xC0, OP_ATTRIBUTE_LOW = 0xD0, OP_JUMP = 0xE0, OP_NEXT_LINE = 0xF0, OP_SET_ADDRESS = 0xFE, OP_END = 0xFF
};

/* The attribute byte tiles are written with: the palette in its high nibble, the tile number's high bits in its low. */
static uint8_t attribute;

typedef struct Script {
    uint16_t at;                        /* the byte the script is at */
    uint16_t word;                      /* the video memory word the next tile goes to */
    uint16_t line;                      /* the first word of the line being drawn */
} Script;

static uint8_t overlay_byte(uint16_t address)
{
    if (address >= OBJECT_ADDRESS_FIRST)
        return overlay_bytes(address)[0];
    return data_bank(STAGE_OVERLAY_BANK)[address & 0x1FFFu];
}

static uint16_t overlay_word(uint16_t address)
{
    return (uint16_t)(overlay_byte(address) | overlay_byte((uint16_t)(address + 1u)) << 8);
}

static uint8_t next_byte(Script *s)
{
    return overlay_byte(s->at++);
}

/* @routine 0047:513 WriteTile: one tile, with the attribute, written and the place moved on. */
static void write_tile(Script *s, uint8_t tile)
{
    uint16_t word = (uint16_t)(tile | attribute << 8);

    vram_write((uint16_t)(s->word & (VRAM_WORDS - 1u)), &word, 1);
    s->word++;
}

/* @routine 0047:51E SetVramFromScript: the script's next two bytes are the word to draw from, and the line's start. */
static void set_address(Script *s)
{
    uint16_t low = next_byte(s);

    s->word = (uint16_t)(low | next_byte(s) << 8);
    s->line = s->word;
}

/* @routine 0047:538 NextVramLine: drawing goes on at the start of the next map line. */
static void next_line(Script *s)
{
    s->line = (uint16_t)(s->line + LINE_WORDS);
    s->word = s->line;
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
 * new video memory address; the rest of $D0-$FD the attribute's low nibble.
 * WAITS: no.
 */
static void run_script(Script *s)
{
    for (;;) {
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
            uint16_t low = next_byte(s);
            uint16_t word = (uint16_t)(low | next_byte(s) << 8);

            vram_write((uint16_t)(s->word & (VRAM_WORDS - 1u)), &word, 1);
            s->word++;
        } else if (op == OP_JUMP) {
            uint16_t low = next_byte(s);

            s->at = (uint16_t)(low | next_byte(s) << 8);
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
 * table of groups, each a table of scripts; the script's first two bytes are the video memory address it draws from.
 * WAITS: no.
 */
void draw_tile_script(uint8_t item, uint8_t group)
{
    Script s = { 0, 0, 0 };
    uint16_t groups = overlay_word(OVERLAY_TILE_SCRIPTS);
    uint16_t scripts = overlay_word((uint16_t)(groups + (uint8_t)(group << 1)));

    s.at = overlay_word((uint16_t)(scripts + (uint8_t)(item << 1)));
    set_address(&s);
    run_script(&s);
}
