/*
 * video.c: the game's video state and the picture it sends (FRAME.md section 5). Nothing here reads or writes a port:
 * the state is plain arrays, and video_draw() is the one place that calls the engine for the picture.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "npce/npce.h"
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

#include "data/video_tables.h"
#include "system/dev_state.h"
#include "system/state.h"
#include "video/raster.h"
#include "video/video.h"

#define CELL_WORDS (CELL_TILES * TILE_WORDS)   /* a sprite cell, 16 x 16 texels */
#define STORE_WORDS (TILE_COUNT * TILE_WORDS)
#define CELLS (TILE_COUNT / CELL_TILES)
#define DISPLAY_DELAY_FRAMES 4
#define DEFAULT_ROWS 240u               /* ex_scrmod's 30 rows of tiles */
#define MAP_SIZE_START 32u              /* the card's start-up sets the 32 x 32 map (ex_scrsiz 0) */

static uint16_t tile_store[STORE_WORDS];            /* the pattern store: the tiles' words, in tile order */
static uint8_t tile_dirty[TILE_COUNT];              /* a tile's 16 words changed since the last picture (the words are the game's) */
static npce_map_entry map_store[MAP_ENTRIES];       /* the map's entries along the rows at the width now */
static uint8_t map_dirty;
static uint16_t palette[PALETTE_COLOURS];
static uint8_t palette_dirty;
static npce_sprite sprite_list[SPRITE_LIST_MAX];
static unsigned sprite_count;
/* The list the picture shows: the one the last frame's logic built, taken as the frame starts, where the controller's DMA copied
   the sprite table from video memory at the blank (the frame interrupt sets VSYNC DMA after the sprite writer, 69:4277). The cells
   the list names are put in place by the list channels at the start of the frame that shows it (RunListChannels, before the logic),
   so list and cells agree on the screen as they did on the console. */
static npce_sprite sprite_shown_list[SPRITE_LIST_MAX];
static unsigned sprite_shown_count;

static bool background_wanted;          /* whether the game wants the layer shown */
static bool sprites_wanted;             /* and the sprites */
static bool background_shown;           /* what this frame's picture shows: the wanted, with the display delay applied */
static bool sprites_shown;
static uint8_t mode;                    /* zVideoMode */
static unsigned rows = DEFAULT_ROWS;    /* the display's lines */

static npce_tiles tiles8;
static npce_tiles cells16;
static npce_map map;
static unsigned columns_now;            /* the background map's size now (ex_scrsiz) */
static unsigned rows_now;
static uint8_t map_remake;              /* the size changed: the engine's map is made again at the next picture */
STATE_KEEP(tile_store);
STATE_KEEP(map_store);
STATE_KEEP(palette);
STATE_KEEP(sprite_list);
STATE_KEEP(sprite_count);
STATE_KEEP(sprite_shown_list);
STATE_KEEP(sprite_shown_count);
STATE_KEEP(background_wanted);
STATE_KEEP(sprites_wanted);
STATE_KEEP(background_shown);
STATE_KEEP(sprites_shown);
STATE_KEEP(mode);
STATE_KEEP(rows);
STATE_KEEP(columns_now);
STATE_KEEP(rows_now);

void video_init(void)
{
    tiles8 = npce_tiles_create(8, TILE_COUNT, 1);
    cells16 = npce_tiles_create(16, CELLS, 1);
    video_reset();
}

/* The state as the original's RAM and video memory were at power-on: all zero (the map, the tiles, the palette, the sprites). */
void video_reset(void)
{
    columns_now = 0;
    rows_now = 0;
    memset(map_store, 0, sizeof map_store);
    memset(tile_store, 0, sizeof tile_store);
    memset(palette, 0, sizeof palette);
    memset(tile_dirty, 1, sizeof tile_dirty);
    map_dirty = 1;
    palette_dirty = 1;
    sprite_count = 0;
    sprite_shown_count = 0;
    background_wanted = false;
    sprites_wanted = false;
    background_shown = false;
    sprites_shown = false;
    mode = 0;
    rows = DEFAULT_ROWS;
    map_size_set(MAP_SIZE_START, MAP_SIZE_START);
}

/* A save state was loaded (development aid, system/dev_state.c): every tile, the map (made again at its size) and the colours
   are sent at the next picture, and the sprites name this run's cells. */
void video_state_loaded(void)
{
    memset(tile_dirty, 1, sizeof tile_dirty);
    map_remake = 1;
    map_dirty = 1;
    palette_dirty = 1;
    for (unsigned i = 0; i < SPRITE_LIST_MAX; i++) {
        sprite_list[i].tiles = cells16;
        sprite_shown_list[i].tiles = cells16;
    }
}

/* ---- the map ---- */

