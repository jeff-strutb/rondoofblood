/*
 * system_lists_data.h: the stage's palette-effect lists, copy lists and section records as the game holds them: the schema of
 * gen/system_lists_data.c, which tools/tablegen writes from the disc (tools/tablegen/gen_system_lists.c names the contexts and the
 * domains). The lists are by character (the character's scene wrote the pointer words they hang from) and by stage route (index
 * and secret flag, as StageLoad takes them from g.stage); the section records are by route.
 */
#ifndef RONDO_SYSTEM_LISTS_DATA_H
#define RONDO_SYSTEM_LISTS_DATA_H

#include <stdbool.h>
#include <stdint.h>

#include "data/stage_id.h"

#include "data/effect_lists.h"
#include "data/video_places.h"
#include "data/video_tables.h"
#include "data/vram_list.h"

#define SYSTEM_LISTS_ROUTES 24
#define SYSTEM_LISTS_NUMBERS 128            /* a list number's low seven bits; bit 7 picks the character's table or the stage's */

/* One step of a copy list (a kind 3 list channel): the entries of the original's list, decoded. A map side is a map place
   (column and row); a tile side is a tile and a word of it. `count` 0 is 256. A list ends with a step of kind
   COPY_STEP_END or COPY_STEP_RESTART; the step after another is the next in the array. */
typedef struct SystemCopyStep {
    CopyStepKind kind;
    uint8_t hold;
    uint8_t from_tiles, to_tiles;
    TileWord tile_from, tile_to;
    MapPlace map_from, map_to;
    uint16_t count;
} SystemCopyStep;

typedef struct SystemCopyList {
    const SystemCopyStep *steps;            /* NULL: not a list the game starts */
    unsigned count;
#ifdef RONDO_DEV
    const uint16_t *addresses;              /* the development aids only (system/dev_keyframe.c): by step, the original's address of it,
                                               which the original held a channel's place in the list as */
#endif
} SystemCopyList;
#ifdef RONDO_DEV
#define SYSTEM_COPY_ADDRESSES(addresses) , addresses
#else
#define SYSTEM_COPY_ADDRESSES(addresses)
#endif

/* The stage's video-memory lists are decoded under the common scene (SYSTEM_LISTS_COMMON_SCENE), the last scene that writes banks $10
   and $11 whenever a stage's list can run (tools/tablegen/gen_system_lists.c, the note on banks $10 and $11). The scenes that write
   those banks are listed so that the load of another tells (system_lists_tables.c). */
#define SYSTEM_LISTS_COMMON_SCENE 5
#define SYSTEM_LISTS_WRITERS 10
extern const uint8_t system_writer_scenes[SYSTEM_LISTS_WRITERS];   /* the scenes that write banks $10 and $11 */
typedef struct SystemVramList {
    const VramPieceList *list;
} SystemVramList;

typedef struct SystemLists {
    StageId stage;                      /* the route: the stage's level, route and secret flag */
    /* [list >> 7][list & 0x7F]; NULL where the game starts none (the generator names the numbers each site can start) */
    const EffectPaletteList *effect[2][SYSTEM_LISTS_NUMBERS];      /* script slot kind 1 */
    const EffectFadeList *fade[2][SYSTEM_LISTS_NUMBERS];           /* script slot kind 2 */
    const EffectColour *colour[2][SYSTEM_LISTS_NUMBERS];           /* script slot kind 4 */
    SystemVramList vram[2][SYSTEM_LISTS_NUMBERS];                  /* list channel kind 2 (any but 1 and 3): list NULL where none */
    SystemCopyList copy[SYSTEM_LISTS_NUMBERS];                     /* list channel kind 3, by the channel's list number */
} SystemLists;

/* [character][route]; after the routes, the boss rush's (SYSTEM_LISTS_BOSS_ROUTE): the lists as stage $0C's banks hold them once
   its boss rush has loaded scene $5E (system/stage.h stage_boss_banks), for the numbers stage $0C's code and the secret stage 12's
   start. */
#define SYSTEM_LISTS_BOSS_ROUTE SYSTEM_LISTS_ROUTES
extern const SystemLists system_lists[2][SYSTEM_LISTS_ROUTES + 1];

/* A section's record of the stage lists: the first eight bytes of the terrain attribute pages, then runs of one value (as stores that
   land in the pages; a run is cut at a page's end). */
typedef struct StageListRun {
    uint8_t page, first;                    /* the attribute page, and the first of its attributes the run sets */
    uint16_t count;
    uint8_t value;
} StageListRun;

typedef struct StageListsRecord {
    bool present;                           /* false: the record's word named nothing, the buffer is all zero */
    uint8_t header[8];
    const StageListRun *runs;
    unsigned run_count;
} StageListsRecord;

/* A section's VRAM runs: stores into the stage's screen map, in order (the original's index byte is the row and the column), the value
   has bit 7 clear. */
typedef struct StageVramStore {
    uint8_t row, column, value;
} StageVramStore;

typedef struct StageVramRunsRecord {
    bool present;
    const StageVramStore *stores;
    unsigned count;
} StageVramRunsRecord;

/* An entry record (load_stage_entry), its fourteen bytes named by what the stage start does with them. */
typedef struct StageEntryRecord {
    bool present;
    uint16_t x, y;                          /* the camera's level position: the screen and the pixel within it (the record's bytes 0 and 2, 1 and 3) */
    uint8_t camera_mode, column_blocks, x_min_screen, x_max_screen, y_min_screen, y_max_screen;   /* the limits' screens: the high bytes alone */
    uint8_t start_x;                        /* 0: the camera's X is kept */
    uint8_t start_y;
    uint8_t raster_effect;
    uint8_t facing;
} StageEntryRecord;

typedef struct SystemSections {
    StageId stage;                      /* the route: the stage's level, route and secret flag */
    unsigned count;                         /* the sections: the stage's own tables name one list, two scripts and one entry for each */
    unsigned list_count;                    /* the records of the stage lists: a record past the sections is asked for by the code by number */
    const StageListsRecord *lists;
    unsigned vram_count;                    /* the records of VRAM runs: one a section */
    const StageVramRunsRecord *vram_runs;
    unsigned entry_count;
    const StageEntryRecord *entries;
} SystemSections;

extern const SystemSections system_sections[SYSTEM_LISTS_ROUTES];

#endif
