/*
 * tablegen.h: the table generator (build time, host only). It runs the original's loads with the extraction readers (read/, the
 * readers that take a table's values from the original's loaded bytes at the addresses its code read them at) and writes each
 * table as a typed C initializer into gen/, which the game compiles. The game itself never reads a bank, an address or a disc
 * place: only these readers do, and only here.
 *
 * A table is read in a context: the scenes a stage loads, for a stage's tables. Each is read twice, with the banks first filled
 * with two different values and with each character, and the two must agree byte for byte, so no table holds a byte that no load
 * wrote or that depends on the character, unless its generator says it does.
 */
#ifndef TABLEGEN_H
#define TABLEGEN_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* The banks as StageLoad leaves them for the stage (its index, secret or not) with the character: its three scenes loaded over
   banks all `fill`. */
void tg_load_stage(unsigned index, bool secret, unsigned character, uint8_t fill);
/* One scene's reads, bank mappings and tile copy over the banks as they are (LoadSceneScript without its VRAM calls): for a
   context that loads more after StageLoad (a section's scenes), after tg_load_stage. */
void tg_load_scene(unsigned scene);

/* The output: tg_begin opens gen/<name>.c (its first lines include `header`), tg_end closes it. Between them a generator prints
   with tg_print; the text is compared between the contexts (tg_context_*), and written once. */
void tg_print(const char *fmt, ...);
/* Prints a stage's typed key (data/stage_id.h StageId) from the disc's stage number and secret flag: the number is twice the level, plus
   1 for the second route (the one place the tools turn the disc's byte into the typed parts). `restart` prints the restart request. */
void tg_stage_id(unsigned number, bool secret, bool restart);
/* The same from the disc's stage byte (bit 7 secret, bit 6 restart, the rest the number). */
void tg_stage_byte(uint8_t byte);
/* Ends with a message on stderr and exit status 1. */
void tg_fail(const char *fmt, ...);
unsigned tg_system_entry_count(unsigned stage, bool secret);     /* gen_system_lists.c: the entries of the stage's overlay */

/* A route's section records (gen_system_lists.c tg_system_route), for the terrain generator (gen_terrain.c). */
#define TG_RECORDS_MAX 8u               /* the most records of the stage lists a route has (6) */
#define TG_STORES_MAX 512u              /* the most stores a record of VRAM runs has (67) */
#define TG_BUFFER_BYTES 0x300u          /* the attribute buffer: three pages of 256 */
typedef struct TgStores {
    unsigned count;
    uint8_t row[TG_STORES_MAX], column[TG_STORES_MAX], value[TG_STORES_MAX];
} TgStores;
typedef struct TgSystemRoute {
    unsigned sections, lists;
    bool present[TG_RECORDS_MAX];       /* the record of the stage lists exists */
    bool valid[TG_RECORDS_MAX];         /* the game uses it: a section, or a record its code names */
    bool has_stores[TG_RECORDS_MAX];    /* the record of VRAM runs exists */
    uint8_t buffer[TG_RECORDS_MAX][TG_BUFFER_BYTES];    /* the attribute buffer after ExpandStageLists */
    TgStores stores[TG_RECORDS_MAX];
} TgSystemRoute;
void tg_system_route(unsigned stage, bool secret, unsigned character, uint8_t fill, TgSystemRoute *out);

/* A route's block sets and the map words of its block graphics (gen_camera.c tg_camera_route): the tile in bits 0 to 11, the palette above. */
typedef struct TgCamera {
    unsigned set_count;
    uint8_t bank_bits[256][8];
    uint8_t numbers[256][64];
    uint16_t tile[2][256][16];          /* [bank bit][block number][entry, row by row] */
} TgCamera;
void tg_camera_route(unsigned stage, bool secret, unsigned character, uint8_t fill, TgCamera *out);

/* The terrain kinds (gen_terrain.c): tg_terrain_prepare reads every route in all four contexts, once, before any unit runs; the kind of a
   tile (its bits 0 to 10) on a route, and the kind of the route's empty screen, are lookups of that reading. */
void tg_terrain_prepare(void);
unsigned tg_terrain_kind(unsigned stage, bool secret, unsigned tile);
unsigned tg_terrain_blank(unsigned stage, bool secret);
/* The box of a route's section, in screens (gen_terrain.c): false for a section with no layout. */
bool tg_terrain_box(unsigned stage, bool secret, unsigned section, unsigned *row, unsigned *column, unsigned *rows, unsigned *columns);
/* A route's section count (the sections of its stage lists). */
unsigned tg_terrain_sections(unsigned stage, bool secret);
/* The 14 bytes of the route's entry record `entry` (gen_system_lists.c): false when the stage has none. The context is loaded here. */
bool tg_system_entry(unsigned stage, bool secret, unsigned character, uint8_t fill, unsigned entry, uint8_t out[14]);
/* The map places, in write order, that the tile script `item` of the stage loaded (group 0) writes (gen_tile_script.c); the number of items
   the stage's table has. The caller has loaded the stage. */
