/*
 * video.c: the game's video state and the picture it sends (FRAME.md section 5). Nothing here reads or writes a port:
 * the state is plain arrays, and video_draw() is the one place that calls the engine for the picture.
 */
#include <string.h>

#include "npce/npce.h"
#include "data/video_tables.h"
#include "system/state.h"
#include "video/raster.h"
#include "video/video.h"

#define CELL_WORDS 64u                  /* a sprite cell, 16 x 16 texels */
#define TILE_WORDS 16u                  /* a background tile, 8 x 8 texels */
#define TILES (VRAM_WORDS / TILE_WORDS)
#define CELLS (VRAM_WORDS / CELL_WORDS)
#define MAP_FIRST_TILE_WORD MAP_WORDS   /* tiles from here up (the map lies below) */

#define CONTROL_BACKGROUND 0x80u
#define CONTROL_SPRITES 0x40u
#define CONTROL_WANTED_START 0xC8u      /* ResetDisplayControl: sprites and background on, the blank interrupt on */
#define DISPLAY_DELAY_FRAMES 4
#define DEFAULT_ROWS 240u               /* ex_scrmod's 30 rows of tiles */

static uint16_t vram[VRAM_WORDS];
static uint8_t tile_dirty[TILES];       /* a tile's 16 words changed since the last picture (the words are the game's) */
static uint8_t map_dirty;
static uint16_t palette[PALETTE_COLOURS];
static uint8_t palette_dirty;
static SpriteWords sprite_list[SPRITE_LIST_MAX];
static unsigned sprite_count;

static uint8_t control_wanted;          /* zVdcCrLo: what the game wants the display control to be */
static uint8_t control_shown;           /* what this frame's picture shows: the wanted, with the display delay applied */
static uint8_t mode;                    /* zVideoMode */
static unsigned rows = DEFAULT_ROWS;    /* the display's lines (VDW + 1) */

static npce_tiles tiles8;
static npce_tiles cells16;
static npce_map map;
static unsigned map_columns;            /* the background map's size now (ex_scrsiz): 32 x 32 until the game sets another */
static unsigned map_rows;
static uint8_t map_remake;              /* the size changed: the engine's map is made again at the next picture */

void video_init(void)
{
    tiles8 = npce_tiles_create(8, TILES, 1);
    cells16 = npce_tiles_create(16, CELLS, 1);
    video_reset();
}

/* The state as the original's RAM and video memory were at power-on: all zero. */
void video_reset(void)
{
    map_columns = 0;
    map_rows = 0;
    memset(vram, 0, sizeof vram);
    memset(palette, 0, sizeof palette);
    memset(tile_dirty, 1, sizeof tile_dirty);
    map_dirty = 1;
    palette_dirty = 1;
    sprite_count = 0;
    control_wanted = 0;
    control_shown = 0;
    mode = 0;
    rows = DEFAULT_ROWS;
    screen_size_set(0);                      /* the card's start-up sets the 32 x 32 map (ex_scrsiz 0) */
}

/* ---- video memory ---- */

static void mark_changed(uint16_t address, uint32_t count)
{
    uint32_t end = (uint32_t)address + count;
    uint32_t t;

    if (address < MAP_WORDS)
        map_dirty = 1;
    if (end > MAP_FIRST_TILE_WORD) {
        t = (address > MAP_FIRST_TILE_WORD ? address : MAP_FIRST_TILE_WORD) / TILE_WORDS;
        for (; t * TILE_WORDS < end && t < TILES; t++)
            tile_dirty[t] = 1;
    }
}

/*
 * @routine 0046:35D SelectVramWriteAddress, with the writes to the video controller's data port that follow it: the
 * words written one after another from `address`. A write that runs past the end of video memory wraps, as the
 * controller's address does.
 */
void vram_write(uint16_t address, const uint16_t *words, uint32_t count)
{
    for (uint32_t i = 0; i < count; i++)
        vram[(address + i) & (VRAM_WORDS - 1)] = words[i];
    if ((uint32_t)address + count <= VRAM_WORDS)
        mark_changed(address, count);
    else
        mark_changed(0, VRAM_WORDS);
}

