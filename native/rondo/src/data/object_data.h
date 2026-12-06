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
#define OBJECT_SCORE_KINDS 128          /* ScoreForKind: two bytes by the kind less $20, doubled, in a byte */
#define OBJECT_PLAY_SOUNDS 7            /* PlayHitSound: the hit-reaction bits 5 to 7, from 1 (play_hit_sound) */
#define OBJECT_DROP_ROWS 7              /* DropItemWhenHit: bits 2 to 4 of the hit reaction, from 1 */
#define OBJECT_DROP_ITEMS 112           /* its items: a row of 16 for each of those bits less one (the player-distance nibble picks) */
#define OBJECT_CUES 10                  /* the loop's cue table: g.object_cue_index counts 0 to 9 */
#define OBJECT_SLOW_MODES 2             /* the time-slowing modes the skip tables are for (1 and 2) */
#define OBJECT_SLOW_SKIPS 32            /* each: the wave counter's low three bits plus a row of $00, $08, $10 or $18 */
#define OBJECT_SPAWN_ROWS 8
#define OBJECT_TILE_HANDLERS 28         /* the attributes $80 to $9B */
#define OBJECT_TILE_TABLE_BYTES 256     /* each tile table as the overlay lays it out: every index a byte reaches */
#define OBJECT_DEBRIS_KINDS 4           /* the dispatch gives object_kind_debris the kinds $1B to $1E (and $9B to $9E): index 0, 2, 4, 6 */
#define OBJECT_PROBE_COLUMNS 4

typedef struct ObjectData {
    const ObjectRecord *records;                    /* by the kind less one, in seven bits (LoadObjectRecord); the table's own length */
    unsigned record_count;
    HitHandlerKind hit_handlers[OBJECT_HIT_HANDLER_KINDS];  /* by hit kind less one */
    uint8_t hit_damage[256];                        /* by the record nibble times 16 plus the hit, in a byte */
    uint8_t hit_invulnerable_frames[256];           /* by the hit */
    uint8_t hit_hurt_frames[256];
    uint8_t hit_sound_commands[4];                  /* by the death-sound bits */
    unsigned kind_score_count;                      /* the overlay's table: the kinds $20 up that have a word (the table's own length) */
    uint16_t kind_scores[OBJECT_SCORE_KINDS];       /* by the kind less $20, in seven bits: points, a number 0 to 9999; only the first kind_score_count are real */
    uint8_t hit_play_sound_commands[OBJECT_PLAY_SOUNDS];
    uint8_t drop_chance_limits[OBJECT_DROP_ROWS];
    uint8_t drop_item_kinds[OBJECT_DROP_ITEMS];
    uint8_t cue_scripts[OBJECT_CUES];
    uint8_t slow_skips[OBJECT_SLOW_MODES][OBJECT_SLOW_SKIPS];   /* by mode less one */
    uint8_t step_table[256];                        /* the stage overlay's table the two section counters step through */
    uint8_t frame_by_kind[2];
    StageSpawnRow spawn_rows[OBJECT_SPAWN_ROWS];
    TileHandler tile_handlers[OBJECT_TILE_HANDLERS];        /* by the attribute less $80 */
    /* the slope handlers' tables, each by its own index in a byte (an index past the table'"'"'s end reads what follows it, as the original does);
       every value is a signed row offset in pixels (the table values run -8 to +6 where the handlers read them) */
    int8_t tile_half_steps_a[OBJECT_TILE_TABLE_BYTES];      /* steps for the tiles $87 to $8A by half of the tile */
    int8_t tile_half_steps_b[OBJECT_TILE_TABLE_BYTES];      /* steps for the tiles $8C to $8F by half of the tile */
    int8_t tile_steps_c[OBJECT_TILE_TABLE_BYTES];           /* steps for tile $80 by column */
    int8_t tile_rows_a[OBJECT_TILE_TABLE_BYTES];            /* new rows for tile $81 by row and column */
    int8_t tile_rows_b[OBJECT_TILE_TABLE_BYTES];            /* new rows for tile $82 by row and column */
    int8_t tile_steps_d[OBJECT_TILE_TABLE_BYTES];           /* steps for tile $83 by column */
    int8_t tile_rows_c[OBJECT_TILE_TABLE_BYTES];            /* new rows for tile $84 by row and column */
    int8_t tile_rows_d[OBJECT_TILE_TABLE_BYTES];            /* new rows for tile $85 by row and column */
    int8_t tile_rows_e[OBJECT_TILE_TABLE_BYTES];            /* new rows for tile $90 by row and column */
    int8_t tile_row_offsets[OBJECT_TILE_TABLE_BYTES];       /* offsets by column for the tiles $91 to $93 */
    uint8_t item_heart_sound[256];                          /* the items' tables, each by its own index (src/data/object_tables.h) */
    uint8_t item_heart_add[256];                            /* hearts, numbers */
    uint8_t item_score_add[256];                            /* points, numbers */
    uint8_t item_change_field[256];
    uint8_t item_change_kind[256];
    int16_t item_change_throw[2];                           /* X speed by the player's facing */
    uint8_t item_frame_by_character[256];
    uint8_t item_thrown_frame[256];
    int16_t item_thrown_vx[64];                             /* a thrown item's speeds by its row */
    int16_t item_thrown_vy[64];
    uint8_t item_pickup_frame[256];
    uint16_t item_pickup_score[128];                        /* points, numbers, by the timer */
    FrameList item_lists[2];                                /* by ItemList */
    uint16_t debris_speeds[OBJECT_DEBRIS_KINDS];            /* by the index (kind less $9B, doubled) halved */
    FrameList debris_lists[OBJECT_DEBRIS_KINDS];
    const ObjectProbeColumn (*probes)[OBJECT_PROBE_COLUMNS];    /* by probe; the pointer table's own length */
    unsigned probe_count;
    const StreamSection *sections;                          /* by section, up to the table's end */
    unsigned section_count;
} ObjectData;