unsigned map_columns(void)
{
    return columns_now;
}

unsigned map_rows(void)
{
    return rows_now;
}

/*
 * ex_scrsiz: the map's size (32, 64 or 128 columns, 32 or 64 rows). The entries stay where they are along the rows, so they
 * are read at the new width: a map written for one size shows cut up at another.
 */
void map_size_set(unsigned columns, unsigned lines)
{
    if (columns != columns_now || lines != rows_now) {
        columns_now = columns;
        rows_now = lines;
        map_remake = 1;
        map_dirty = 1;
    }
}

MapPlace map_place_after(MapPlace place, unsigned count)
{
    unsigned entry = place.row * columns_now + place.column + count;
    MapPlace p = { entry % columns_now, entry / columns_now };

    return p;
}

npce_map_entry map_entry_of(uint8_t attribute, uint8_t tile)
{
    npce_map_entry e;

    e.tile = (uint16_t)((attribute & 0x0Fu) << 8 | tile);
    e.palette = (uint8_t)(attribute >> 4);
    return e;
}

/* A development aid (RONDO_DEV_MAPWATCH=index): who writes one map entry, by caller address. */
static void map_watch(unsigned index, npce_map_entry e, void *caller)
{
    static long watched = -2;

    if (watched == -2) {
        const char *text = getenv("RONDO_DEV_MAPWATCH");

        watched = text ? strtol(text, NULL, 0) : -1;
    }
    if ((long)index == watched)
#ifdef __APPLE__
        fprintf(stderr, "mapwatch: entry %u tile %03X palette %X from %p load %p\n", index, e.tile, e.palette, caller,
                (const void *)_dyld_get_image_header(0));
#else
        fprintf(stderr, "mapwatch: entry %u tile %03X palette %X from %p\n", index, e.tile, e.palette, caller);
#endif
}

static unsigned map_index(unsigned column, unsigned row)
{
    return (row * columns_now + column) % MAP_ENTRIES;
}

void map_put(unsigned column, unsigned row, npce_map_entry entry)
{
    map_watch(map_index(column, row), entry, __builtin_return_address(0));
    map_store[map_index(column, row)] = entry;
    map_dirty = 1;
}

void map_put_row(unsigned column, unsigned row, const npce_map_entry *entries, unsigned count)
{
    unsigned first = row * columns_now + column;

    for (unsigned i = 0; i < count; i++) {
        map_watch((first + i) % MAP_ENTRIES, entries[i], __builtin_return_address(0));
        map_store[(first + i) % MAP_ENTRIES] = entries[i];
    }
    map_dirty = 1;
}

void map_fill(unsigned column, unsigned row, npce_map_entry entry, unsigned count)
{
    unsigned first = row * columns_now + column;

    for (unsigned i = 0; i < count; i++) {
        map_watch((first + i) % MAP_ENTRIES, entry, __builtin_return_address(0));
        map_store[(first + i) % MAP_ENTRIES] = entry;
    }
    map_dirty = 1;
}

npce_map_entry map_get(unsigned column, unsigned row)
{
    return map_store[map_index(column, row)];
}

/* ---- the tiles ---- */

/* The tiles `count` words from word `first_word` of the store touch are to be sent. */
static void tile_words_changed(unsigned first_word, unsigned count)
{
    unsigned first = first_word / TILE_WORDS;
    unsigned last = (first_word + count - 1u) / TILE_WORDS;

    if (last - first >= TILE_COUNT)
        last = first + TILE_COUNT - 1u;
    for (unsigned t = first; t <= last; t++)
        tile_dirty[t % TILE_COUNT] = 1;
}

/* A write that runs past the end of the store wraps, as the controller's address does. */
/*
 * @routine 0046:361 SelectVramWriteAddress, with the writes to the video controller's data port that follow it: the words
 * @routine 024F:37D SetVramAddresses
 * @routine 05BF:68F SetVramAddressesLong
 * written one after another from word `word` of tile `tile`.
 */
void tile_words_put(unsigned tile, unsigned word, const uint16_t *words, unsigned count)
{
    unsigned first = (tile * TILE_WORDS + word) % STORE_WORDS;

    for (unsigned i = 0; i < count; i++)
        tile_store[(first + i) % STORE_WORDS] = words[i];
    if (count != 0)
        tile_words_changed(first, count);
}

void tiles_put(unsigned first_tile, const uint16_t *words, unsigned tile_count)
{
    tile_words_put(first_tile, 0, words, tile_count * TILE_WORDS);
}

void tile_words_fill(unsigned tile, unsigned word, uint16_t value, unsigned count)
{
    unsigned first = (tile * TILE_WORDS + word) % STORE_WORDS;

    for (unsigned i = 0; i < count; i++)
        tile_store[(first + i) % STORE_WORDS] = value;
    if (count != 0)
        tile_words_changed(first, count);
}

