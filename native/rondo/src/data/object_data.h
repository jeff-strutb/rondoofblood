/*
 * object_data.h: the object core's tables as the game holds them: the schema of gen/object_<sector>_data.c (one for each copy of the
 * objects' overlay, a stage route's), gen/object_stage1_data.c (the kinds only stage 1 has) and gen/object_kernel_data.c, which
 * tools/tablegen writes from the disc. data/object_tables.c reads them for the rest of the game (object_tables.h says what each is).
 * An array's length is every index its reader can give: the reader's own index in a byte, as the original indexed it, or the values
 * the game's own code or tables can pass where an index has no bound of its own (tools/tablegen/gen_object.c says each).
 */
#ifndef RONDO_OBJECT_DATA_H
#define RONDO_OBJECT_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/object_tables.h"

#define OBJECT_HIT_HANDLER_KINDS 15     /* the stage overlay's table of hit handlers: a word per hit kind from 1 */
#define OBJECT_HIT_FRAMES 16            /* the hit frames' tables: 16 bytes each, 0xA26D to 0xA27D and 0xA27D to 0xA28D in every copy */
#define OBJECT_PLAY_SOUNDS 7            /* PlayHitSound: the hit-reaction bits 5 to 7, from 1 (play_hit_sound) */
#define OBJECT_DROP_ROWS 7              /* DropItemWhenHit: bits 2 to 4 of the hit reaction, from 1 */
#define OBJECT_DROP_LIMITS 8            /* its limits: 8 bytes, drop_limits to drop_items in every copy (the rows reach 0 to 6) */
#define OBJECT_CUES 10                  /* the loop's cue table: g.object_cue_index counts 0 to 9 */
#define OBJECT_SLOW_MODES 2             /* the time-slowing modes the skip tables are for (1 and 2) */
#define OBJECT_SLOW_SKIPS 32            /* each: the wave counter's low three bits plus a row of $00, $08, $10 or $18 */
#define OBJECT_TILE_HANDLERS 28         /* the attributes $80 to $9B */
/* The slope tables as the overlay lays them out (read/data/object_tables.c tile_tables, the next table's place less the table's): */
#define OBJECT_TILE_HALF_STEPS 8        /* tile_half_steps_a: the pairs of the tiles $87 to $8A; tile_half_steps_b: the pairs of $8C to $8F */
#define OBJECT_TILE_HALF_STEPS_A_FROM 8 /* tile_half_step_a's index is the pair's byte from the operand $97DD, whose pairs start 8 on */
#define OBJECT_TILE_STEPS 8             /* tile_steps_c, tile_steps_d, tile_row_offsets: by column */
#define OBJECT_TILE_ROWS 64             /* tile_rows_a to tile_rows_d: 8 rows by 8 columns */
#define OBJECT_TILE_ROWS_E 56           /* tile_rows_e: 7 rows by 8; its eighth row is the offsets table's own 8 bytes (tile_row_e) */
#define OBJECT_ITEM_HEARTS 2            /* kinds $83 and $84: item_heart_sound, item_heart_add (0xA5B0 to 0xA5B2, 0xA5B2 to 0xA5B4) */
#define OBJECT_ITEM_SCORES 4            /* kinds $85 to $88 (0xA5EB to 0xA5EF) */
#define OBJECT_ITEM_CHANGE_FIELDS 24    /* the kinds $80 to $97 (0xA650 to 0xA668) */
#define OBJECT_ITEM_CHANGE_KINDS 9      /* the items in hand 0 to 8 (0xA668 to 0xA671) */
#define OBJECT_ITEM_KIND_FRAMES 32      /* 16 kinds $84 to $93 by 2 characters (0xA79E to 0xA7BE) */
#define OBJECT_ITEM_THROWN_FRAMES 2     /* 0xA97E to 0xA980 */
#define OBJECT_ITEM_THROWN_ROWS 8       /* four bytes a row, 0xA95E to 0xA97E. The original also reads a ninth row, where stage 6's secret
                                           pieces pick row (random & 7) + facing (stage6s_kinds.c): the next two words, kept as the
                                           item_thrown_vx_past/vy_past second part (the bytes of item_thrown_frame and DropOffScreen's code) */
#define OBJECT_ITEM_PICKUPS 5           /* 0xA9DC to 0xA9E1 (the frames), and the words 0xA9E1 to 0xA9EB */
#define OBJECT_DEBRIS_KINDS 4           /* the dispatch gives object_kind_debris the kinds $1B to $1E (and $9B to $9E): index 0, 2, 4, 6 */
#define OBJECT_PROBE_COLUMNS 4

typedef struct ObjectData {
    const ObjectRecord *records;                    /* by the kind less one, in seven bits (LoadObjectRecord); the table's own length */
    unsigned record_count;
    HitHandlerKind hit_handlers[OBJECT_HIT_HANDLER_KINDS];  /* by hit kind less one */
    const uint8_t *hit_damage;                      /* by the record nibble times 16 plus the hit: the table's own bytes in this copy */
    unsigned hit_damage_count;
    uint8_t hit_invulnerable_frames[OBJECT_HIT_FRAMES];     /* by the hit */
    uint8_t hit_hurt_frames[OBJECT_HIT_FRAMES];
    uint8_t hit_sound_commands[4];                  /* by the death-sound bits */
    unsigned kind_score_count;                      /* the overlay's table: the kinds $20 up that have a word (the table's own length) */
    const uint16_t *kind_scores;                    /* by the kind less $20: points, a number 0 to 9999; kind_score_count of them */
    uint8_t hit_play_sound_commands[OBJECT_PLAY_SOUNDS];
    uint8_t drop_chance_limits[OBJECT_DROP_LIMITS];
    const uint8_t *drop_item_kinds;                 /* a row of 16 for each of the hit reaction's bits less one: drop_item_count of them */
    unsigned drop_item_count;
    uint8_t cue_scripts[OBJECT_CUES];
    uint8_t slow_skips[OBJECT_SLOW_MODES][OBJECT_SLOW_SKIPS];   /* by mode less one */
    TileHandler tile_handlers[OBJECT_TILE_HANDLERS];        /* by the attribute less $80 */
    /* the slope handlers' tables, each the table's own bytes (the readers stop on an index past them); every value is a signed row
       offset in pixels (the table values run -8 to +6 where the handlers read them) */
    int8_t tile_half_steps_a[OBJECT_TILE_HALF_STEPS];      /* steps for the tiles $87 to $8A by half of the tile */
    int8_t tile_half_steps_b[OBJECT_TILE_HALF_STEPS];      /* steps for the tiles $8C to $8F by half of the tile */
    int8_t tile_steps_c[OBJECT_TILE_STEPS];         /* steps for tile $80 by column */
    int8_t tile_rows_a[OBJECT_TILE_ROWS];            /* new rows for tile $81 by row and column */
    int8_t tile_rows_b[OBJECT_TILE_ROWS];            /* new rows for tile $82 by row and column */
    int8_t tile_steps_d[OBJECT_TILE_STEPS];           /* steps for tile $83 by column */
    int8_t tile_rows_c[OBJECT_TILE_ROWS];            /* new rows for tile $84 by row and column */
    int8_t tile_rows_d[OBJECT_TILE_ROWS];            /* new rows for tile $85 by row and column */
    int8_t tile_rows_e[OBJECT_TILE_ROWS_E];            /* new rows for tile $90 by row and column */
    int8_t tile_row_offsets[OBJECT_TILE_STEPS];       /* offsets by column for the tiles $91 to $93 */
    /* The items' tables, each the table's own entries (read/data/object_tables.c item_tables: the next table's place less the table's;
       the sizes are the same in every copy). */
    uint8_t item_heart_sound[OBJECT_ITEM_HEARTS];           /* the items' tables, each by its own index (src/data/object_tables.h) */
    uint8_t item_heart_add[OBJECT_ITEM_HEARTS];             /* hearts, numbers */
    uint8_t item_score_add[OBJECT_ITEM_SCORES];             /* points, numbers */
    uint8_t item_change_field[OBJECT_ITEM_CHANGE_FIELDS];
    uint8_t item_change_kind[OBJECT_ITEM_CHANGE_KINDS];
    int16_t item_change_throw[2];                           /* X speed by the player's facing */
    uint8_t item_frame_by_character[OBJECT_ITEM_KIND_FRAMES];
    uint8_t item_thrown_frame[OBJECT_ITEM_THROWN_FRAMES];
    int16_t item_thrown_vx[OBJECT_ITEM_THROWN_ROWS];        /* a thrown item's speeds by its row */
    int16_t item_thrown_vy[OBJECT_ITEM_THROWN_ROWS];
    int16_t item_thrown_vx_past, item_thrown_vy_past;       /* the row after the last: see OBJECT_ITEM_THROWN_ROWS */
    uint8_t item_pickup_frame[OBJECT_ITEM_PICKUPS];
    uint16_t item_pickup_score[OBJECT_ITEM_PICKUPS];        /* points, numbers, by the timer */
    FrameList item_lists[2];                                /* by ItemList */
    uint16_t debris_speeds[OBJECT_DEBRIS_KINDS];            /* by the index (kind less $9B, doubled) halved */
    FrameList debris_lists[OBJECT_DEBRIS_KINDS];
    const ObjectProbeColumn (*probes)[OBJECT_PROBE_COLUMNS];    /* by probe; the pointer table's own length */
    unsigned probe_count;
    const StreamSection *sections;                          /* by section, up to the table's end */
    unsigned section_count;
#ifdef RONDO_DEV
    const uint16_t *section_addresses;                      /* the development aids only (system/dev_keyframe.c): by section, the
                                                               original's address of its first record; $FFFF where it has none */
#endif
} ObjectData;

/* The kinds only stage 1's objects' overlay (sector 025B and on) has: its tables lie in its objects' overlay from $B000. */
#define OBJECT_KIND22_LISTS 4           /* kind $22's entries: the stream's start arguments 0 and 1, and two on (gen_object.c checks it) */
#define OBJECT_KIND23_LISTS 2           /* kind $23's: the stream's start arguments 0 and 1 */
#define OBJECT_SCROLL_STEPS 10          /* StepVerticalScrollTable's steps: index 1 to 9 (0 is not read) */
#define OBJECT_BOSS_LISTS 8
#define OBJECT_BOSS_MARKS 8
#define OBJECT_KIND28_MODES 9           /* the boss's modes 0 to 8 (object/stage1_boss*.c: every BOSS_MODE write) */
#define OBJECT_KIND28_LISTS 5           /* the list number is the low nibble of an entry: the entries name lists 0 to 4 (0x80 to 0x84) */
#define OBJECT_KIND21_PLACES 2          /* kind $21: frames 0xB17E to 0xB180, Y 0xB180 to 0xB182 (LoadRecordAtPlayerPlace starts 025B:182) */
#define OBJECT_KIND2F_ATTRIBUTES 2      /* 0xC061 to 0xC063 (enemies_l8_st14.c:44) */
#define OBJECT_KIND2A_THROWS 8          /* kind $2A: four bytes a row, 0xBD66 to 0xBD86 (enemies_l8_st13.c:941) */
#define OBJECT_WALL_PUSH_PIXELS 8       /* the depth into an 8 pixel tile */
#define OBJECT_FIREBALL_LISTS 3

typedef struct ObjectStage1Data {
    uint8_t kind21_frames[OBJECT_KIND21_PLACES];    /* by start argument */
    uint8_t kind21_y_lows[OBJECT_KIND21_PLACES];
    FrameList kind22_lists[OBJECT_KIND22_LISTS];    /* by entry: only those the stream's start arguments reach (the argument, and two on) */
    FrameList kind23_lists[OBJECT_KIND23_LISTS];    /* by start argument: only those the stream gives */
    FrameList kind25_lists[2];                      /* by `slow` */
    int16_t scroll_steps[OBJECT_SCROLL_STEPS];      /* stage 1's sequence: the second scroll's Y step (-1, 0 or 1) */
    FrameList boss_lists[OBJECT_BOSS_LISTS];        /* by BossList */
    uint8_t boss_random_scripts[4];
    uint8_t boss_marks[OBJECT_BOSS_MARKS];
    uint8_t boss_mark_scripts[OBJECT_BOSS_MARKS];
    uint8_t kind28_entries[OBJECT_KIND28_MODES];    /* by the followed object's mode */
    FrameList kind28_lists[OBJECT_KIND28_LISTS];    /* by list number: only those an entry names */
    uint8_t kind2f_attributes[OBJECT_KIND2F_ATTRIBUTES];   /* by the piece's number */
    FrameList kind2f_list;
    FrameList kind30_list;
    Kind2aThrow kind2a_throws[OBJECT_KIND2A_THROWS];       /* by the piece's number */
    FrameList kind2a_list;
    FrameList fireball_lists[OBJECT_FIREBALL_LISTS];    /* by FireballList */
    uint8_t fireball_hit_values[4];
} ObjectStage1Data;

typedef struct ObjectKernelData {
    uint8_t wall_push_pixels[OBJECT_WALL_PUSH_PIXELS];     /* by the depth into the tile */
} ObjectKernelData;

extern const ObjectData object_data_stage1, object_data_stage2, object_data_stage4, object_data_stage8, object_data_stage7, object_data_stage6,
    object_data_stage5, object_data_stage9, object_data_stage10, object_data_stage11, object_data_stage12, object_data_stage14, object_data_stage16,
    object_data_stage2s, object_data_stage3s, object_data_stage4s, object_data_stage5s, object_data_stage6s, object_data_stage7s, object_data_stage8s,
    object_data_stage9s, object_data_stage10s, object_data_stage12s, object_data_stage14s;
extern const ObjectStage1Data object_stage1_data;
extern const ObjectKernelData object_kernel_data;

#endif
