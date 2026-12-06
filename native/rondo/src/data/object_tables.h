/*
 * object_tables.h: the stage overlays' tables the object system reads (src/rondo/object), as the game holds them
 * (data/object_data.h, written by tools/tablegen from the disc). The tables are those of the stage's objects' overlay, chosen by
 * object_tables_overlay (a reader that takes an `overlay` answers for that one). Each reader says which copy of the original's
 * overlay it is the table of: `overlay` is an OVERLAY_* below. The tables of stage 1's own kinds (kinds $21 to $30) and the
 * kernel's wall table do not depend on the overlay.
 */
#ifndef RONDO_OBJECT_TABLES_H
#define RONDO_OBJECT_TABLES_H

#include <stdbool.h>
#include <stdint.h>

#include "data/frame_list.h"

/* The copies of the object overlay (the original had one per group of stages, its sector number in the record). */
typedef enum ObjectOverlay {
    OVERLAY_SECTOR_0259 = 0,        /* stage 1's */
    OVERLAY_SECTOR_0519,            /* stage 2's */
    OVERLAY_SECTOR_07D9,            /* stage 4's */
    OVERLAY_SECTOR_0D59,            /* stage 8's */
    OVERLAY_SECTOR_0BF9,            /* stage 7's */
    OVERLAY_SECTOR_0A99,            /* stage 6's */
    OVERLAY_SECTOR_0939,            /* zStage 5's */
    OVERLAY_SECTOR_0EB9,            /* zStage 9's (a main stage: before the secret routes', which gate_tables_place counts from) */
    OVERLAY_SECTOR_1019,            /* zStage 10's (a main stage) */
    OVERLAY_SECTOR_1179,            /* zStage 11's (a main stage) */
    OVERLAY_SECTOR_12D9,            /* zStage 12's (a main stage) */
    OVERLAY_SECTOR_1619,            /* zStage 14's (a main stage) */
    OVERLAY_SECTOR_18D9,            /* zStage 16's (a main stage) */
    OVERLAY_SECTOR_05C9,     /* zStage 2 secret's */
    OVERLAY_SECTOR_0729,     /* zStage 3 secret's */
    OVERLAY_SECTOR_0889,     /* zStage 4 secret's */
    OVERLAY_SECTOR_09E9,     /* zStage 5 secret's */
    OVERLAY_SECTOR_0B49,     /* zStage 6 secret's */
    OVERLAY_SECTOR_0CA9,     /* zStage 7 secret's */
    OVERLAY_SECTOR_0E09,     /* zStage 8 secret's */
    OVERLAY_SECTOR_0F69,     /* zStage 9 secret's */
    OVERLAY_SECTOR_10C9,     /* zStage 10 secret's */
    OVERLAY_SECTOR_13F9,     /* zStage 12 secret's */
    OVERLAY_SECTOR_16C9,     /* zStage 14 secret's */
    OBJECT_OVERLAYS
} ObjectOverlay;

/* Chooses the copy of the overlay the readers without an `overlay` answer for (the stream, the records, the tile and item tables). */
void object_tables_overlay(ObjectOverlay overlay);

/* ---- the object records (LoadObjectRecord, src/rondo/object/spawn.c:0047:0E6) ---- */
/* The twelve bytes the stage overlay holds for an object of `kind` (from 1), as the loader unpacked them. The overlay's table has a
   record for each kind its dispatch has; a kind past the table's end has none (the reader stops with a message). */
typedef struct ObjectRecord {
    uint8_t byte_0;                 /* byte 0 */
    uint8_t byte_1;                 /* byte 1 */
    uint8_t health;                 /* byte 2 */
    uint8_t hitbox_on;              /* byte 3, low nibble */
    uint8_t nibble;                 /* byte 3, high nibble */
    bool flag;                      /* byte 3, bit 3: the loader leaves it in the carry for its caller */
    uint8_t hitbox_half_w;          /* byte 4 */
    uint8_t hitbox_half_h;          /* byte 5 */
    uint8_t sprite_set;             /* byte 6 */
    uint8_t frame;                  /* byte 7 */
    uint8_t loop_flags;             /* byte 8 */
    uint8_t pace;                   /* byte 9 */
    uint8_t hit_status;             /* byte 10 */
    uint8_t hit_reaction;           /* byte 11 */
} ObjectRecord;
ObjectRecord object_record(unsigned kind);

