/*
 * data.h: the disc's data as typed tables (docs/rondo/native/PLAN.md section 3, "Disc loads").
 *
 * data_load() reads the packaged assets tools/extract_assets.py wrote from the player's own disc (each input checked by
 * SHA-1) once, at init, through npce_asset_*. Every table's place on the disc is written once, in data/ only; the rest
 * of the game sees each table by what it holds, through a reader, and never a sector, a bank, an address or a file
 * name. The original read each of these tables through a loader routine (src/rondo/system/disc_load.c and
 * stage_load.c); each reader's comment names the routine it was written from.
 *
 * What is here, and what is not (stage 3):
 *   here     the stage tables, the scene records and their op lists, the ADPCM records (loaded, fixed, streamed), the
 *            CD track table, and the tables of the resident kernel the maths reads (the sine and the arctangent);
 *   not yet  the raster effects' tables (the raster area reads them as bytes in steps, raster.c band_table_step_word:
 *            the CSV's word type is not how they are read), the stage overlay's tables (StageMaskOffsets,
 *            StageClearBitLo and Hi), and the palettes and tile sets inside the scenes' reads. Each of these is read
 *            by the routine its area converts, and the reader is added here with it (hand-over note, native/checks/).
 */
#ifndef RONDO_DATA_H
#define RONDO_DATA_H

#include <stdbool.h>
#include <stdint.h>

#include "data/stage_id.h"
#include "data/vram_list.h"

void data_load(void);           /* at init; ends the run with a message when an asset is missing or short */

/* ---- the stage tables (StageLoad, src/rondo/system/stage_load.c:176) ----
   A stage is a StageId (data/stage_id.h): the 17 stages and 15 secret stages the tables name by their typed key. StageLoad loads scene `stage_scene` and scene `stage_second_scene`. */
#define STAGES 17
#define SECRET_STAGES 15

uint8_t stage_scene(StageId stage, unsigned character);   /* the stage's first scene: its table's number plus the character */
uint8_t stage_second_scene(StageId stage);                /* the stage's second scene: its table's number plus 2 */
uint8_t stage_adpcm(StageId stage, unsigned character);   /* the ADPCM sound number: its table's number plus the character (as a byte) */
bool stage_cd_track(StageId stage, unsigned *entry);  /* the CD track entry its music is into *entry; false when the stage names none */

/* ---- the scenes ---- */
#define SCENES 95

/* Call `call` (counted from 0 in the order the scene's steps make them) of scene `scene`'s load for character `character` (0 or 1):
   the VRAM list it runs (SceneCallOverlay: the list at SceneCallTable's pointer, data/scene_call_data.h). */
VramPieceList scene_call(unsigned scene, unsigned character, unsigned call);
unsigned scene_call_count(unsigned scene);              /* the calls scene `scene`'s load makes */

/* ---- ADPCM (AdpcmLoad, AdpcmLoadFixed, AdpcmPlayFromDisc: src/rondo/system/disc_load.c:370, :442, :492) ---- */
#define ADPCM_SOUNDS 54         /* AdpcmRecords' four-byte records: (AdpcmStreamRecords 0x720D - 0x7135) / 4, ram.h:817-818; records naming no sector are unused */
#define ADPCM_STREAMS 7         /* AdpcmStreamRecords' five-byte records: (StageAdpcm 0x7230 - 0x720D) / 5, ram.h:818 and :382 */
#define ADPCM_STREAM_RATE 0x0E  /* the rate code the original gave ad_cplay (disc_load.c CPLAY_MODE) */

uint32_t adpcm_sound_read(unsigned sound, void *out, uint32_t max);
/* The same for the sounds the original played straight from the disc. */
unsigned adpcm_stream_bytes(unsigned sound);        /* the stream's length on the disc in bytes; 0 for a record with no stream */
uint32_t adpcm_stream_read(unsigned sound, void *out, uint32_t max);
/* The one sound the game loads from a place it fixes (AdpcmLoadFixed). */
uint32_t adpcm_fixed_read(void *out, uint32_t max);

/* ---- CD audio (CdTrackTable, CdSearchTrack and play_track: disc_load.c:646, :771) ---- */
#define CD_TRACKS 20

typedef struct CdTrack {
    char asset[24];             /* the track's sound file, for npce_track_open */
    uint32_t start_frame;       /* where the entry starts in that file, in 75ths of a second */
    uint32_t frames;            /* its length as the table gives it (the end less the start) */
} CdTrack;

/* Entry `entry` (< CD_TRACKS) of the table into `out`; false when the entry is unused. */
bool cd_track(unsigned entry, CdTrack *out);

/* ---- the sine and the arctangent (math/trig.c: ScaleBySine, AngleOfFirstQuadrant) ---- */
/* The word the sine's table holds for half-wave step `step` (0 to 127): the sine as 8.8; only its low nine bits are
   multiplied (MultiplyBySineWord). */
uint16_t sine_word(unsigned step);
/* The angle for the vector's four-bit Y and X (each below 16): 0 to 255. */
uint8_t arctangent(unsigned y, unsigned x);

/* ---- the prologue's horses, for the start of stage 1 (world/horse.c) ---- */
#define HORSE_BODY_CELLS 6u
#define CELL_DOTS 16
/* One of the cells of a frame of their gallop that hold the near horse's body: its dots row by row, in the horses' palette. */
void horse_body_cell(unsigned cell, uint8_t dots[CELL_DOTS * CELL_DOTS]);

#endif
