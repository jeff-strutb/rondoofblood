/*
 * video.c: the game's video state and the picture it sends (FRAME.md section 5). Nothing here reads or writes a port:
 * the state is plain arrays, and video_draw() is the one place that calls the engine for the picture.
 */
#include <string.h>
#ifdef RONDO_DEV
#include <stdio.h>                      /* the VRAM check below, a development aid */
#include <stdlib.h>
#endif

#include "npce/npce.h"

#include "data/video_tables.h"
#include "system/dev_state.h"
#include "system/fault.h"
#include "system/state.h"
#include "video/compose.h"
#include "video/glow.h"
#include "video/raster.h"
#include "system/layers.h"
#include "video/video.h"
#include "video/view.h"
#include "world/place.h"
#include "world/world.h"

#define CELLS (TILE_COUNT / CELL_TILES)
#define DISPLAY_DELAY_FRAMES 4
#define DEFAULT_ROWS 240u               /* ex_scrmod's 30 rows of tiles */

/* The pattern store: a tile is its own 16 words; the array is keyed by the engine's tile number. */
typedef struct Tile {
    uint16_t word[TILE_WORDS];
} Tile;
static Tile tile_store[TILE_COUNT];
static uint8_t texel_dirty[TILE_COUNT];             /* the same, since the composed picture last unpacked it */
static bool shared_writing;             /* the status bar's code runs: what it writes is no room's */
static uint8_t shared_tile[TILE_COUNT];
static uint8_t tile_dirty[TILE_COUNT];              /* a tile's 16 words changed since the last picture (the words are the game's) */
/* The background map: one grid for each shape the game sets, keyed by (column, row); the shape now is the one shown and written. */
typedef struct MapSize { unsigned columns, rows; } MapSize;
static const MapSize map_sizes[MAP_SHAPES] = {
    [MAP_SHAPE_START] = { 32, 32 },     /* the card's start-up (ex_scrsiz 0) */
    [MAP_SHAPE_TITLE] = { 128, 32 },    /* the title's (ex_scrsiz 3) */
    [MAP_SHAPE_BOARD] = { 64, 64 },     /* every screen after the boot mode (ex_scrsiz 5) */
};
static npce_map_entry grid_start[32][32];
static npce_map_entry grid_title[32][128];
static npce_map_entry grid_board[64][64];
static uint8_t map_shape;                           /* a MapShape */
static uint8_t map_dirty;
static uint16_t palette[PALETTE_COLOURS];
static uint8_t palette_dirty;
static npce_sprite sprite_list[SPRITE_LIST_WIDE];
static unsigned sprite_count;
/* The list the picture shows: the one the last frame's logic built, taken as the frame starts, where the controller's DMA copied
   the sprite table from video memory at the blank (the frame interrupt sets VSYNC DMA after the sprite writer, 69:4277). The cells
   the list names are put in place by the list channels at the start of the frame that shows it (RunListChannels, before the logic),
   so list and cells agree on the screen as they did on the console. */
static npce_sprite sprite_shown_list[SPRITE_LIST_WIDE];
static unsigned sprite_shown_count;
/* Which of each list stand on the screen itself (the status bar), not in the room: they stay when the view leaves the room's camera. */
static uint8_t sprite_where[SPRITE_LIST_WIDE], sprite_shown_where[SPRITE_LIST_WIDE];     /* SpriteStands */
static SpriteStands putting_where;

/* The display: on, the picture shows the layer and the sprites; off, the whole picture is the border colour (palette entry 256).
   display_off turns it off and it stays off; it comes on when the game's display delay (g.display_delay) runs out (display_delay_count). */
static bool display_on;
static uint8_t mode;                    /* zVideoMode */
static unsigned rows = DEFAULT_ROWS;    /* the display's lines */

static npce_tiles tiles8;
static npce_tiles cells16;
static npce_map map;
static uint8_t map_remake;              /* the size changed: the engine's map is made again at the next picture */
STATE_KEEP(tile_store);
STATE_KEEP(grid_start);
STATE_KEEP(grid_title);
STATE_KEEP(grid_board);
STATE_KEEP(map_shape);
STATE_KEEP(palette);
STATE_KEEP(sprite_list);
STATE_KEEP(sprite_count);
STATE_KEEP(sprite_shown_list);
STATE_KEEP(sprite_shown_count);
STATE_KEEP(display_on);
STATE_KEEP(mode);
STATE_KEEP(rows);

/* The dots the picture shows past the original's screen on each side, by the window's shape. RONDO_DEV_MARGIN: a development aid, as many
   dots as it says whatever the window; "43 600:0 900:213" changes them at those frames, as a window pulled to another shape does. */
static int margin_shown(void)
{
    npce_display window = npce_display_info();
#ifdef RONDO_DEV
    const char *text = getenv("RONDO_DEV_MARGIN");

    if (text) {
        static int frames;
        char *rest;
        int dots = (int)strtol(text, &rest, 10);

        frames++;
        while (*rest != '\0') {
            int from = (int)strtol(rest, &rest, 10), then = *rest == ':' ? (int)strtol(rest + 1, &rest, 10) : dots;

            if (*rest != '\0' && *rest != ' ')
                break;
            if (frames >= from)
                dots = then;
        }
        return dots < 0 ? 0 : dots > view_margin() ? view_margin() : dots;
    }
#endif
    if (!window.width || !window.height)        /* no window: pictures written headless */
        return view_margin_shown(VIEW_WINDOW_WIDE, VIEW_WINDOW_HIGH);
    return view_margin_shown(window.width, window.height);
}