/* The kinds only stage 1's objects' overlay (sector 025B and on) has: its tables lie in its objects' overlay from $B000. */
#define OBJECT_KIND22_LISTS 4           /* kind $22's entries: the stream's start arguments 0 and 1, and two on (gen_object.c checks it) */
#define OBJECT_KIND23_LISTS 2           /* kind $23's: the stream's start arguments 0 and 1 */
#define OBJECT_SCROLL_STEPS 10          /* StepVerticalScrollTable's steps: index 1 to 9 (0 is not read) */
#define OBJECT_BOSS_LISTS 8
#define OBJECT_BOSS_MARKS 8
#define OBJECT_KIND28_MODES 9           /* the boss's modes 0 to 8 (object/stage1_boss*.c: every BOSS_MODE write) */
#define OBJECT_KIND28_LISTS 16          /* the list number is the low nibble of an entry */
#define OBJECT_FIREBALL_LISTS 3

typedef struct ObjectStage1Data {
    uint8_t kind21_frames[256];                     /* by start argument */
    uint8_t kind21_y_lows[256];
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
    uint8_t kind2f_attributes[256];                 /* by the piece's number */
    FrameList kind2f_list;
    FrameList kind30_list;
    Kind2aThrow kind2a_throws[256];                 /* by the piece's number */
    FrameList kind2a_list;
    FrameList fireball_lists[OBJECT_FIREBALL_LISTS];    /* by FireballList */
    uint8_t fireball_hit_values[4];
} ObjectStage1Data;

typedef struct ObjectKernelData {
    uint8_t wall_push_pixels[256];                  /* by the depth into the tile */
} ObjectKernelData;

extern const ObjectData object_data_0259, object_data_0519, object_data_07D9, object_data_0D59, object_data_0BF9, object_data_0A99,
    object_data_0939, object_data_0EB9, object_data_1019, object_data_1179, object_data_12D9, object_data_1619, object_data_18D9,
    object_data_05C9, object_data_0729, object_data_0889, object_data_09E9, object_data_0B49, object_data_0CA9, object_data_0E09,
    object_data_0F69, object_data_10C9, object_data_13F9, object_data_16C9;
extern const ObjectStage1Data object_stage1_data;
extern const ObjectKernelData object_kernel_data;

#endif
