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

void data_load(void);           /* at init; ends the run with a message when an asset is missing or short */

/* ---- the stage tables (StageLoad, src/rondo/system/stage_load.c:176) ----
   A stage is its index (0 to 16; the original's zStage with bit 7 and bit 6 taken off) and whether it is a secret stage
   (0 to 14). StageLoad loads scene `stage_scene_base + character` and scene `stage_scene_base + 2`. */
#define STAGES 17
#define SECRET_STAGES 15
#define NO_CD_TRACK 0xFF

uint8_t stage_scene_base(unsigned stage, bool secret);  /* the scene number its two scenes are counted from */
uint8_t stage_adpcm_base(unsigned stage, bool secret);  /* the ADPCM sound number; the character is added to it */
uint8_t stage_cd_track(unsigned stage, bool secret);    /* the CD track entry its music is, or NO_CD_TRACK */

/* ---- the scenes (LoadSceneScript and its op list, src/rondo/system/disc_load.c:982 scene_ops, :1064) ----
   A scene is a list of steps run in order: reads of the disc into the places the scene's code expects, calls of the
   scene's overlay, the copy of its tiles. `destination` is the original's op number, which names which of the scenes'
   read destinations the sectors went to (the meaning of each is the converter's, stage 5, from the code that uses
   what the read held); `sectors` how many 2,048-byte sectors the read is; scene_read() gives their bytes. */
#define SCENES 95

typedef enum SceneStepKind {
    SCENE_STEP_MAP_BANKS = 0,   /* the original's bank mapping: nothing in the native game, listed for the record */
    SCENE_STEP_READ,            /* op 1 to $7F: sectors read to a destination */
    SCENE_STEP_CALL_TWO,        /* op $80: the overlay's first and second calls */
    SCENE_STEP_COPY_TILES,      /* op $81: the scene's $1400 bytes of tiles copied */
    SCENE_STEP_CALL_BY_SCENE,   /* op $82: the overlay's call the scene's number picks */
    SCENE_STEP_CALL_ONE         /* op $83: the overlay's second call */
} SceneStepKind;

typedef struct SceneStep {
    SceneStepKind kind;
    uint8_t destination;        /* SCENE_STEP_READ only */
    uint8_t sectors;            /* SCENE_STEP_READ only */
    char asset[28];             /* SCENE_STEP_READ only: the packaged bytes of the read, for scene_read */
} SceneStep;

/* The steps of scene `scene` (< SCENES) into `out`, up to `max`; returns how many the scene has (an op the loader
   does not know ends the list, as it did). */
unsigned scene_steps(unsigned scene, SceneStep *out, unsigned max);
/* A read step's bytes into `out`; returns how many it wrote (the step's sectors x 2,048, or less when `max` is). */
uint32_t scene_read(const SceneStep *step, void *out, uint32_t max);

/* What running a scene's steps does to the game's loaded memory (data/loaded.c; the scene loader says which step, and what
   the memory is, where it lies and how it is mapped stay here). `scene` is the scene's number, `index` the step's place in its
   list. */
void scene_map_banks(unsigned scene, unsigned index);               /* a SCENE_STEP_MAP_BANKS step */
void scene_read_step(unsigned scene, const SceneStep *step);        /* a SCENE_STEP_READ step: its sectors into the place its op names */
void scene_copy_tiles(void);                                        /* the SCENE_STEP_COPY_TILES step */
/* A scene script's command 15 (SceneCommandLoadBanks, EndingCommandLoadBanks): block `block` (0 to 3) of the 64 KB of ADPCM
   memory, the 16 KB from `block` times $4000, into the two RAM banks the original read it into. */
#define ADPCM_BANK_BLOCKS 4u
#define ADPCM_BANK_BLOCK_BYTES 0x4000u
void scene_banks_from_adpcm(unsigned block, const uint8_t *bytes);

/* A list of video-memory uploads in the original's own format (a VRAM list); opaque outside data/: the video area hands it back
   to vram_list_uploads (data/video_tables.h) to get the uploads it holds. */
typedef struct VramList { const uint8_t *entries; } VramList;
/* The VRAM list the scene overlay's call at table offset `offset` is given (SceneCallOverlay: SceneCallTable); an empty list when
   the table's pointer names nothing. */
VramList scene_call_list(unsigned offset);

/* ---- ADPCM (AdpcmLoad, AdpcmLoadFixed, AdpcmPlayFromDisc: src/rondo/system/disc_load.c:370, :442, :492) ---- */
#define ADPCM_SOUNDS 54         /* the room the table has (the next table follows); records naming no sector are unused */
#define ADPCM_STREAMS 13
#define ADPCM_SECTOR_BYTES 2048
#define ADPCM_FIXED_SECTORS 0x20
#define ADPCM_STREAM_RATE 0x0E  /* the rate code the original gave ad_cplay (disc_load.c CPLAY_MODE) */

/* The sectors of loaded sound `sound` (< ADPCM_SOUNDS), or 0 when its record names none. */
unsigned adpcm_sound_sectors(unsigned sound);
uint32_t adpcm_sound_read(unsigned sound, void *out, uint32_t max);
/* The same for the sounds the original played straight from the disc. */
unsigned adpcm_stream_sectors(unsigned sound);
uint32_t adpcm_stream_read(unsigned sound, void *out, uint32_t max);
/* The one sound the game loads from a place it fixes (AdpcmLoadFixed): ADPCM_FIXED_SECTORS sectors. */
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

/* ---- the save file (SaveProgress, src/rondo/system/game_mode.c:758; SaveSlotOffsets) ---- */
/* Where slot `slot` (< 3) lies in the save file: its bytes' offset (state.h's SAVE_* are offsets inside a slot). */
uint8_t save_slot_offset(unsigned slot);

/* ---- the sine and the arctangent (math/trig.c: ScaleBySine, AngleOfFirstQuadrant) ---- */
/* The word the sine's table holds for half-wave step `step` (0 to 127): the sine as 8.8; only its low nine bits are
   multiplied (MultiplyBySineWord). */
uint16_t sine_word(unsigned step);
/* The angle for the pair of four-bit values (the vector's Y high, its X low): 0 to 255 (the 256 entries). */
uint8_t arctangent_nibbles(uint8_t y_and_x);

/* Bytes written into one of the game's RAM banks, from `offset` in it (what the original's own stores into those banks did; the copy
   of video memory SaveVramToRam keeps in bank 0, which the stage's VRAM lists read back). */
void loaded_bank_put(uint8_t bank, unsigned offset, const uint8_t *bytes, unsigned count);

#endif
