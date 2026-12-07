/*
 * video_tables.h: the resident kernel's tables of the screen's timing, read from the disc's bytes
 * (WriteScreenTiming, src/rondo/system/video.c:273; FrameInterrupt's colour encoder control, interrupt.c:148).
 * Written from the routines that read them, as every reader in data/ is.
 */
#ifndef RONDO_VIDEO_TABLES_H
#define RONDO_VIDEO_TABLES_H

#include <stdbool.h>
#include <stdint.h>

#include "npce/npce.h"
#include "data/data.h"
#include "data/video_places.h"

#define SCREEN_MODES 2          /* the timing tables hold a word for each of two modes */

/* ---- the screen's set-up by mode (WriteScreenTiming, FrameInterrupt's colour encoder control) ---- */
typedef enum PixelClock {
    PIXEL_CLOCK_256,
    PIXEL_CLOCK_341,
    PIXEL_CLOCK_512
} PixelClock;

typedef struct ScreenSetup {
    unsigned width;                 /* the display's width in pixels */
    PixelClock pixel_clock;
    unsigned lines;                 /* the display's height in lines: 0 here, the mode's table does not hold it */
} ScreenSetup;

/* The set-up of screen mode `mode` (< SCREEN_MODES): its width from the display table and its clock from the encoder table. */
ScreenSetup screen_setup(unsigned mode);

/* ---- where the original's tables put things in video memory ----
   A table names a place by the video memory word address the controller took. Which kind of place it is, a map entry or a word of
   a tile, is what the table is: the readers below return the typed place their table holds. */
#define SCREEN_MAP_COLUMNS 64           /* the map's width in every screen after the boot mode (ex_scrsiz 5, 64 x 64): the tables' map
                                           entries, counted along the rows, are places at this width */

/* A map entry from the word the original's data holds it in (the tile in bits 0 to 11, the palette in 12 to 15), and the word of an entry. */
npce_map_entry map_entry_from_word(uint16_t word);
uint16_t map_entry_word(npce_map_entry entry);

/* ---- the raster effects' tables (the resident kernel's, RasterEffect*, src/rondo/system/raster.c) ----
   Each many-band effect reads its steps (band, Y add, line) by the step it is at, from 1; a wave is a
   table of words by the wave's phase. data/video_data.h holds them; a step or word outside what the effect's code reads stops. */
#define RASTER_WAVE_WORDS 8u            /* a wave's phase: three bits */

/* A step of a many-band effect: the band the working band is built from, the Y add (a pixel count added to that band's 16-bit Y,
   wrapping at 16 bits; the original's tables hold it as a byte for some effects and a word for others, both added whole), and the line
   the band after it starts at. */
typedef struct RasterStep {
    uint8_t band;
    uint16_t y_add;
    uint8_t line;
} RasterStep;

/* The effect's step `step` (from 1 to the last step its code reads; outside them stops). Effect 7 shares effect 6's bands and lines. */
RasterStep raster_step_effect6(unsigned step);
RasterStep raster_step_effect7(unsigned step);
RasterStep raster_step_effect8(unsigned step);
RasterStep raster_step_effect12(unsigned step);
RasterStep raster_step_effect13(unsigned step);
RasterStep raster_step_effect16(unsigned step);
RasterStep raster_step_effect17(unsigned step);
RasterStep raster_step_effect30(unsigned step);
/* Effect 8's flicker mask by the frame count's bit 0. */
uint8_t raster_flicker_mask(unsigned bit);
/* Word `word` (< RASTER_WAVE_WORDS) of the water wave (effect 15) and the deep wave (effects 24, 26, 27). */
uint16_t raster_water_wave(unsigned word);
uint16_t raster_deep_wave(unsigned word);

/* ---- the list channels' lists of copies (RunListChannel, src/rondo/system/list_channels.c) ----
   A kind 3 channel steps a list of copies inside video memory. Each entry is a step; the channel keeps `place` (a 16-bit value only
   data/ understands) and takes the entry at it, then goes on at `next`. */
typedef enum CopyStepKind {
    COPY_STEP_END,                  /* the list ends and the channel is freed */
    COPY_STEP_HOLD,                 /* the channel waits `hold` frames */
    COPY_STEP_RESTART,              /* the list starts over (the channel's list number names its start) */
    COPY_STEP_COPY                  /* `count` words (0 is 256) are copied: tile words, or map entries (`tiles` says) */
} CopyStepKind;

typedef struct CopyStep {
    CopyStepKind kind;
    uint8_t hold;
    /* Each side is classed by its own video memory address: below $1000 a map entry (`map_from` / `map_to`), from there on a tile word
       (`tile_from` / `tile_to`). A copy may cross classes: the file screen's copy list 1 copies tile words into the map's last row. */
    bool from_tiles, to_tiles;
    TileWord tile_from, tile_to;
    MapPlace map_from, map_to;
    unsigned count;
    uint16_t next;                  /* the place of the entry after this one */
} CopyStep;

/* ---- the object sprites' tables (WriteObjectSprites and EmitObjectSprites, src/rondo/system/layer_draw.c) ----
   They lie in the sprite code's bank, whose pointers count from the window's address. A sprite set has a table of frames, a frame a
   description of its parts; each part is five bytes. */
#define SPRITE_ORDER_ENTRIES 0x58       /* the objects a draw order lists */

typedef struct SpritePart {
    bool wide;                          /* 32 pixels wide, else 16 */
    bool flip_x;                        /* mirrored across */
    bool flip_y;                        /* mirrored down */
    uint8_t height_code;                /* 0 16 pixels, 1 32, 2 and 3 64 */
    int8_t y;                           /* its Y offset from the object's */
    int8_t x;                           /* its X offset (mirrored when the object faces left) */
    uint16_t cell;                      /* the sprite's cell: the pattern number halved (its bit 0 is not part of the cell), 9 bits */
    uint8_t pattern_high;               /* bits 8 to 10 of the pattern number: the object's palette add can carry up through them into front */
    bool front;                         /* in front of the layer */
    uint8_t palette;                    /* 0 to 15 */
} SpritePart;

/* How many parts frame `frame` of sprite set `set` has; 0 when the set or the frame has no description. */
unsigned sprite_frame_parts(uint8_t set, uint8_t frame);
/* Part `index` (< sprite_frame_parts) of that frame. */
SpritePart sprite_frame_part(uint8_t set, uint8_t frame, unsigned index);
/* The X a wide (1) or narrow (0) part's offset is mirrored about when the object faces left, and the least X it shows at. */
uint8_t sprite_mirror_x(unsigned wide);
uint8_t sprite_least_x(unsigned wide);
/* The draw order for the stage value `value`: the objects in the order their sprites are put. False when the table names none. */
bool sprite_draw_order(uint8_t value, uint8_t order[SPRITE_ORDER_ENTRIES]);
/* Says a scene was loaded for `character`: if it reads the sprite tables, the readers above use its tables from now on. */
void sprite_tables_scene_loaded(uint8_t scene, unsigned character);

#endif