void video_init(void)
{
    tiles8 = npce_tiles_create(8, TILE_COUNT, 1);
    cells16 = npce_tiles_create(16, CELLS, 1);
    video_reset();
}

/* The state as the original's RAM and video memory were at power-on: all zero (the map, the tiles, the palette, the sprites). */
void video_reset(void)
{
    memset(grid_start, 0, sizeof grid_start);
    memset(grid_title, 0, sizeof grid_title);
    memset(grid_board, 0, sizeof grid_board);
    map_shape = MAP_SHAPE_START;
    map_remake = 1;
    memset(tile_store, 0, sizeof tile_store);
    memset(palette, 0, sizeof palette);
    memset(tile_dirty, 1, sizeof tile_dirty);
    memset(texel_dirty, 1, sizeof texel_dirty);
    map_dirty = 1;
    palette_dirty = 1;
    sprite_count = 0;
    sprite_shown_count = 0;
    display_on = false;
    mode = 0;
    rows = DEFAULT_ROWS;
}

/* A save state was loaded (development aid, system/dev_state.c): every tile, the map (made again at its size) and the colours
   are sent at the next picture, and the sprites name this run's cells. */
void video_state_loaded(void)
{
    memset(tile_dirty, 1, sizeof tile_dirty);
    memset(texel_dirty, 1, sizeof texel_dirty);
    map_remake = 1;
    map_dirty = 1;
    palette_dirty = 1;
    for (unsigned i = 0; i < SPRITE_LIST_WIDE; i++) {
        sprite_list[i].tiles = cells16;
        sprite_shown_list[i].tiles = cells16;
    }
}

/* ---- the map ---- */

/* The cell at a place of the grid of shape `shape`; the place must lie inside that shape (its columns and rows). */
static npce_map_entry *grid_cell(unsigned shape, unsigned column, unsigned row)
{
    switch (shape) {
    case MAP_SHAPE_START: return &grid_start[row][column];
    case MAP_SHAPE_TITLE: return &grid_title[row][column];
    default: return &grid_board[row][column];
    }
}

/* The cell at a place of the map now. A column or row outside the shape is a fault (column or row 0), naming the routine: every
   caller's place is inside it (the columns and rows come from the tables the generator checked, from constants, or from the scroll
   kept to the map's size). */
static npce_map_entry *map_cell(const char *routine, unsigned column, unsigned row)
{
    const MapSize *size = &map_sizes[map_shape];

    column = fault_index(routine, "map column", column, size->columns);
    row = fault_index(routine, "map row", row, size->rows);
    return grid_cell(map_shape, column, row);
}

/*
 * ex_scrsiz: the map's shape. The controller keeps its entries where they are and reads them at the new width, so a map written for
 * one shape shows cut up at another: the entries are carried over in raster order, row by row; those the new shape has more of
 * are zero (as video memory was at power-on).
 */
void map_shape_set(MapShape shape)
{
    const MapSize *from = &map_sizes[map_shape], *to;
    unsigned fc = 0, fr = 0, tc = 0, tr = 0;

    if (shape >= MAP_SHAPES) {          /* a fault: the shape stays */
        fault("map_shape_set", "map shape", (unsigned)shape, MAP_SHAPES);
        return;
    }
    to = &map_sizes[shape];
    if (shape == map_shape)
        return;
    while (tr < to->rows) {
        *grid_cell(shape, tc, tr) = fr < from->rows ? *grid_cell(map_shape, fc, fr) : (npce_map_entry){ 0 };
        if (++fc == from->columns) {
            fc = 0;
            fr++;
        }
        if (++tc == to->columns) {
            tc = 0;
            tr++;
        }
    }
    map_shape = (uint8_t)shape;
    map_remake = 1;
    map_dirty = 1;
}

/* The place `count` entries on along the rows (a row's end goes on at the next row's start). */
MapPlace map_place_after(MapPlace place, unsigned count)
{
    unsigned columns = map_sizes[map_shape].columns;
    unsigned column = place.column + count;
    MapPlace p = { column % columns, place.row + column / columns };

    return p;
}

npce_map_entry map_entry_of(uint8_t attribute, uint8_t tile)
{
    npce_map_entry e;

    e.tile = (uint16_t)((attribute & 0x0Fu) << 8 | tile);
    e.palette = (uint8_t)(attribute >> 4);
    return e;
}

void map_put(unsigned column, unsigned row, npce_map_entry entry)
{
    *map_cell("map_put", column, row) = entry;
    level_entry_changed(column, row, entry);
    map_dirty = 1;
}

void map_put_row(unsigned column, unsigned row, const npce_map_entry *entries, unsigned count)
{
    MapPlace at = { column, row };

    for (unsigned i = 0; i < count; i++) {
        *map_cell("map_put_row", at.column, at.row) = entries[i];
        level_entry_changed(at.column, at.row, entries[i]);
        at = map_place_after(at, 1);
    }
    map_dirty = 1;
}

void map_fill(unsigned column, unsigned row, npce_map_entry entry, unsigned count)
{
    MapPlace at = { column, row };

    for (unsigned i = 0; i < count; i++) {
        *map_cell("map_fill", at.column, at.row) = entry;
        level_entry_changed(at.column, at.row, entry);
        at = map_place_after(at, 1);
    }
    map_dirty = 1;
}