void vram_fill(uint16_t address, uint16_t word, uint32_t count)
{
    for (uint32_t i = 0; i < count; i++)
        vram[(address + i) & (VRAM_WORDS - 1)] = word;
    if ((uint32_t)address + count <= VRAM_WORDS)
        mark_changed(address, count);
    else
        mark_changed(0, VRAM_WORDS);
}

/* The read side of the controller (MARR, VRR) is the game's own copy. */
uint16_t vram_read(uint16_t address)
{
    return vram[address & (VRAM_WORDS - 1)];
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

/*
 * ex_scrsiz: the size code the memory width register took: 0 32 x 32, 1 64 x 32, 2 and 3 128 x 32, 4 32 x 64, 5 64 x 64,
 * 6 and 7 128 x 64. The map words are read at that width, so a map written for one size shows cut up at another.
 */
void screen_size_set(uint8_t code)
{
    static const uint8_t columns[8] = { 32, 64, 128, 128, 32, 64, 128, 128 };
    static const uint8_t lines[8] = { 32, 32, 32, 32, 64, 64, 64, 64 };

    if (columns[code & 7u] != map_columns || lines[code & 7u] != map_rows) {
        map_columns = columns[code & 7u];
        map_rows = lines[code & 7u];
        map_remake = 1;
        map_dirty = 1;
    }
}

/* ---- the sprite list ---- */

void satb_clear(void)
{
    sprite_count = 0;
}

void satb_put(const SpriteWords *sprite)
{
    if (sprite_count < SPRITE_LIST_MAX)
        sprite_list[sprite_count++] = *sprite;
}

unsigned satb_count(void)
{
    return sprite_count;
}

/* ---- the display ---- */

uint8_t display_control(void)
{
    return control_wanted;
}

void display_control_set(uint8_t control)
{
    control_wanted = control;
}

/*
 * @routine 0043:2D4 ResetDisplayControl
 * WHAT IT DOES: Sets up the display to come on: the game's control value becomes sprites and background on with the
 * blank interrupt enabled, scroll zero, no raster effect, and a four frame delay. Only the interrupt enable reached the
 * controller then; the frame turned the display on when the delay ran out.
 */
void display_reset(void)
{
    control_wanted = CONTROL_WANTED_START;
    g.scroll_x_lo[0] = 0;                    /* ScrollXLo, ScrollXHi, ScrollYLo, ScrollYHi: entry 0 */
    g.scroll_x_hi[0] = 0;
    g.scroll_y_lo[0] = 0;
    g.scroll_y_hi[0] = 0;
    g.raster_effect = 0;
    g.display_delay = DISPLAY_DELAY_FRAMES;
}

/* What WaitVblankDisplayOff did once the blank came: the picture's layer and sprites off and no raster effect now,
   without changing what the game wants (control_wanted): the next frame's video turns them back on unless the display
   delay holds them off. */
void display_off(void)
{
    g.raster_effect_now = 0;
    control_shown &= 0x3F;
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
 * @routine 0043:177 FrameInterrupt (its video half, FrameInterrupt's full_frame in src/rondo/system/interrupt.c:148)
 * WHAT IT DOES: At the start of a frame: the screen's timing for its mode, this frame's raster effect and the bands it
 * uses, the display control with the display delay counted down (the display is off until it runs out), and the
 * game's scroll entry 0 as the first band.
 */
void video_frame_start(void)
{
    uint8_t value = control_wanted;

    g.raster_effect_now = g.raster_effect;
    if (g.raster_effect_now != 0) {
        g.raster_line = g.raster_arg;
        bands_copy_start(g.raster_effect_now);
    }
    if (g.display_delay != 0) {
        g.display_delay--;
        if (g.display_delay != 0)
            value &= 0x3F;
    }
    control_shown = value;
    g.band_first[0] = g.scroll_x_frac[0];
    g.band_bgx_lo[0] = g.scroll_x_lo[0];
    g.band_bgx_hi[0] = g.scroll_x_hi[0];
    g.band_fourth[0] = g.scroll_y_frac[0];
    g.band_bgy_lo[0] = g.scroll_y_lo[0];
    g.band_bgy_hi[0] = g.scroll_y_hi[0];
    split_plan_begin(g.raster_effect_now, g.raster_line);
}

/* ---- the picture ---- */

static void send_tiles(void)
{
    unsigned t = MAP_FIRST_TILE_WORD / TILE_WORDS;

    while (t < TILES) {
        unsigned first, c0, c1;

        if (!tile_dirty[t]) {
            t++;
            continue;
        }
        first = t;
        while (t < TILES && tile_dirty[t])
            tile_dirty[t++] = 0;
        npce_tiles_write(tiles8, first, &vram[first * TILE_WORDS], t - first, NPCE_TILES_PLANAR);
        c0 = first * TILE_WORDS / CELL_WORDS;
        c1 = (t * TILE_WORDS + CELL_WORDS - 1) / CELL_WORDS;
        npce_tiles_write(cells16, c0, &vram[c0 * CELL_WORDS], c1 - c0, NPCE_TILES_PLANAR);
    }
}

/* One of the original's sprite table entries as the engine's: word 0 Y, 1 X, 2 the pattern, 3 the attributes. */
static npce_sprite sprite_of(const SpriteWords *w)
{
    npce_sprite s;
    unsigned wide_bit = (w->attributes >> 8) & 1u;
    unsigned height_code = (w->attributes >> 12) & 3u;

    memset(&s, 0, sizeof s);
    s.x = (int32_t)(w->x & 0x3FFu) - 32;
    s.y = (int32_t)(w->y & 0x3FFu) - 64;
    s.width = wide_bit ? 32 : 16;
    s.height = (uint16_t)(height_code == 0 ? 16 : height_code == 1 ? 32 : 64);
    s.tiles = cells16;
    s.cell = (uint16_t)((w->pattern >> 1) & 0x1FFu);   /* the pattern field counts 32-word halves: bit 0 is not part of the cell */
    s.palette = (uint8_t)(w->attributes & 0x0Fu);
    s.in_front = (w->attributes >> 7) & 1u;
    s.hflip = (w->attributes >> 11) & 1u;
    s.vflip = (w->attributes >> 15) & 1u;
    return s;
}

void video_draw(void)
{
    npce_screen screen;
    npce_layer layer;
    npce_sprite list[SPRITE_LIST_MAX];
    uint32_t hdr = screen_hdr(mode);
    unsigned encoder = screen_encoder_control(mode) ^ 0x04u;
    unsigned clock = encoder & 3u;

    memset(&screen, 0, sizeof screen);
    screen.width = (int32_t)(((hdr & 0x7Fu) + 1u) * 8u);
    screen.height = (int32_t)rows;
    screen.pixel_width = (uint8_t)(clock == 0 ? NPCE_PIXEL_256 : clock == 1 ? NPCE_PIXEL_341 : NPCE_PIXEL_512);
    npce_screen_set(&screen);

    if (palette_dirty) {
        npce_palette_write(0, PALETTE_COLOURS, palette);
        palette_dirty = 0;
    }
    send_tiles();
    if (map_remake) {
        map = npce_map_create(map_columns, map_rows);
        map_remake = 0;
    }
    if (map_dirty) {
        npce_map_write_pce(map, 0, 0, map_columns, map_rows, vram);
        map_dirty = 0;
    }

    memset(&layer, 0, sizeof layer);
    layer.enabled = (control_shown & CONTROL_BACKGROUND) != 0;
    layer.tiles = tiles8;
    layer.map = map;
    layer.scroll_x = (int32_t)((g.band_bgx_lo[0] | (g.band_bgx_hi[0] << 8)) & 0x3FF);
    layer.scroll_y = (int32_t)((g.band_bgy_lo[0] | (g.band_bgy_hi[0] << 8)) & 0x1FF);
    npce_layer_set(0, &layer);
    split_plan_send();

    for (unsigned i = 0; i < sprite_count; i++)
        list[i] = sprite_of(&sprite_list[i]);
    npce_sprites_set(0, list, sprite_count);
    npce_sprites_show(0, (control_shown & CONTROL_SPRITES) != 0);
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
