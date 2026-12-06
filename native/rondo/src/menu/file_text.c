/*
 * file_text.c: the menus' glyph text (the record's menu/glyph_text.c): a string of two-byte codes (the first byte the
 * code's high byte, a zero ending the string), each pair of glyphs drawn as one 24 by 16 dot picture of six tiles: the
 * glyph's dots from the card's font (or from a table for a few codes), merged into a buffer and written to the tiles,
 * and the map's tile numbers for them written under it. A string's first four bytes are the place of its map entries and
 * of its tiles.
 */
#include <stdint.h>

#include "data/file_menu_tables.h"
#include "data/menu_tables.h"
#include "menu/file_menu.h"
#include "npce/font.h"
#include "system/dev_state.h"
#include "video/video.h"

enum {
    FONT_DOTS = 12,                     /* the font's size the card was asked for (its size byte 1) */
    GLYPH_BYTES = 32,                   /* a glyph: 16 rows of two bytes, left half then right half */
    TILE_STEP = 6,                      /* a pair's six tiles */
    TILE_WORDS_PER_PLANE_PAIR = 8,      /* the rows of a tile's half */
    PAIR_SHIFT = 4,                     /* the second glyph is moved right four dots, so a pair is 12 + 12 dots wide */
    MAP_ROW_STEP = 3,                   /* a pair's three map entries a row */
    MAP_FIRST_ROW_BEHIND = 6,           /* the first row's tiles are the tile place's less 6, 5 and 4; the second's less 3, 2 and 1 */
    MAP_PALETTE = 0xF000,               /* the map entries' attribute: palette 15 */
    PLANE_HIGH = 0xFF00,                /* each row's word has its high byte full */
    CODE_TABLE = 0x9C,                  /* a code whose glyph the menu keeps itself */
    CODE_C9 = 0xC9,
    CODE_72 = 0x72,
    CODE_E0 = 0xE0,
    CODE_81 = 0x81,
    MAP_COUNT = 3
};

/* The two glyphs' buffer, one after the other: the first, then the second. */
static uint8_t buffer[2 * GLYPH_BYTES];
STATE_KEEP(buffer);

/* A glyph from the font into a buffer; a code the font does not hold leaves the buffer as the last glyph left it, as the
   card's font call did. */
static void font_glyph(unsigned code, uint8_t *into)
{
    uint8_t glyph[GLYPH_BYTES];

    if (npce_font_glyph(menu_font(FONT_DOTS), (uint16_t)code, glyph))
        for (unsigned i = 0; i < GLYPH_BYTES; i++)
            into[i] = glyph[i];
}

static void table_glyph(FileMenuGlyph which, uint8_t *into)
{
    const FileMenuGlyphDots *table = file_menu_glyph_table(which);

    for (unsigned i = 0; i < GLYPH_BYTES; i++)
        into[i] = table->rows[i / 2][i % 2];
}

/*
 * @routine 00C1:5CF WriteGlyphRows
 * @routine 00C1:5CA WriteGlyphRowsTwice
 * WHAT IT DOES: Writes eight rows of a tile from the glyph buffer at the offset: every other byte is a row's low byte, the
 * high byte full; twice, so the tile's second half has the same rows. The place moves on to the next tile.
 */
static void write_tile(TileWord *at, unsigned offset)
{
    uint16_t words[2 * TILE_WORDS_PER_PLANE_PAIR];

    for (unsigned half = 0; half < 2; half++)
        for (unsigned row = 0; row < TILE_WORDS_PER_PLANE_PAIR; row++)
            words[half * TILE_WORDS_PER_PLANE_PAIR + row] = (uint16_t)(PLANE_HIGH | buffer[offset + 2 * row]);
    tile_words_put(at->tile, at->word, words, 2 * TILE_WORDS_PER_PLANE_PAIR);
    at->tile++;
}

/*
 * @routine 00C1:4D5 DrawGlyphPair
 * @routine 00C1:228 IncrementTempWord
 * WHAT IT DOES: Draws the next two glyphs of the string as one tile group: each glyph's dots from the card's font (or from a
 * table for the codes $9C?? as a first glyph, and $9CC9, $9C72 and $E081 as a second; a zero byte in place of the second glyph
 * leaves it blank), the second shifted right four dots and merged over the first, then written to the tiles at the tile
 * place, which moves on by six tiles. `code` is the first glyph's code (its first byte high); `second` is the second glyph's code,
 * or 0 for the zero byte that stood in its place.
 */