/* ---- what a hit does (HitDamage, ObjectHit, ScoreForKind: src/rondo/object/hit_handling.c) ---- */
/* HitDamage: the damage the hit `hit` (the object's hit_taken) does to an object whose record nibble is `row`. */
uint8_t hit_damage(ObjectOverlay overlay, uint8_t row, uint8_t hit);
/* ObjectHit's tables by the hit (hit_taken): the frames the object cannot be hit again, and its hurt frames. */
uint8_t hit_invulnerable_frames(ObjectOverlay overlay, uint8_t hit);
uint8_t hit_hurt_frames(ObjectOverlay overlay, uint8_t hit);
/* ObjectHit's sound command by the death-sound bits (hit_status bits 3 and 4). */
uint8_t hit_sound_command(ObjectOverlay overlay, uint8_t bits);
/* ScoreForKind: the points (a number) for an object of `kind` (from $20), by the overlay's table; the kinds past it never score. */
uint16_t kind_score(ObjectOverlay overlay, uint8_t kind);

/* PlayHitSound's command by the object's hit-sound bits less one (hit_reaction bits 5 to 7). */
uint8_t hit_play_sound_command(ObjectOverlay overlay, uint8_t index);
/* DropItemWhenHit (0259:2C5): the random limit for the drop bits less one, and the item for the index
   (player-distance nibble plus 16 times those bits less one). */
uint8_t drop_chance_limit(ObjectOverlay overlay, uint8_t index);
uint8_t drop_item_kind(ObjectOverlay overlay, uint8_t index);

/* ---- the stage overlay's hit handlers (HitTestObject) ---- */
typedef enum HitHandlerKind {
    HIT_HANDLER_NONE = 0,
    HIT_HANDLER_STORE,              /* 024F:543 HitStoreHandler */
    HIT_HANDLER_REPORT,             /* 024F:568 HitReportHandler */
    HIT_HANDLER_REPORT_LOW,         /* 024F:55B StageHitReportLow */
    HIT_HANDLER_TAKE,               /* $9580: the hit slot's power becomes the object's hit */
    HIT_HANDLER_REPORT_HIGH,        /* 024F:587 StageHitReportHigh */
    HIT_HANDLER_REPORT_TOP          /* 024F:593 StageHitReportTop */
} HitHandlerKind;
/* The handler the stage overlay's table names for hit kind `hit_kind` (from 1; the table has 15). */
HitHandlerKind hit_handler_kind(uint8_t hit_kind);

/* ---- stage 1's kinds of the overlay at sector 025B ---- */
/* LoadRecordPlaceByKind (025B:148): the frame and the Y low byte for a start argument (0 or 1). */
void kind21_place(uint8_t start_arg, uint8_t *frame, uint8_t *y_in_screen);
/* The animation lists the kinds step (the pairs of frames to hold and a frame, ended by a hold of 0; they lie in the overlay):
   LoadRecordThenStepListByKind's by entry (two per start argument, the argument's pair, then the pair four on), LoadRecordSink
   ThenStepListByKind's by start argument, and StateMachineWithSoundAndList's two. */
FrameList kind22_list(unsigned entry);
FrameList kind23_list(unsigned start_arg);
FrameList kind25_list(bool slow);

/* ---- the stage overlay's spawn rows (SpawnStageObject, 024F:3B0) ---- */
typedef struct StageSpawnRow {
    uint8_t slot;                       /* the object slot to empty and fill */
    uint8_t frame;
    uint8_t sprite_set;
    uint8_t x_in_screen;
    uint8_t y_in_screen;
} StageSpawnRow;
/* Row `row` (0 to 7) of the stage overlay's five spawn tables. */
StageSpawnRow stage_spawn_row(unsigned row);

/* ---- stage 1's sequence object (kind $20): StepVerticalScrollTable's steps by index 1 to 9 (025B:0F0) ---- */
int16_t sequence_scroll_step(unsigned index);

/* ---- the stage overlays' small tables the hand-over's routines read (050D, 0720) ---- */
uint8_t stage_step_table_byte(uint8_t index);   /* the table the stage's two counters step through */
uint8_t loaded_frame_by_kind(unsigned bit);     /* the frame an object takes by bit 0 of its start argument */

/* ---- stage 1's boss (kind $27) ---- */
typedef enum BossList {
    BOSS_LIST_MARKS_STEP, BOSS_LIST_SPIN_OUT_STEP, BOSS_LIST_SPIN_STEP, BOSS_LIST_BURST_STEP,
    BOSS_LIST_DROP_STEP, BOSS_LIST_WAIT_STEP, BOSS_LIST_TYPE_2E_STEP, BOSS_LIST_SPIRAL_STEP
} BossList;
/* The animation list a boss state steps (pairs of frames to hold and a frame, ended by a hold of 0). */
FrameList boss_list(BossList which);
/* StartRandomScriptWhenFlagged's script for a pick (0 to 3); StartScriptAtTimerMarks's eight timer marks and their scripts. */
uint8_t boss_random_script(unsigned pick);
uint8_t boss_mark(unsigned index);
uint8_t boss_mark_script(unsigned index);