unsigned tg_tile_script_items(void);
unsigned tg_tile_script_places(unsigned item, unsigned *columns, unsigned *rows, unsigned max);

/* One generator: `emit` prints the file's text in the context loaded; `load` loads that context with the character and fill
   given. */
typedef struct TgUnit {
    const char *name;                   /* gen/<name>.c */
    const char *header;                 /* the schema header it includes, as "data/....h" */
    void (*load)(unsigned character, uint8_t fill);
    void (*emit)(void);
} TgUnit;

/* Each generator file names its unit once, at file scope: TG_UNIT(tg_stage7, "stage7_data", "data/stage7_data.h", load, emit, false);
   (the last argument is not used: a unit has one text for both characters, which the generator checks). The unit adds itself to the generator's list as the program starts, so no list is shared between generator files. */
void tg_register(const TgUnit *unit);
#define TG_UNIT(var, name, header, load, emit, unused) \
    const TgUnit var = { name, header, load, emit }; \
    __attribute__((constructor)) static void var##_register(void) { tg_register(&var); }

/* ---- printing helpers ---- */
/* A field of typed stages (StageId) from the disc's stage bytes. */
void tg_stage_array(const char *field, unsigned count, uint8_t (*at)(unsigned i));
void tg_u8_array(const char *field, unsigned count, uint8_t (*at)(unsigned i));
void tg_i8_array(const char *field, unsigned count, int8_t (*at)(unsigned i));
void tg_u16_array(const char *field, unsigned count, uint16_t (*at)(unsigned i));
void tg_i16_array(const char *field, unsigned count, int16_t (*at)(unsigned i));

/* A frame list (pairs of frames to hold and a frame, a hold of 0 ending it), read from `bytes`, as a static array `name`_pairs of its
   pairs up to and including the end mark (the mark's frame prints as 0: it is no part of the list), and `name` as the FrameList (a one-element
   array of FrameListData, src/data/frame_list.h) of them, count being the pairs with the mark. Fails when no
   end mark comes within the 128 pairs a list's step can reach. */
void tg_frame_list(const char *name, const uint8_t *bytes);
void tg_frame_list_past(const char *name, const uint8_t *bytes, unsigned count, unsigned past);

/* A file-menu text's glyph sources: a static array `name`_sources of FileMenuGlyph, one for each of its `count` codes, naming the table the
   glyph is drawn from or GLYPH_FONT for the card's font (DrawGlyphPair: a first glyph, an even place, with the high byte $9C takes the
   first table; a second glyph, an odd place, takes the table of its code $9CC9, $9C72 or $E081; any other comes from the font). */
void tg_glyph_sources(const char *name, const uint16_t *codes, unsigned count);

/* A VRAM list (its entries as the extraction readers give them, NULL for none) decoded in the context loaded into the pieces
   src/data/vram_list.h holds: static VramPieces `name`_busy and `name`_idle (the idle flag's bit 0 clear and set; the second a
   #define of the first when they are the same), with their words. The including header must include data/vram_list.h. Fails
   on a source outside the banks, a read of bank 0 other than the kept video memory, or a list or stream with no end. */
void tg_vram_list(const char *name, const uint8_t *entries);
/* Forgets the words tg_vram_list has printed, which it prints once in a file and shares: a unit that prints VRAM lists calls it
   first in its emit. */
void tg_vram_reset(void);
/* Between these two the lists printed are stage terrain of the route: their map pieces carry the kind of each entry's tile
   (data/vram_list.h VramPiece.kinds); no other list's do. */
void tg_vram_terrain(unsigned stage, bool secret);
void tg_vram_terrain_end(void);
struct CopyStep;
void tg_check_copy_step(struct CopyStep *step, const char *what);   /* classes the step's two sides (vram.c), then checks them */
void tg_check_text_tiles(const char *what, unsigned tile, unsigned codes);   /* a menu text's map entries are tiles of the engine */
/* The map's size the lists printed from now on run under (their map pieces are printed as a column and row at it): 64 x 64 until set. */
void tg_vram_map_size(unsigned columns, unsigned rows);

#endif
