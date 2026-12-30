/*
 * video.h: the picture, as the rest of the game sets it (docs/rondo/native/FRAME.md section 5).
 *
 * The original wrote its video controller and colour encoder through ports; the game now keeps what those held as its own
 * state and sends it to the engine once a picture, in video_draw():
 *   the map        the background's map, a grid of entries (a tile and a palette) at the width and height the game sets;
 *                  what changed goes to npce_map_write
 *   the tiles      the game's pattern store, 2,048 tiles of 16 words, planar; a sprite cell is four tiles on from a multiple
 *                  of four; what changed goes to npce_tiles_write for the layer's 8 x 8 tiles and the sprites' 16 x 16 cells
 *   the palette    512 colours, 9 bits each, npce_palette_write
 *   the sprites    the list of at most 64 the original's table held, npce_sprites_set
 *   the screen     its width and pixel clock from the screen mode, its height, whether the layer and sprites are on
 *   the scroll     the background's scroll and the frame's raster bands (raster.c), npce_layer_set and npce_lines
 * Each function names the routine of the record it stands for.
 */
#ifndef RONDO_VIDEO_H
#define RONDO_VIDEO_H

#include <stdbool.h>
#include <stdint.h>

#include "npce/npce.h"
#include "data/data.h"
#include "data/video_tables.h"

/* A box of the picture: x0 and y0 its first dot, x1 and y1 past its last. */
typedef struct PictureBox {
    int x0, y0, x1, y1;
} PictureBox;

#define TILE_WORDS 16u                  /* a tile: 8 x 8 texels, planar, 16 words */
#define CELL_TILES 4u                   /* a sprite cell: 16 x 16 texels, four tiles */
#define TILE_COUNT 2048u                /* the pattern store's tiles */
#define SPRITE_LIST_MAX 64
#define SPRITE_LIST_WIDE 320            /* a wide picture's list (view.h): it shows more than the screen the 64 were for */
#define PALETTE_COLOURS 512
#define PIXEL_BLANK_TILE 0x0110         /* the tile ClearScreenState writes over the whole map */

void video_init(void);                  /* once, at init: the engine's tile sets and map */
void video_draw(void);                  /* in draw: everything above, from the state below */
void video_reset(void);                 /* the state as at power-on: map, tiles, palette and sprite list zero */
void video_state_loaded(void);          /* a save state was loaded into the state below: all of it sent again (development aid) */

/* ---- the map ---- */
/* The shapes the game sets the map to (ex_scrsiz): each has its own grid, keyed by column and row. */
typedef enum MapShape {
    MAP_SHAPE_START,                    /* 32 columns by 32 rows: as the card starts */
    MAP_SHAPE_TITLE,                    /* 128 by 32: the title */
    MAP_SHAPE_BOARD,                    /* 64 by 64: every screen after the boot mode, the stages' terrain among them */
    MAP_SHAPES
} MapShape;
/* The map's shape. The entries are carried in order along the rows, so a map written for one shape shows cut up at another, as the
   console's did. */
void map_shape_set(MapShape shape);
/* The whole map, every entry of the shape now, set to `entry`. */
void map_clear(npce_map_entry entry);
/* The place `count` entries on along the rows (a row's end goes on at the next row's start). */
MapPlace map_place_after(MapPlace place, unsigned count);
/* A map entry from the two bytes the original's data holds one in: an attribute byte (the palette in its high nibble, bits 8 to 11
   of the tile in its low) and the tile's low byte. */
npce_map_entry map_entry_of(uint8_t attribute, uint8_t tile);
/* A map entry of tile `tile` (0 to 4095) and palette `palette` (0 to 15). */
static inline npce_map_entry map_entry(unsigned tile, unsigned palette)
{
    npce_map_entry e;

    e.tile = (uint16_t)tile;
    e.palette = (uint8_t)palette;
    return e;
}
void map_put(unsigned column, unsigned row, npce_map_entry entry);
/* `count` entries from the place, along the row and on into the next rows. */
void map_put_row(unsigned column, unsigned row, const npce_map_entry *entries, unsigned count);
void map_fill(unsigned column, unsigned row, npce_map_entry entry, unsigned count);
npce_map_entry map_get(unsigned column, unsigned row);

/* ---- the tiles ---- */
/* `count` words from word `word` of tile `tile`, on into the tiles after it (`word` may pass 15 as well). */
void tile_words_put(unsigned tile, unsigned word, const uint16_t *words, unsigned count);
void tile_words_fill(unsigned tile, unsigned word, uint16_t value, unsigned count);
uint16_t tile_word(unsigned tile, unsigned word);

/* `count` words copied, in order, from a place among the tiles to another. */
void tile_words_copy(TileWord from, TileWord to, unsigned count);
/* `count` map entries copied, in order along the rows, from one place to another. */
void map_copy(MapPlace from, MapPlace to, unsigned count);
/* A copy list's step: `count` words copied in order from its source to its destination, each side a tile word or a map entry by its
   own address (a map entry moves as the word the original held it in: tile in bits 0 to 11, palette in 12 to 15). */
void copy_step_words(const CopyStep *step, unsigned count);

/* ---- the VRAM lists of the scene overlays (vram_list.c) ---- */
/*  00C5:169 VramListRun: runs a list as the game holds it (data/vram_list.h). */
void vram_pieces_run(VramPieceList list);

/* ---- the palette ---- */
void palette_write(uint16_t first, uint16_t count, const uint16_t *grb9);   /* the colour encoder's address and data */
void palette_read(uint16_t first, uint16_t count, uint16_t *out);       /* the shadow's colours */
/*  0251:4BF LoadPackedPalette: colours from `first` on from packed blocks: a count byte (the blocks less one), then
   for each block a byte of ninth bits (the top bit the first colour's) and eight colours' low bytes. */
