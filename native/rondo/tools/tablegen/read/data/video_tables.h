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

typedef struct MapPlace {               /* an entry of the background map */
    unsigned column, row;
} MapPlace;

typedef struct TileWord {               /* a word of a tile of the pattern store (`word` may pass 15, on into the next tiles) */
    unsigned tile, word;
} TileWord;

/* A map entry from the word the original's data holds it in (the tile in bits 0 to 11, the palette in 12 to 15), and the word of an entry. */
npce_map_entry map_entry_from_word(uint16_t word);
uint16_t map_entry_word(npce_map_entry entry);

/* ---- the raster effects' tables (the resident kernel's, RasterEffect*, src/rondo/system/raster.c) ----
   Each effect reads its bands, Y adds and lines by the step it is at (a table of bytes; the Y adds of some are words, low byte then
   high), and a wave is a table of words by the wave's phase. */
typedef enum RasterTable {
    RASTER_EFFECT6_BANDS,
    RASTER_EFFECT6_Y_ADDS,
    RASTER_EFFECT6_LINES,
    RASTER_EFFECT7_Y_ADDS,
    RASTER_EFFECT8_BANDS,
    RASTER_EFFECT8_Y_ADDS,
    RASTER_EFFECT8_LINES,
    RASTER_FLICKER_MASKS,
    RASTER_EFFECT12_BANDS,
    RASTER_EFFECT12_Y_ADDS,
    RASTER_EFFECT12_LINES,
    RASTER_EFFECT13_BANDS,
    RASTER_EFFECT13_Y_ADDS,
    RASTER_EFFECT13_LINES,
    RASTER_WATER_WAVE,
    RASTER_EFFECT16_BANDS,
    RASTER_EFFECT16_Y_ADDS,
    RASTER_EFFECT16_LINES,
    RASTER_EFFECT17_BANDS,
    RASTER_EFFECT17_Y_ADDS,
    RASTER_EFFECT17_LINES,
    RASTER_DEEP_WAVE,
    RASTER_EFFECT30_BANDS,
    RASTER_EFFECT30_Y_ADDS,
    RASTER_EFFECT30_LINES,
} RasterTable;
/* Byte `index` of table `table`. */
uint8_t raster_table_byte(RasterTable table, unsigned index);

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

/* ---- the VRAM lists (VramListRun and its command streams, src/rondo/system/vram_update.c, the 00C5 build) ----
   A list is entries, each naming a block of the game's loaded graphics or a stream of commands and the video memory address it
   writes to. Here they are read as the uploads they come to: map entries to a place in the map, or words of tiles. */
typedef struct VramUpload {
    bool in_map;                        /* map entries (`entries` from `map`), or tile words (`words` from `tile`) */
    MapPlace map;
    TileWord tile;
    unsigned count;                     /* the entries or words */
    const npce_map_entry *entries;      /* good until the callback returns */
    const uint16_t *words;
} VramUpload;

typedef void (*VramUploadFn)(const VramUpload *upload);

/* Calls `put` for each upload the list makes, in order, until its end; `map_columns` is the map's width now, the width the list's map entry numbers are made places at. `idle` is the idle flag's bit 0, which changes the banks an
   entry names (a source in banks $28 to $2F is lowered unless it is set, and bank 0 is replaced when it is). An entry whose source
   lies outside the loaded banks is said once on stderr and skipped. */
void vram_list_uploads(VramList list, bool idle, unsigned map_columns, VramUploadFn put);

/* ---- the object sprites' tables (WriteObjectSprites and EmitObjectSprites, src/rondo/system/layer_draw.c) ----
   They lie in the sprite code's bank, whose pointers count from the window's address. A sprite set has a table of frames, a frame a
   description of its parts; each part is five bytes. */
#define SPRITE_ORDER_ENTRIES 0x58       /* the objects a draw order lists */

typedef struct SpritePart {
    uint8_t flags;                      /* the sprite's size and flip bits, as the sprite table's high byte takes them (bit 0: wide) */
    uint8_t y;                          /* its Y offset from the object's, a signed byte */
    uint8_t x;                          /* its X offset, a signed byte (mirrored when the object faces left) */
    uint8_t pattern;                    /* the low byte of its pattern number */
    uint8_t attribute;                  /* its attribute: the pattern's high bits in bits 4 to 6, palette and flip in the rest */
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

#endif