void map_clear(npce_map_entry entry)
{
    const MapSize *size = &map_sizes[map_shape];

    for (unsigned r = 0; r < size->rows; r++)
        for (unsigned c = 0; c < size->columns; c++)
            *grid_cell(map_shape, c, r) = entry;
    map_dirty = 1;
}

npce_map_entry map_get(unsigned column, unsigned row)
{
    return *map_cell("map_get", column, row);
}

/* ---- the tiles ---- */

/* The word `word` of the tiles from tile `tile` on (`word` may pass 15, on into the next tiles): the tile must be inside the store
   (TILE_COUNT tiles); one past it is a fault, naming the routine, and the word is tile 0's. */
static uint16_t *store_word(const char *routine, unsigned tile, unsigned word)
{
    unsigned t = fault_index(routine, "tile", tile + word / TILE_WORDS, TILE_COUNT);

    return &tile_store[t].word[word % TILE_WORDS];
}

static void tile_changed(unsigned tile, unsigned word)
{
    unsigned t = tile + word / TILE_WORDS;

    if (shared_writing)
        shared_tile[t < TILE_COUNT ? t : 0] = 1;
    texel_dirty[t < TILE_COUNT ? t : 0] = 1;
    tile_dirty[t < TILE_COUNT ? t : 0] = 1;         /* a tile past the store was a fault in store_word, which wrote tile 0 */
}

/*
 * @routine 0046:361 SelectVramWriteAddress, with the writes to the video controller's data port that follow it: the words
 * @routine 024F:37D SetVramAddresses
 * @routine 05BF:68F SetVramAddressesLong
 * written one after another from word `word` of tile `tile`.
 */
void tile_words_put(unsigned tile, unsigned word, const uint16_t *words, unsigned count)
{
    for (unsigned i = 0; i < count; i++) {
        *store_word("tile_words_put", tile, word + i) = words[i];
        tile_changed(tile, word + i);
    }
}

void tile_words_fill(unsigned tile, unsigned word, uint16_t value, unsigned count)
{
    for (unsigned i = 0; i < count; i++) {
        *store_word("tile_words_fill", tile, word + i) = value;
        tile_changed(tile, word + i);
    }
}

/*
 * @routine 0046:35D SelectVramReadAddress, with the read of the video controller's data port that follows it: the word
 * `word` of tile `tile`.
 */
uint16_t tile_word(unsigned tile, unsigned word)
{
    return *store_word("tile_word", tile, word);
}

void tile_words_copy(TileWord from, TileWord to, unsigned count)
{
    for (unsigned i = 0; i < count; i++) {
        uint16_t word = tile_word(from.tile, from.word + i);

        tile_words_put(to.tile, to.word + i, &word, 1);
    }
}

void map_copy(MapPlace from, MapPlace to, unsigned count)
{
    for (unsigned i = 0; i < count; i++) {
        MapPlace f = map_place_after(from, i);
        MapPlace t = map_place_after(to, i);

        map_put(t.column, t.row, map_get(f.column, f.row));
    }
}

void copy_step_words(const CopyStep *step, unsigned count)
{
    if (step->from_tiles && step->to_tiles) {
        tile_words_copy(step->tile_from, step->tile_to, count);
        return;
    }
    if (!step->from_tiles && !step->to_tiles) {
        map_copy(step->map_from, step->map_to, count);
        return;
    }
    /* A step with one side tile words and the other map entries does not exist: tablegen vram.c tg_check_copy_step makes a step with one
       side from $1000 up (pattern words) a copy of pattern words on both sides, and fails on any other that crosses. One is a fault,
       and copies nothing. */
    fault("copy_step_words", "copy step crossing the map and the tile store (words)", count, 0);
}

/* ---- the palette ---- */

void palette_write(uint16_t first, uint16_t count, const uint16_t *grb9)
{
    /* every caller's run ends inside the 512 colours, from its own data: system/reset.c (colours 0 and $100), stage_effects.c (colour_index
       checks, gen data proof in its comment; 0..255, $180..$1FF and 0..511 constants), menu/effects.c (palette_place keeps its runs inside),
       menu/title.c (palettes 0 to 3 of 16), raster_more.c ($101 + 15). A run past the end is a fault, and is cut at the palette's end. */
    if ((unsigned)first + count > PALETTE_COLOURS) {
        fault("palette_write", "palette colour run end", (unsigned)first + count, PALETTE_COLOURS);
        count = first < PALETTE_COLOURS ? (uint16_t)(PALETTE_COLOURS - first) : 0;
    }
    for (uint16_t i = 0; i < count; i++)
        palette[first + i] = grb9[i] & 0x1FFu;
    palette_dirty = 1;
}

void palette_read(uint16_t first, uint16_t count, uint16_t *out)
{
    if ((unsigned)first + count > PALETTE_COLOURS) {    /* a fault: the colours past the palette's end read as 0 */
        uint16_t inside = first < PALETTE_COLOURS ? (uint16_t)(PALETTE_COLOURS - first) : 0;

        fault("palette_read", "palette colour run end", (unsigned)first + count, PALETTE_COLOURS);
        for (uint16_t i = inside; i < count; i++)
            out[i] = 0;
        count = inside;
    }
    for (uint16_t i = 0; i < count; i++)
        out[i] = palette[first + i];
}