static void draw_pair(unsigned code, unsigned second, TileWord *tile_place)
{
    TileWord at = *tile_place;

    if (code >> 8 == CODE_TABLE)
        table_glyph(GLYPH_FIRST, buffer);
    else
        font_glyph(code, buffer);
    if (second == 0) {
        for (unsigned i = 0; i < GLYPH_BYTES; i++)
            buffer[GLYPH_BYTES + i] = 0;
    } else {
        unsigned high = second >> 8;
        unsigned low = second & 0xFF;

        if (high == CODE_TABLE && low == CODE_C9)
            table_glyph(GLYPH_C9, buffer + GLYPH_BYTES);
        else if (high == CODE_TABLE && low == CODE_72)
            table_glyph(GLYPH_72, buffer + GLYPH_BYTES);
        else if (high == CODE_E0 && low == CODE_81)
            table_glyph(GLYPH_E081, buffer + GLYPH_BYTES);
        else
            font_glyph(high << 8 | low, buffer + GLYPH_BYTES);
    }
    /* Each row of the second glyph (two bytes, left then right) moves right by four dots; its left byte, which the
       original's loop reads at the byte before the pair, joins the first glyph's right byte. */
    for (int x = GLYPH_BYTES - 1; x >= 0; x -= 2) {
        uint8_t *left = buffer + GLYPH_BYTES + x - 1;
        uint8_t *right = buffer + GLYPH_BYTES + x;

        for (unsigned shifts = 0; shifts < PAIR_SHIFT; shifts++) {
            unsigned carry = *left & 1;

            *left = (uint8_t)(*left >> 1);
            *right = (uint8_t)((*right >> 1) | (carry << 7));
        }
        buffer[x] |= *left;
    }
    write_tile(&at, 0x00);
    write_tile(&at, 0x01);
    write_tile(&at, 0x21);
    write_tile(&at, 0x10);
    write_tile(&at, 0x11);
    write_tile(&at, 0x31);
    tile_place->tile += TILE_STEP;
}

/*
 * @routine 00C1:660 WriteGlyphMapRows
 * WHAT IT DOES: Writes the map entries of a glyph group: three tile numbers at the map place (which then moves on three columns) and,
 * under it, in the next row, three more. The tile numbers are the tile place's tile (already moved on) less 6, 5 and 4 for the first
 * row and less 3, 2 and 1 for the second, in palette 15.
 */
static void write_map_rows(MapPlace *map_at, const TileWord *tile_place)
{
    unsigned base = (MAP_PALETTE | tile_place->tile) & 0xFFFF;
    npce_map_entry entries[MAP_COUNT];

    for (unsigned i = 0; i < MAP_COUNT; i++)
        entries[i] = map_entry_from_word((uint16_t)(base - (MAP_FIRST_ROW_BEHIND - i)));
    map_put_row(map_at->column, map_at->row, entries, MAP_COUNT);
    for (unsigned i = 0; i < MAP_COUNT; i++)
        entries[i] = map_entry_from_word((uint16_t)(base - (MAP_COUNT - i)));
    map_put_row(map_at->column, map_at->row + 1, entries, MAP_COUNT);
    *map_at = map_place_after(*map_at, MAP_ROW_STEP);
}

/*
 * @routine 00C1:4AC DrawGlyphText
 * WHAT IT DOES: Draws a string of glyph pairs: the string's first four bytes are the map place and the tile place (each two
 * bytes, low first); then, until a zero byte, each pair of glyphs is drawn and its map entries written.
 * This is the walker of the byte strings other tables still hold (the title's stage select, menu_tables.h); the file menu's own
 * texts are FileMenuText records, drawn by menu_draw_file_text below with the same pair drawing.
 */
void menu_draw_glyph_text(const uint8_t *string)
{
    MapPlace map_at;
    TileWord tile_place;

    string = file_menu_glyph_text(string, &map_at, &tile_place);
    while (*string != 0) {
        unsigned first = (unsigned)(string[0] << 8 | string[1]);
        unsigned second = 0;

        string += 2;
        if (string[0] != 0) {
            second = (unsigned)(string[0] << 8 | string[1]);
            string += 2;
        }
        draw_pair(first, second, &tile_place);
        write_map_rows(&map_at, &tile_place);
    }
}

/*
 * @routine 00C1:4AC DrawGlyphText
 * WHAT IT DOES: The same for a text of the file menu as the tables give it (FileMenuText): the map place and the tile place, then
 * the glyph codes two at a time, each pair drawn and its map entries written; an odd last glyph has a blank second.
 */
void menu_draw_file_text(const FileMenuText *text)
{
    MapPlace map_at = text->map;
    TileWord tile_place = text->tile;

    for (unsigned i = 0; i < text->count; i += 2) {
        draw_pair(text->codes[i], i + 1 < text->count ? text->codes[i + 1] : 0, &tile_place);
        write_map_rows(&map_at, &tile_place);
    }
}