/* ---- kind $28 (025C:5F8): the entry by the followed object's mode (a frame, or bit 7 and a list number) and the list ---- */
uint8_t kind28_entry(uint8_t mode);
FrameList kind28_list(unsigned list);

/* ---- kinds $2F and $30 (025D:040, 025D:0C0) ---- */
uint8_t kind2f_attribute(uint8_t number);
FrameList kind2f_list(void);
FrameList kind30_list(void);

/* ---- kind $2A, the thrown piece (025C:534) ---- */
typedef struct Kind2aThrow {
    int16_t vx, vy;                       /* its speed by the number (byte D), 8.8 */
    uint8_t timer;                        /* and the frames before it turns */
} Kind2aThrow;
Kind2aThrow kind2a_throw(uint8_t number);
FrameList kind2a_list(void);

/* ---- the common items (the objects' overlay at $A000 holds them in every stage: 0519, 051A) ---- */
/* The items' tables, each by its own index: the sound and the hearts (a number) a heart gives by its kind less $83, the points (a number) a score
   item gives by its kind less $85, the byte a kind change keeps by the kind less $80 and the kind it becomes by that byte (0: none), the sideways
   speed of a changed object by the player's facing, a started item's frame by (the kind less $84, doubled) plus the character, a thrown item's
   frame by its timer and its speeds by its row, a score pickup's frame by its timer and its points (a number) by the timer. */
uint8_t item_heart_sound(unsigned index);
uint8_t item_heart_add(unsigned index);
uint8_t item_score_add(unsigned index);
uint8_t item_change_field(unsigned index);
uint8_t item_change_kind(unsigned index);
int16_t item_change_throw(unsigned facing_left);
uint8_t item_frame_by_character(unsigned index);
uint8_t item_thrown_frame(unsigned index);
int16_t item_thrown_vx(unsigned row);
int16_t item_thrown_vy(unsigned row);
uint8_t item_pickup_frame(unsigned index);
uint16_t item_pickup_score(unsigned timer);
typedef enum ItemList { ITEM_LIST_RELEASE, ITEM_LIST_KIND88 } ItemList;
FrameList item_list(ItemList which);

/* ---- the stage's tile read: the slope handlers of the attributes $80 to $9B and their tables (024F:67F, 050F:752 on) ---- */
typedef enum TileHandler {
    TILE_HANDLER_NO_HANDLER = 0, TILE_HANDLER_STEP_C, TILE_HANDLER_ROW_A, TILE_HANDLER_ROW_B, TILE_HANDLER_HALF_STEP_A, TILE_HANDLER_HALF_STEP_B, TILE_HANDLER_NUDGE, TILE_HANDLER_STEP_D,
    TILE_HANDLER_ROW_C, TILE_HANDLER_ROW_D, TILE_HANDLER_STEP_TWICE, TILE_HANDLER_ROW_OFFSET, TILE_HANDLER_STEP_OFFSET, TILE_HANDLER_ROW_E,
    TILE_HANDLER_LIFT_7, TILE_HANDLER_LIFT_6, TILE_HANDLER_LIFT_5, TILE_HANDLER_LIFT_4, TILE_HANDLER_LIFT_3, TILE_HANDLER_LIFT_2, TILE_HANDLER_LIFT_1
} TileHandler;
/* The handler the overlay's table names for an attribute from $80 to $9B. */
TileHandler tile_handler(uint8_t attribute);
/* The handlers' tables, each by its index from the table's start (an index past its end reads what follows, as the original does). Every
   value is a signed row offset in pixels (added to the row, or the new row relative to the tile's top). */
int8_t tile_half_step_a(uint8_t index);         /* steps for the tiles $87 to $8A by half of the tile */
int8_t tile_half_step_b(uint8_t index);         /* steps for the tiles $8C to $8F by half of the tile */
int8_t tile_step_c(uint8_t index);              /* steps for tile $80 by column */
int8_t tile_row_a(uint8_t index);               /* new rows for tile $81 by row and column */
int8_t tile_row_b(uint8_t index);               /* new rows for tile $82 by row and column */
int8_t tile_step_d(uint8_t index);              /* steps for tile $83 by column */
int8_t tile_row_c(uint8_t index);               /* new rows for tile $84 by row and column */
int8_t tile_row_d(uint8_t index);               /* new rows for tile $85 by row and column */
int8_t tile_row_e(uint8_t index);               /* new rows for tile $90 by row and column */
int8_t tile_row_offset(uint8_t index);          /* offsets by column for the tiles $91 to $93 */