/* ---- the sprite list ---- */

void sprites_clear(void)
{
    sprite_count = 0;
}

void sprites_put_where(SpriteStands where)
{
    putting_where = where;
}

void sprite_put(npce_sprite sprite)
{
    if (sprite_count < (view_margin() != 0 ? SPRITE_LIST_WIDE : SPRITE_LIST_MAX)) {
        sprite.tiles = cells16;
        sprite_where[sprite_count] = (uint8_t)putting_where;
        sprite_list[sprite_count++] = sprite;
    }
}

unsigned sprite_list_read(const npce_sprite **list)
{
    *list = sprite_list;
    return sprite_count;
}

/* ---- the display ---- */

/*
 * @routine 0043:2D4 ResetDisplayControl
 * WHAT IT DOES: Sets up the display to come on: scroll zero, no raster effect, and the display on in four frames.
 */
void display_reset(void)
{
    g.scroll_x[0] = scroll_with_px(g.scroll_x[0], 0);            /* ScrollXLo, ScrollXHi, ScrollYLo, ScrollYHi: entry 0's pixels (the fractions stay) */
    g.scroll_y[0] = scroll_with_px(g.scroll_y[0], 0);
    g.raster_effect = 0;
    g.display_delay = DISPLAY_DELAY_FRAMES;
}

/* The display off, from this picture until the game's next display delay runs out (the game sets one as the new scene is
   ready), and no raster effect now.
   @routine 0043:3D8 WaitVblankDisplayOff */
void display_off(void)
{
    g.raster_effect_now = 0;
    display_on = false;
    split_plan_begin(0, 0);
}

void display_set(bool on)
{
    display_on = on;
}

/* A frame of the game's logic begins: the display delay counts it, and the display is off while the delay runs and comes on
   as it runs out. The delay counts the game's frames, not the updates a wait inside one takes, so a scene still loading
   across a wait stays hidden. */
void display_delay_count(void)
{
    if (g.display_delay != 0) {
        g.display_delay--;
        display_on = g.display_delay == 0;
    }
}

void screen_mode_set(uint8_t m)
{
    /* every caller passes 0 (system/reset.c:35, system/start.c:57: the only two calls in src/), the tables hold SCREEN_MODES = 2 */
    if (m >= SCREEN_MODES) {            /* a fault: the mode stays */
        fault("screen_mode_set", "screen mode", m, SCREEN_MODES);
        return;
    }
    mode = m;
}

void screen_rows_set(unsigned lines)
{
    rows = lines;
}

/*
 * @routine 0043:177 FrameInterrupt (its video half, FrameInterrupt's full_frame in src/rondo/system/interrupt.c:148)
 * WHAT IT DOES: At the start of a frame: the screen's timing for its mode, this frame's raster effect and the bands it
 * uses, and the game's scroll entry 0 as the first band.
 */
void video_view_latch(void)
{
    view_shown_set(margin_shown());
}

void video_frame_start(void)
{
    g.raster_effect_now = g.raster_effect;
    if (g.raster_effect_now != 0) {
        g.raster_line = g.raster_arg;
        bands_copy_start(g.raster_effect_now);
    }
    g.band_x[0] = g.scroll_x[0];
    g.band_y[0] = g.scroll_y[0];
    split_plan_begin(g.raster_effect_now, g.raster_line);
    memcpy(sprite_shown_list, sprite_list, sprite_count * sizeof sprite_list[0]);    /* the sprite table's DMA at the blank */
    memcpy(sprite_shown_where, sprite_where, sizeof sprite_where);
    sprite_shown_count = sprite_count;
}

/* ---- the picture ---- */

static void send_tiles(void)
{
    unsigned t = 0;

    while (t < TILE_COUNT) {
        unsigned first, c0, c1;

        if (!tile_dirty[t]) {
            t++;
            continue;
        }
        first = t;
        while (t < TILE_COUNT && tile_dirty[t])
            tile_dirty[t++] = 0;
        npce_tiles_write(tiles8, first, &tile_store[first], t - first, NPCE_TILES_PLANAR);
        c0 = first / CELL_TILES;
        c1 = (t + CELL_TILES - 1) / CELL_TILES;
        npce_tiles_write(cells16, c0, &tile_store[c0 * CELL_TILES], c1 - c0, NPCE_TILES_PLANAR);
    }
}

#ifdef RONDO_DEV
/* A development aid, off unless RONDO_DEV_VRAMCHECK names a frame: at that picture, which tiles the drawn sprites and the visible
   map entries point at, and whether those tiles hold anything; and which palettes hold colours. Not part of the game. */
static bool tile_blank(unsigned tile)
{
    for (unsigned w = 0; w < TILE_WORDS; w++) {
        if (tile_store[tile % TILE_COUNT].word[w] != 0)
            return false;
    }
    return true;
}

