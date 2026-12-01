/*
 * video.h: the picture, as the rest of the game sets it (docs/rondo/native/FRAME.md section 5).
 *
 * The original wrote its video controller and colour encoder through ports; the game now keeps what those held as its own
 * state and sends it to the engine once a picture, in video_draw():
 *   video memory   an array of 32,768 words in the original's layout (the background map from word 0, the tiles from
 *                  the tiles after the map, the sprite cells above), written and read by word address; what changed goes to
 *                  npce_tiles_write and npce_map_write_pce
 *   the palette    512 colours, 9 bits each, npce_palette_write
 *   the sprites    the list of at most 64 the original's table held, npce_sprites_set
 *   the screen     its width and pixel width from the screen mode, its height, whether the display is on
 *   the scroll     the background's scroll and the frame's raster bands (raster.c), npce_layer_set and npce_lines
 * Each function names the routine of the record it stands for.
 */
#ifndef RONDO_VIDEO_H
#define RONDO_VIDEO_H

#include <stdbool.h>
#include <stdint.h>

#define VRAM_WORDS (32u * 1024u)
#define MAP_COLUMNS 64u                 /* the background map, 64 x 64 words from word 0 (ClearScreenState fills it) */
#define MAP_ROWS 64u
#define MAP_WORDS (MAP_COLUMNS * MAP_ROWS)
#define SPRITE_LIST_MAX 64
#define PALETTE_COLOURS 512
#define PIXEL_BLANK_TILE 0x0110         /* the tile ClearScreenState writes over the whole map */

void video_init(void);                  /* once, at init: the engine's tile sets and map */
void video_draw(void);                  /* in draw: everything above, from the state below */
void video_reset(void);                 /* the state as at power-on: video memory, palette and sprite list zero */

/* ---- video memory ---- */
void vram_write(uint16_t address, const uint16_t *words, uint32_t count);   /* MAWR and the words written to VWR */
void vram_fill(uint16_t address, uint16_t word, uint32_t count);            /* the same word written count times */
uint16_t vram_read(uint16_t address);                                       /* MARR and a read of VRR: the game's own copy */

/* ---- the VRAM lists of the scene overlays (vram_list.c) ---- */
/*  00C5:169 VramListRun: runs the list of entries at `list` (bytes in the scene's windows) until its end. */
void vram_list_run(const uint8_t *list);
/*  00C5:151 VramListFromIndex: runs list `number` of `table` (a table of words, each the address of a list in the
   scene's windows). */
/* As vram_list_run, with the entries' source addresses resolved by `resolve` (the entry's bank byte as the list gives it, its
   source address) where they are not in the game's banks: the scene code that holds its own tables passes its own. */
typedef const uint8_t *(*VramResolve)(uint8_t bank, uint16_t address);
void vram_list_run_with(const uint8_t *list, VramResolve resolve);
/* The default resolver, for a scene's own to fall back on. */
const uint8_t *vram_source_in_banks(uint8_t bank, uint16_t address);
void vram_list_from_table(const uint8_t *table, uint8_t number);

/* ---- the palette ---- */
void palette_write(uint16_t first, uint16_t count, const uint16_t *grb9);   /* the colour encoder's address and data */
void palette_read(uint16_t first, uint16_t count, uint16_t *out);       /* the shadow's colours */
/* ex_scrsiz: the map's size code (0 32 x 32, 1 64 x 32, 4 32 x 64, 5 64 x 64...): the map words are read at that width. */
void screen_size_set(uint8_t code);
/*  0251:4BF LoadPackedPalette: colours from `first` on from packed blocks: a count byte (the blocks less one), then
   for each block a byte of ninth bits (the top bit the first colour's) and eight colours' low bytes. */
void palette_load_packed(uint16_t first, const uint8_t *blocks);

/* ---- the sprite list ---- */
typedef struct SpriteWords {            /* one entry of the original's table, as its four words */
    uint16_t y, x, pattern, attributes;
} SpriteWords;
void satb_clear(void);                                  /* ex_satclr: the list empty */
void satb_put(const SpriteWords *sprite);               /* ex_sprput: one more, if the list holds fewer than 64 */
unsigned satb_count(void);

/* ---- the display ---- */
/* The VDC's control byte the game wants: bit 7 background on, bit 6 sprites on, bit 3 the blank interrupt (no meaning). */
uint8_t display_control(void);
void display_control_set(uint8_t control);
/* @routine 0043:2D4 ResetDisplayControl: control $C8, scroll zero, no raster effect, the delay 4 updates. */
void display_reset(void);
/* The display turned off now: what WaitVblankDisplayOff did before its wait (the wait itself is the caller's, a state). */
void display_off(void);
/* The screen's mode: 0 the 256-wide timing, 1 the wide one (zVideoMode); ex_scrmod's size is the mode's width. */
void screen_mode_set(uint8_t mode);
uint8_t screen_mode(void);
void screen_rows_set(unsigned lines);                   /* the display height in lines (VDW + 1) */

/* ---- the frame ---- */
/* @routine 0043:177 FrameInterrupt (its video half): the screen timing, the raster effect, the display's delay and the
   first band's scroll, for the picture this update's logic builds. Called by frame_start. */
void video_frame_start(void);

/* ---- raster splits (raster.c) ---- */
/* @routine 0043:3FC RasterStart: the bands this frame's effect uses are copied from the game's scroll. Called by
   video_frame_start. */
void bands_copy_start(uint8_t effect);

#endif