/* ---- the death debris, kinds $9B to $9E (0519:36D StepFallingItem): the Y speed and animation list by the index (kind less $9B, doubled) ---- */
uint16_t debris_speed(uint8_t index);
FrameList debris_list(uint8_t index);

/* ---- kind $29, the boss's fireball ---- */
typedef enum FireballList { FIREBALL_LIST_FLY_STEP, FIREBALL_LIST_FALL_STEP, FIREBALL_LIST_END_STEP } FireballList;
FrameList fireball_list(FireballList which);
uint8_t fireball_hit_value(unsigned pick);

/* ---- the objects' terrain probes (sensing.c, terrain.c) ---- */
/* Column `column` (0 to 3) of probe `probe` of the overlay's table: its offsets from the object's position (16-bit, two's complement), or absent. */
typedef struct ObjectProbeColumn {
    bool present;
    uint16_t dx, dy;
} ObjectProbeColumn;
ObjectProbeColumn object_probe_column(unsigned probe, unsigned column);
/* How far out of a wall the object is pushed, by how deep into the tile it was (the kernel's table). */
uint8_t wall_push_pixels(uint8_t depth);

/* ---- the object stream ---- */
/* What the stream's record of handler 6 calls: the code lies in the stream's first bank in the original; the game names what it does
   (the tables hold it in the record, as tools/tablegen worked it out from the address the record's two arguments held). */
typedef enum StreamCall {
    STREAM_CALL_UNKNOWN,                /* also every record of a handler other than 6: the code is not met yet */
    STREAM_CALL_SOUND_58,               /* 1178:67A PlaySound58B, 1018:4D7 PlaySound58A: LDA #$58, JMP SoundCommand */
    STREAM_CALL_MUSIC_FADE,             /* 1178:67F and 1018:4DC: LDA #$FE, JMP SoundCommand */
    STREAM_CALL_RASTER_STAGE_1,         /* 0938:7F2 SelectRasterStage1 (and stage 6's $DFF8): LDA #$01, STA $209E */
    STREAM_CALL_FIELD92_1,              /* stage 4's 07D8:58B: LDA #$01, STA $2092 (the shards' and the boss's flag) */
    STREAM_CALL_PLAYER_HITBOX_ON,       /* stage 7's 0BF8:29F: LDA #$01, STA $3250 (slot 0's hit test on) */
    STREAM_CALL_MARIA_NUDGE_41          /* stage $0E's 1618:438: with Maria ($209F), slot $41's X low byte 8 on, no carry */
} StreamCall;
/* One 10-byte stream record: its position along the level, the handler (0 to 6), what its two argument bytes are for that handler,
   the slot ($10 added), the kind, the start argument, the flags and the event it belongs to. */
typedef struct StreamRecord {
    uint16_t position;
    uint8_t handler;
    uint16_t across;                    /* handlers 0 and 5: the object's place across the level's axis */
    uint8_t number;                     /* handlers 1 to 3: the script or list started; 4: the object slot emptied */
    uint8_t target;                     /* handler 1: the script slot; 2 and 3: the list channel */
    uint16_t address;                   /* handler 6: the original's address of the code it calls (named by `call`) */
    uint8_t slot, kind, start_arg, flags, event;
    StreamCall call;                    /* handler 6: the code it calls */
} StreamRecord;
/* The stage overlay's record for a stage section (SetUpObjectsBody): its stream's records, the axis the level runs along (1
   vertical, 2 horizontal with a fixed height) and whether the events' flags are cleared. The records are those of the stream up to
   and including the record that ends it (position $FFFF, the end mark): `count` is how many, the end mark's the last. A section is
   walked by the index of its record. The stream's sections are those the overlay's table gives up to its end; a section past them
   has no stream (the reader stops with a message). */
typedef struct StreamSection {
    const StreamRecord *records;
    unsigned count;                     /* the records, the end mark included */
    uint8_t axis;
    bool clear_event_flags;
} StreamSection;
StreamSection stream_section(unsigned section);

/* ---- the object loop (RunObjects, src/rondo/object/object_loop.c) ---- */
/* The script the loop starts every fourth wave tick, by the cue index (0 to 9). */
uint8_t loop_cue_script(ObjectOverlay overlay, uint8_t index);
/* The skip table of the time-slowing mode `mode` (1 or 2): non-zero skips the object this frame. */
uint8_t loop_slow_skip(ObjectOverlay overlay, unsigned mode, uint8_t index);

#endif