static void dev_vram_check(void)
{
    static long frame;
    static long wanted = -2;
    unsigned blank_entries = 0, entries = 0, shown = 0;

    if (wanted == -2) {
        const char *text = getenv("RONDO_DEV_VRAMCHECK");

        wanted = text ? strtol(text, NULL, 10) : -1;
    }
    if (wanted < 0 || frame++ != wanted)
        return;
    fprintf(stderr, "vramcheck: frame %ld, mode %u, map %ux%u, scroll %u,%u, display %s, %u sprites\n", frame - 1,
            (unsigned)mode, map_sizes[map_shape].columns, map_sizes[map_shape].rows, (unsigned)(scroll_px(g.band_x[0]) & 0x3FF), (unsigned)(scroll_px(g.band_y[0]) & 0x1FF),
            display_on ? "on" : "off", sprite_count);
    for (unsigned s = 0; s < sprite_count; s++) {
        const npce_sprite *sp = &sprite_list[s];
        unsigned cols = sp->width / 16u, cell_rows = sp->height / 16u, blank = 0, cells = 0;

        for (unsigned r = 0; r < cell_rows; r++) {
            for (unsigned c = 0; c < cols; c++) {
                unsigned cell = (unsigned)sp->cell + c + (cols <= 2 ? 2u : cols) * r;
                bool empty = true;

                for (unsigned t = 0; t < CELL_TILES; t++)
                    empty = empty && tile_blank(cell * CELL_TILES + t);
                blank += empty;
                cells++;
            }
        }
        fprintf(stderr, "vramcheck: sprite %u at %d,%d size %ux%u cell %03X (tile %03X) palette %u: %u of %u cells blank\n", s,
                (int)sp->x, (int)sp->y, (unsigned)sp->width, (unsigned)sp->height, (unsigned)sp->cell,
                (unsigned)sp->cell * CELL_TILES, (unsigned)sp->palette, blank, cells);
    }
    {
        unsigned columns_now = map_sizes[map_shape].columns, rows_now = map_sizes[map_shape].rows;
        unsigned x0 = (scroll_px(g.band_x[0]) & 0x3FF) / 8u, y0 = (scroll_px(g.band_y[0]) & 0x1FF) / 8u;

        for (unsigned r = 0; r < 30u; r++) {
            for (unsigned c = 0; c < 33u; c++) {
                npce_map_entry e = *grid_cell(map_shape, (x0 + c) % columns_now, (y0 + r) % rows_now);

                entries++;
                if (tile_blank(e.tile)) {
                    blank_entries++;
                    if (shown < 24) {
                        fprintf(stderr, "vramcheck: map row %u col %u tile %03X palette %u: blank tile\n", r, c, (unsigned)e.tile,
                                (unsigned)e.palette);
                        shown++;
                    }
                }
            }
        }
        fprintf(stderr, "vramcheck: visible map entries %u, on blank tiles %u\n", entries, blank_entries);
    }
    {                                            /* the draw order the sprites are written by */
        uint8_t order[SPRITE_ORDER_ENTRIES];
        bool ok = sprite_draw_order(g.raster_stage, order);

        fprintf(stderr, "vramcheck: raster stage %02X, order %s:", g.raster_stage, ok ? "found" : "none");
        for (unsigned i = 0; ok && i < SPRITE_ORDER_ENTRIES; i++)
            fprintf(stderr, " %02X", order[i]);
        fprintf(stderr, "\n");
    }
    for (unsigned o = 0; o < OBJECT_SLOTS; o++)  /* the object slots in use, for a compare with the original's */
        if (g.objects[o].kind != 0 || g.objects[o].frame != 0)
            fprintf(stderr, "vramcheck: slot %02X kind %02X state %02X set %02X frame %02X parts %02X x %04X y %04X\n", o, g.objects[o].kind,
                    g.objects[o].state, g.objects[o].sprite_set, g.objects[o].frame, g.objects[o].sprite_attr * 0u + sprite_frame_parts(g.objects[o].sprite_set, g.objects[o].frame),
                    (unsigned)(g.objects[o].x >> 8) & 0xFFFFu, (unsigned)(g.objects[o].y >> 8) & 0xFFFFu);
    if (getenv("RONDO_DEV_DUMP")) {              /* the colours themselves, for a compare with the original's */
        char path[512];
        FILE *f;

        snprintf(path, sizeof path, "%s/palette.bin", getenv("RONDO_DEV_DUMP"));
        if ((f = fopen(path, "wb"))) { fwrite(palette, sizeof palette[0], PALETTE_COLOURS, f); fclose(f); }
        snprintf(path, sizeof path, "%s/map.txt", getenv("RONDO_DEV_DUMP"));
        if ((f = fopen(path, "w"))) {
            fprintf(f, "%u %u\n", map_sizes[map_shape].columns, map_sizes[map_shape].rows);
            for (unsigned r = 0; r < map_sizes[map_shape].rows; r++)
                for (unsigned c = 0; c < map_sizes[map_shape].columns; c++)
                    fprintf(f, "%u %u\n", grid_cell(map_shape, c, r)->tile, grid_cell(map_shape, c, r)->palette);
            fclose(f);
        }
        snprintf(path, sizeof path, "%s/tiles.bin", getenv("RONDO_DEV_DUMP"));
        if ((f = fopen(path, "wb"))) { fwrite(tile_store, sizeof tile_store[0], TILE_COUNT, f); fclose(f); }
        snprintf(path, sizeof path, "%s/sprites.txt", getenv("RONDO_DEV_DUMP"));
        if ((f = fopen(path, "w"))) {
            for (unsigned i = 0; i < sprite_count; i++)
                fprintf(f, "%d %d %u %u %u %u %u %u %u\n", (int)sprite_list[i].x, (int)sprite_list[i].y, sprite_list[i].width, sprite_list[i].height,
                        sprite_list[i].cell, sprite_list[i].palette, sprite_list[i].in_front, sprite_list[i].hflip, sprite_list[i].vflip);
            fclose(f);
        }
    }
    for (unsigned p = 0; p < PALETTE_COLOURS / 16u; p++) {
        unsigned set = 0;

        for (unsigned i = 1; i < 16u; i++)
            set += palette[p * 16u + i] != 0;
        fprintf(stderr, "vramcheck: palette %u: %u of 15 colours set\n", p, set);
    }
    {
        unsigned written = 0;

        for (unsigned t = 0; t < TILE_COUNT; t++)
            written += !tile_blank(t);
        fprintf(stderr, "vramcheck: tiles holding something: %u of %u\n", written, TILE_COUNT);
    }
}