/*
 * @routine 0046:35D SelectVramReadAddress, with the read of the video controller's data port that follows it: the word
 * `word` of tile `tile`.
 */
uint16_t tile_word(unsigned tile, unsigned word)
{
    return tile_store[(tile * TILE_WORDS + word) % STORE_WORDS];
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
    for (unsigned i = 0; i < count; i++) {
        uint16_t word;

        if (step->from_tiles) {
            word = tile_word(step->tile_from.tile, step->tile_from.word + i);
        } else {
            MapPlace f = map_place_after(step->map_from, i);

            word = map_entry_word(map_get(f.column, f.row));
        }
        if (step->to_tiles) {
            tile_words_put(step->tile_to.tile, step->tile_to.word + i, &word, 1);
        } else {
            MapPlace t = map_place_after(step->map_to, i);

            map_put(t.column, t.row, map_entry_from_word(word));
        }
    }
}

/* ---- the palette ---- */

void palette_write(uint16_t first, uint16_t count, const uint16_t *grb9)
{
    for (uint16_t i = 0; i < count && first + i < PALETTE_COLOURS; i++)
        palette[first + i] = grb9[i] & 0x1FFu;
    palette_dirty = 1;
}

void palette_read(uint16_t first, uint16_t count, uint16_t *out)
{
    for (uint16_t i = 0; i < count; i++)
        out[i] = palette[(first + i) % PALETTE_COLOURS];
}

/* ---- the sprite list ---- */

void sprites_clear(void)
{
    sprite_count = 0;
}