void palette_load_packed(uint16_t first, const uint8_t *blocks);

/* ---- the sprite list ---- */
void sprites_clear(void);                               /* ex_satclr: the list empty */
/* ex_sprput: one more, if the list holds fewer than 64. The sprite's `tiles` is the game's cells. */
void sprite_put(npce_sprite sprite);
/* Where the ones put from now on stand. */
typedef enum SpriteStands {
    STANDS_IN_ROOM,                     /* in the room's level, as he does */
    STANDS_FAR,                         /* in the scenery far behind it, which has a pace of its own */
    STANDS_ON_SCREEN                    /* on the screen, not in the room: the status bar */
} SpriteStands;
void sprites_put_where(SpriteStands where);
/* The frame's list as it stands, and its length (for the lockstep record, system/dev_record.c). */
unsigned sprite_list_read(const npce_sprite **list);

/* ---- the display ---- */
/* The display: on, the picture shows the layer and the sprites; off, it is all the border colour. It turns off with
   display_off and stays off; it comes on when the game's display delay (g.display_delay) runs out. */
/* @routine 0043:2D4 ResetDisplayControl: scroll zero, no raster effect, the display on in 4 frames. */
void display_reset(void);
/* The display off from this picture on (WaitVblankDisplayOff; the wait for the blank is the caller's, a state). */
void display_off(void);
/* The display on or off now: a recorded run's keyframe start (system/dev_keyframe.c), a development aid. */
void display_set(bool on);
/* A frame of the game's logic begins (system/frame.c; not an update a wait takes): the display delay counted down, and the
   display on as it runs out. */
void display_delay_count(void);
/* The screen's mode: 0 the 256-wide timing, 1 the wide one (zVideoMode); ex_scrmod's size is the mode's width. */
void screen_mode_set(uint8_t mode);
void screen_rows_set(unsigned lines);                   /* the display height in lines */

/* ---- the frame ---- */
/* @routine 0043:177 FrameInterrupt (its video half): the screen timing, the raster effect and the first band's scroll,
   for the picture this update's logic builds. Called by frame_start. */
void video_frame_start(void);

/* ---- raster splits (raster.c) ---- */
/* @routine 0043:3FC RasterStart: the bands this frame's effect uses are copied from the game's scroll. Called by
   video_frame_start. */
void bands_copy_start(uint8_t effect);

/* ---- a room of a joined map drawn into the composed picture (video/compose.h, world/world.c) ---- */
/* How scenery is laid over what is already in the picture, for a join between two rooms' art. Its places are the level's dots. */
typedef struct Blend {
    bool map_goes_on;                   /* where it has no piece the room's own map goes on; else what is there stays */
    bool backdrop;                      /* where its texel is 0 the room's backdrop colour is drawn; else what is there stays */
    int16_t fade_from, fade_to;         /* none of it at `fade_from` and all of it at `fade_to`, by the console's kind of dither between them;
                                           the same number: no fade */
    bool fade_down;                     /* the fade goes down the lines, not along the dots */
    const int16_t *edge;                /* a ragged left edge: for each `edge_lines` lines from `edge_y` down, the first dot of it; NULL none */
    uint8_t edge_lines, edge_count;
    int16_t edge_y;
    const int16_t *crest;               /* a ragged top: for each `crest_dots` dots from `crest_x` on, the first line of it; NULL none */
    uint8_t crest_dots, crest_count;
    int16_t crest_x;
} Blend;

/* Where a background's map entry comes from: the entry at a column and a row of the map the source draws from. */
typedef npce_map_entry (*ComposeEntry)(const void *map, int column, int row);
/* `dx`, `dy`: the picture's first dot on the room's own screen. The background fills the box; its sprites come after every room's
   background, the first drawn in front. */
void video_room_background(PictureBox box, int dx, int dy);
/* Scenery past the room's edge, from the level itself: `entry` gives what stands at a place of it. `level_x`, `level_y`: the level's dot at the
   picture's first. `still`: every line moves with the level; else the room's bands keep their pace, and where `piece` says the scenery has
   none, the room's map goes on. `blend`: laid over the picture instead of filling the box. */
void video_room_scenery(PictureBox box, int dx, int dy, int level_x, int level_y, bool still, ComposeEntry entry,
                        bool (*piece)(const void *scenery, int column, int row), const void *scenery, const Blend *blend);
/* Dots drawn over the scenery: `dots` the box's, row by row, each an entry of the room's palette; 0 where nothing is. */
void video_room_dots(PictureBox box, const uint16_t *dots);
#define SPRITE_COLOUR(palette, colour) (256u + (palette) * 16u + (colour))      /* the entry of a sprite palette's colour */
/* Those of its far scenery only inside `far`, where that scenery is seen. */
void video_room_sprites(int dx, int dy, PictureBox far);
/* What stands on the screen itself, the status bar, once more over what has been laid over it since: scenery that stands before the rooms. */
void video_screen_sprites(void);
void video_screen_sprites_keep(void);         /* the status bar's, when the player goes from a room into another */
void video_screen_sprites_bring(void);
/* The tiles the status bar's code writes are the player's: marked while it runs, and taken along to the next room. */
void video_shared_writing(bool on);
void video_shared_tiles_keep(void);
void video_shared_tiles_bring(void);
void video_bands_follow(void);
/* The window's shape as the frame about to be played is to have it (video/view.h). */
void video_view_latch(void);

#endif