/* RONDO_DEV_COMPOSE: the original's picture put together in memory too, to compare the two ways dot for dot. */
static bool dev_composed(void)
{
    return getenv("RONDO_DEV_COMPOSE") != NULL;
}
#else
static void dev_vram_check(void) {}
static bool dev_composed(void) { return false; }
#endif

/* ---- the picture put together in memory (compose.h) ---- */

static ComposeTiles texels;             /* the store unpacked, tile by tile as it changes */
static npce_image composed[VIEW_MARGIN_MAX + 1];       /* by the picture's margin, each made when a window first has that shape */
static int composed_height[VIEW_MARGIN_MAX + 1];

static npce_map_entry map_entry_around(const void *unused, int column, int row)
{
    const MapSize *size = &map_sizes[map_shape];

    (void)unused;
    return *grid_cell(map_shape, (unsigned)column & (size->columns - 1u), (unsigned)row & (size->rows - 1u));
}

/* The same for a line that shows the level: its columns and rows are the level's. */
static npce_map_entry map_entry_of_level(const void *unused, int column, int row)
{
    (void)unused;
    return level_entry_now(column, row);
}

/* The composed picture shown: a full-colour image in the layer's place, and no sprites. */
static void send_composed(int width, int height)
{
    unsigned size = (unsigned)(width - VIEW_SCREEN_WIDTH) / 2u;
    npce_layer layer;

    if (composed_height[size] != height) {
        composed[size] = npce_image_create((uint32_t)width, (uint32_t)height, NPCE_IMAGE_RGBA);
        composed_height[size] = height;
    }
    npce_image_write(composed[size], compose_picture());
    memset(&layer, 0, sizeof layer);
    layer.enabled = 1;
    layer.image = composed[size];
    npce_layer_set(0, &layer);
    npce_sprites_show(0, 0);
}

/* The room's lines, for the drawing that follows: the dot of the level at the left of the room's own screen where the line shows the level,
   and the map's own where it does not. Each band of the screen has its own place in the level. */
typedef struct RoomLine {
    int x, y;
    bool of_level;
} RoomLine;

static RoomLine room_lines[PICTURE_HEIGHT_MAX];
static bool sprites_shown[PICTURE_HEIGHT_MAX];

static void room_lines_find(void)
{
    static int map_x[PICTURE_HEIGHT_MAX], map_y[PICTURE_HEIGHT_MAX];
    int across = (int)map_sizes[map_shape].columns * 8, down = (int)map_sizes[map_shape].rows * 8;

    split_plan_lines(PICTURE_HEIGHT_MAX, map_x, map_y, sprites_shown);
    for (int y = 0; y < PICTURE_HEIGHT_MAX; y++) {
        RoomLine *line = &room_lines[y];
        int level_x, level_y;

        *line = (RoomLine){ map_x[y], map_y[y] % down, false };
        if (view_margin() != 0 && layers_line_goes_on(line->y) && level_dot_of_map((map_x[y] + VIEW_SCREEN_WIDTH / 2) % across, line->y, &level_x, &level_y))
            *line = (RoomLine){ world_level_x(level_x) - VIEW_SCREEN_WIDTH / 2, level_y, true };
        else if (world_level_x(scroll_level_x(0)) < across / 2)
            line->x = (line->x + across / 2) % across - across / 2;     /* a slower band, by the level's own start and to the left of it */
    }
}

static uint32_t colours_now[PALETTE_COLOURS];

/* The room's tiles unpacked and its colours as they show, for the drawing that follows. */
static void composed_art(void)
{
    for (unsigned t = 0; t < TILE_COUNT; t++) {
        if (texel_dirty[t]) {
            compose_tile_unpack(tile_store[t].word, texels.texel[t]);
            texel_dirty[t] = 0;
        }
    }
    for (unsigned i = 0; i < PALETTE_COLOURS; i++)
        colours_now[i] = glow_colour(i, palette[i]);
}

/* What scenery's entries are read through: the scenery where it has a piece, and the room's background elsewhere. */
typedef struct SceneryOver {
    ComposeEntry entry;
    bool (*piece)(const void *scenery, int column, int row);
    const void *scenery;
    bool blends;
} SceneryOver;

static npce_map_entry scenery_or(ComposeEntry background, const SceneryOver *over, int column, int row)
{
    if (over->piece(over->scenery, column, row))
        return over->entry(over->scenery, column, row);
    if (over->blends)
        return (npce_map_entry){ .tile = COMPOSE_NOTHING };
    return background(NULL, column, row);
}

static npce_map_entry scenery_over_map(const void *over, int column, int row)
{
    return scenery_or(map_entry_around, over, column, row);
}