void sprite_put(npce_sprite sprite)
{
    if (sprite_count < SPRITE_LIST_MAX) {
        sprite.tiles = cells16;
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
 * WHAT IT DOES: Sets up the display to come on: the layer and the sprites are to be shown, scroll zero, no raster effect, and a four frame delay. Only the interrupt enable reached the
 * controller then; the frame turned the display on when the delay ran out.
 */
void display_reset(void)
{
    background_wanted = true;
    sprites_wanted = true;
    g.scroll_x[0] = scroll_with_px(g.scroll_x[0], 0);            /* ScrollXLo, ScrollXHi, ScrollYLo, ScrollYHi: entry 0's pixels (the fractions stay) */
    g.scroll_y[0] = scroll_with_px(g.scroll_y[0], 0);
    g.raster_effect = 0;
    g.display_delay = DISPLAY_DELAY_FRAMES;
}

/* What WaitVblankDisplayOff did once the blank came: the picture's layer and sprites off and no raster effect now,
   without changing what the game wants (background_wanted, sprites_wanted): the next frame's video turns them back on unless the display
   delay holds them off.
   @routine 0043:3D8 WaitVblankDisplayOff */
void display_off(void)
{
    g.raster_effect_now = 0;
    background_shown = false;
    sprites_shown = false;
    split_plan_begin(0, 0);
}

void screen_mode_set(uint8_t m)
{
    mode = m % SCREEN_MODES;
}

uint8_t screen_mode(void)
{
    return mode;
}

void screen_rows_set(unsigned lines)
{
    rows = lines;
}

/*
 * @routine 0043:3EE WriteVdcControl (the wanted layer and sprite enables reaching the screen)
 * @routine 0043:177 FrameInterrupt (its video half, FrameInterrupt's full_frame in src/rondo/system/interrupt.c:148)
 * WHAT IT DOES: At the start of a frame: the screen's timing for its mode, this frame's raster effect and the bands it
 * uses, the layer and sprites shown with the display delay counted down (they are off until it runs out), and the
 * game's scroll entry 0 as the first band.
 */
void video_frame_start(void)
{
    bool delayed = false;

    g.raster_effect_now = g.raster_effect;
    if (g.raster_effect_now != 0) {
        g.raster_line = g.raster_arg;
        bands_copy_start(g.raster_effect_now);
    }
    if (g.display_delay != 0) {
        g.display_delay--;
        delayed = g.display_delay != 0;
    }
    background_shown = background_wanted && !delayed;
    sprites_shown = sprites_wanted && !delayed;
    g.band_x[0] = g.scroll_x[0];
    g.band_y[0] = g.scroll_y[0];
    split_plan_begin(g.raster_effect_now, g.raster_line);
    memcpy(sprite_shown_list, sprite_list, sprite_count * sizeof sprite_list[0]);    /* the sprite table's DMA at the blank */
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
        npce_tiles_write(tiles8, first, &tile_store[first * TILE_WORDS], t - first, NPCE_TILES_PLANAR);
        c0 = first * TILE_WORDS / CELL_WORDS;
        c1 = (t * TILE_WORDS + CELL_WORDS - 1) / CELL_WORDS;
        npce_tiles_write(cells16, c0, &tile_store[c0 * CELL_WORDS], c1 - c0, NPCE_TILES_PLANAR);
    }
}

/* A development aid, off unless RONDO_DEV_VRAMCHECK names a frame: at that picture, which tiles the drawn sprites and the visible
   map entries point at, and whether those tiles hold anything; and which palettes hold colours. Not part of the game. */
static bool tile_blank(unsigned tile)
{
    for (unsigned w = 0; w < TILE_WORDS; w++) {
        if (tile_store[(tile % TILE_COUNT) * TILE_WORDS + w] != 0)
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
    fprintf(stderr, "vramcheck: frame %ld, mode %u, map %ux%u, scroll %u,%u, background %s, sprites %s, %u sprites\n", frame - 1,
            (unsigned)mode, columns_now, rows_now, (unsigned)(scroll_px(g.band_x[0]) & 0x3FF), (unsigned)(scroll_px(g.band_y[0]) & 0x1FF),
            background_shown ? "on" : "off", sprites_shown ? "on" : "off", sprite_count);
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
    if (columns_now != 0 && rows_now != 0) {
        unsigned x0 = (scroll_px(g.band_x[0]) & 0x3FF) / 8u, y0 = (scroll_px(g.band_y[0]) & 0x1FF) / 8u;

        for (unsigned r = 0; r < 30u; r++) {
            for (unsigned c = 0; c < 33u; c++) {
                unsigned at = ((y0 + r) % rows_now) * columns_now + (x0 + c) % columns_now;
                npce_map_entry e = map_store[at];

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
            fprintf(f, "%u %u\n", columns_now, rows_now);
            for (unsigned i = 0; i < columns_now * rows_now && i < MAP_ENTRIES; i++)
                fprintf(f, "%u %u\n", map_store[i].tile, map_store[i].palette);
            fclose(f);
        }
        snprintf(path, sizeof path, "%s/tiles.bin", getenv("RONDO_DEV_DUMP"));
        if ((f = fopen(path, "wb"))) { fwrite(tile_store, sizeof tile_store[0], STORE_WORDS, f); fclose(f); }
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

void video_draw(void)
{
    npce_screen screen;
    npce_layer layer;
    ScreenSetup setup = screen_setup(mode);

    dev_vram_check();

    memset(&screen, 0, sizeof screen);
    screen.width = (int32_t)setup.width;
    screen.height = (int32_t)rows;
    screen.pixel_width = (uint8_t)(setup.pixel_clock == PIXEL_CLOCK_256 ? NPCE_PIXEL_256
                                   : setup.pixel_clock == PIXEL_CLOCK_341 ? NPCE_PIXEL_341 : NPCE_PIXEL_512);
    npce_screen_set(&screen);

    if (palette_dirty) {
        npce_palette_write(0, PALETTE_COLOURS, palette);
        palette_dirty = 0;
    }
    send_tiles();
    if (map_remake) {
        map = npce_map_create(columns_now, rows_now);
        map_remake = 0;
    }
    if (map_dirty) {
        npce_map_write(map, 0, 0, columns_now, rows_now, map_store);
        map_dirty = 0;
    }

    memset(&layer, 0, sizeof layer);
    layer.enabled = background_shown;
    layer.tiles = tiles8;
    layer.map = map;
    layer.scroll_x = (int32_t)(scroll_px(g.band_x[0]) & 0x3FF);
    layer.scroll_y = (int32_t)(scroll_px(g.band_y[0]) & 0x1FF);
    npce_layer_set(0, &layer);
    split_plan_send();

    npce_sprites_set(0, sprite_shown_list, sprite_shown_count);
    npce_sprites_show(0, sprites_shown);
}

/*
 * @routine 0251:4BF LoadPackedPalette
 * @routine 00C5:580 LoadPackedPaletteB
 * @routine 0111:4CE LoadPackedPaletteC
 * WHAT IT DOES: Loads a packed palette: colours from `first` on, eight a block, each a low byte and one ninth bit taken
 * from the block's first byte, top bit first; the blocks are the count byte's value plus one.
 */
void palette_load_packed(uint16_t first, const uint8_t *blocks)
{
    unsigned count = (unsigned)blocks[0] + 1u;
    const uint8_t *block = blocks + 1;

    for (unsigned b = 0; b < count; b++, block += 9)
        for (unsigned i = 0; i < 8; i++) {
            uint16_t colour = (uint16_t)(block[1 + i] | ((block[0] >> (7 - i)) & 1u) << 8);
            uint16_t at = (uint16_t)((first + b * 8 + i) % PALETTE_COLOURS);

            palette_write(at, 1, &colour);
        }
}