static npce_map_entry scenery_over_level(const void *over, int column, int row)
{
    return scenery_or(map_entry_of_level, over, column, row);
}

void video_room_scenery(PictureBox box, int dx, int dy, int level_x, int level_y, bool still, ComposeEntry entry,
                        bool (*piece)(const void *scenery, int column, int row), const void *scenery, const Blend *blend)
{
    static ComposeLine lines[PICTURE_HEIGHT_MAX];
    SceneryOver over = { entry, piece, scenery, blend && !blend->map_goes_on };

    composed_art();
    room_lines_find();
    for (int y = 0; y < PICTURE_HEIGHT_MAX; y++) {
        int own = y + dy;

        lines[y] = (ComposeLine){ level_x, level_y + y, scenery_over_level, true };
        if (still || own < 0 || own >= PICTURE_HEIGHT_MAX)
            continue;
        lines[y].x = room_lines[own].x + dx;                    /* a band may have a pace of its own */
        lines[y].y = room_lines[own].y;
        if (!room_lines[own].of_level)
            lines[y].entry = scenery_over_map;
    }
    compose_background(box, lines, &over, &texels, colours_now, blend, level_x, level_y);
}

void video_room_dots(PictureBox box, const uint16_t *dots)
{
    composed_art();
    compose_dots(box, dots, colours_now);
}

void video_room_background(PictureBox box, int dx, int dy)
{
    static ComposeLine lines[PICTURE_HEIGHT_MAX];

    composed_art();
    room_lines_find();
    for (int y = 0; y < PICTURE_HEIGHT_MAX; y++) {
        int own = y + dy;               /* the room's own screen's line at the picture's line y */

        if (own < 0 || own >= PICTURE_HEIGHT_MAX) {     /* past the room's screen, up or down a high room: the level goes on from its edge */
            int edge = own < 0 ? 0 : PICTURE_HEIGHT_MAX - 1;

            lines[y] = (ComposeLine){ room_lines[edge].x + dx, room_lines[edge].y + own - edge, map_entry_of_level, room_lines[edge].of_level };
        } else {
            lines[y] = (ComposeLine){ room_lines[own].x + dx, room_lines[own].y, room_lines[own].of_level ? map_entry_of_level : map_entry_around, true };
        }
    }
    compose_background(box, lines, NULL, &texels, colours_now, NULL, 0, 0);
}

/* The status bar goes with him from the room he leaves to the one he comes into. */
static npce_sprite bar_kept[SPRITE_LIST_WIDE];
static unsigned bar_kept_count;

void video_screen_sprites_keep(void)
{
    bar_kept_count = 0;
    for (unsigned i = 0; i < sprite_shown_count; i++)
        if (sprite_shown_where[i] == STANDS_ON_SCREEN)
            bar_kept[bar_kept_count++] = sprite_shown_list[i];
}

void video_screen_sprites_bring(void)
{
    for (unsigned i = 0; i < sprite_shown_count; i++)
        if (sprite_shown_where[i] == STANDS_ON_SCREEN)
            return;                     /* it has its own */
    for (unsigned i = 0; i < bar_kept_count && sprite_shown_count < SPRITE_LIST_WIDE; i++) {
        sprite_shown_where[sprite_shown_count] = STANDS_ON_SCREEN;
        sprite_shown_list[sprite_shown_count++] = bar_kept[i];
    }
}

void video_screen_sprites(void)
{
    const PictureBox all = { 0, 0, VIEW_SCREEN_WIDTH + 2 * view_shown(), PICTURE_HEIGHT_MAX };

    composed_art();
    for (unsigned i = 0; i < sprite_shown_count; i++)
        if (sprite_shown_where[i] == STANDS_ON_SCREEN)
            compose_sprite(&sprite_shown_list[i], view_shown(), 0, (const uint16_t (*)[TILE_WORDS])(const void *)tile_store, colours_now,
                           sprites_shown, all);
}

void video_room_sprites(int dx, int dy, PictureBox far)
{
    bool shown[PICTURE_HEIGHT_MAX];
    int margin = view_shown();
    const PictureBox all = { 0, 0, VIEW_SCREEN_WIDTH + 2 * margin, PICTURE_HEIGHT_MAX };
    int map_x[PICTURE_HEIGHT_MAX], map_y[PICTURE_HEIGHT_MAX];

    composed_art();
    split_plan_lines(PICTURE_HEIGHT_MAX, map_x, map_y, sprites_shown);
    for (int y = 0; y < PICTURE_HEIGHT_MAX; y++)
        shown[y] = y + dy < 0 || y + dy >= PICTURE_HEIGHT_MAX || sprites_shown[y + dy];     /* past the room's screen nothing hides them */
    for (unsigned i = 0; i < sprite_shown_count; i++) {
        bool on_screen = sprite_shown_where[i] == STANDS_ON_SCREEN;

        compose_sprite(&sprite_shown_list[i], on_screen ? margin : -dx, on_screen ? 0 : -dy, (const uint16_t (*)[TILE_WORDS])(const void *)tile_store,
                       colours_now, on_screen ? sprites_shown : shown, sprite_shown_where[i] == STANDS_FAR ? far : all);
    }
}

/* ---- the tiles and colours of the player's own things and the status bar, the same in every room ---- */

static Tile shared_store[TILE_COUNT];
static const uint16_t shared_palette[] = { SPRITE_COLOUR(0, 0), SPRITE_COLOUR(2, 0) };  /* his, and the status bar's, which flashes */
#define SHARED_PALETTES (sizeof shared_palette / sizeof shared_palette[0])
static uint16_t shared_colours[SHARED_PALETTES][16];

void video_shared_writing(bool on)
{
    shared_writing = on;
}

void video_shared_tiles_keep(void)
{
    memcpy(shared_store, tile_store, sizeof shared_store);
    for (unsigned i = 0; i < SHARED_PALETTES; i++)
        memcpy(shared_colours[i], &palette[shared_palette[i]], sizeof shared_colours[i]);
}

void video_shared_tiles_bring(void)
{
    for (unsigned t = 0; t < TILE_COUNT; t++)
        if (shared_tile[t])
            tile_words_put(t, 0, shared_store[t].word, TILE_WORDS);
    for (unsigned i = 0; i < SHARED_PALETTES; i++)
        memcpy(&palette[shared_palette[i]], shared_colours[i], sizeof shared_colours[i]);
}

/* The bands take the scroll as it stands, as the frame's start gives them (scroll_speeds_from_bands and the columns due go by the
   difference of the two). */
void video_bands_follow(void)
{
    if (g.raster_effect != 0)
        bands_copy_start(g.raster_effect);
    g.band_x[0] = g.scroll_x[0];
    g.band_y[0] = g.scroll_y[0];
}

static void draw_composed(int height)
{
    int margin = view_shown(), width = VIEW_SCREEN_WIDTH + 2 * margin;

    compose_begin(width, height, 0xFF000000u);
    if (world_joined()) {
        world_draw(height);
    } else {
        video_room_background((PictureBox){ 0, 0, width, height }, -margin, 0);
        video_room_sprites(-margin, 0, (PictureBox){ 0, 0, width, height });
    }
    send_composed(width, height);
}

void video_draw(void)
{
    npce_screen screen;
    npce_layer layer;
    ScreenSetup setup = screen_setup(mode);
    bool joined = world_joined();       /* else the original's own picture */
    int shown = joined ? view_shown() : 0;

    dev_vram_check();

    memset(&screen, 0, sizeof screen);
    screen.width = (int32_t)setup.width + 2 * shown;
    screen.height = (int32_t)rows;
    screen.pixel_width = (uint8_t)(setup.pixel_clock == PIXEL_CLOCK_256 ? NPCE_PIXEL_256
                                   : setup.pixel_clock == PIXEL_CLOCK_341 ? NPCE_PIXEL_341 : NPCE_PIXEL_512);
    screen.blank = !display_on;
    npce_screen_set(&screen);

    if (joined || dev_composed()) {
        if (display_on)
            draw_composed((int)rows);
        npce_palette_write(0, PALETTE_COLOURS, palette);        /* the border's colour */
        palette_dirty = 1;
        return;
    }
    if (palette_dirty) {
        npce_palette_write(0, PALETTE_COLOURS, palette);
        palette_dirty = 0;
    }
    send_tiles();
    if (map_remake) {
        map = npce_map_create(map_sizes[map_shape].columns, map_sizes[map_shape].rows);
        map_remake = 0;
    }
    if (map_dirty) {
        /* The picture's form of the grid is the grid itself: every entry's tile is one of the engine's (0 to TILE_COUNT - 1). The data
           gives no tile number with bit 11 (tablegen gen_camera.c, vram.c classify), so one here is a writer's fault, shown as tile 0. */
        static npce_map_entry shown[64 * 64];
        const MapSize *size = &map_sizes[map_shape];

        for (unsigned r = 0; r < size->rows; r++) {
            for (unsigned c = 0; c < size->columns; c++) {
                npce_map_entry e = *grid_cell(map_shape, c, r);

                e.tile = (uint16_t)fault_index("video_draw", "map entry tile", e.tile, TILE_COUNT);
                shown[r * size->columns + c] = e;
            }
        }
        npce_map_write(map, 0, 0, size->columns, size->rows, shown);
        map_dirty = 0;
    }

    memset(&layer, 0, sizeof layer);
    layer.enabled = display_on;
    layer.tiles = tiles8;
    layer.map = map;
    layer.scroll_x = (int32_t)(scroll_px(g.band_x[0]) & 0x3FF);
    layer.scroll_y = (int32_t)(scroll_px(g.band_y[0]) & 0x1FF);
    npce_layer_set(0, &layer);
    split_plan_send();

    npce_sprites_set(0, sprite_shown_list, sprite_shown_count);
    npce_sprites_show(0, display_on);
}

/* What of this is a room's own (world/place.h). */
void video_place_parts(void)
{
    place_part(&tile_store, sizeof tile_store);
    place_part(&tile_dirty, sizeof tile_dirty);
    place_part(&texels, sizeof texels);
    place_part(&texel_dirty, sizeof texel_dirty);
    place_part(&grid_board, sizeof grid_board);
    place_part(&palette, sizeof palette);
    place_part(&sprite_list, sizeof sprite_list);
    place_part(&sprite_count, sizeof sprite_count);
    place_part(&sprite_shown_list, sizeof sprite_shown_list);
    place_part(&sprite_shown_count, sizeof sprite_shown_count);
    place_part(&sprite_where, sizeof sprite_where);
    place_part(&sprite_shown_where, sizeof sprite_shown_where);
}
