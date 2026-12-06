/*
 * data_internal.h: data/'s own access to the packaged assets. Not for the rest of the game: this is where a disc place
 * is allowed to be a number.
 */
#ifndef RONDO_DATA_INTERNAL_H
#define RONDO_DATA_INTERNAL_H

#include <stdbool.h>
#include <stdint.h>

#include "data/video_tables.h"

/* The resident kernel's bytes the original kept in RAM from $4000 to $7FFF, as the disc holds them (the three boot
   blocks, packaged whole). A table's place in it is the address the original's code reads it at. */
#define KERNEL_FIRST 0x4000u
#define KERNEL_END 0x8000u
uint8_t kernel8(uint32_t at);
uint16_t kernel16(uint32_t at);
uint32_t kernel24(uint32_t at);

/* ---- the game's loaded memory (loaded.c) ----
   The banks the scenes' reads fill, which the original kept in RAM and mapped at three windows. A reader in data/ says
   which bank and which address in it; nothing outside data/ does. */
#define DATA_BANKS 0x80u
#define BANK_BYTES (8u * 1024u)
#define SCENE_WINDOWS 3u
#define SCENE_IMAGE_BYTES 0x6000u       /* the three 8 KB banks the scenes' reads fill, from the first one's start */
#define WINDOW_BASE (32u * 1024u)       /* the first window's address, which the original's pointers into a scene hold */

/* The 8 KB of RAM bank number `bank` (counted from the first bank of the game's RAM); bank n and bank n + 1 lie one after the
   other, as two windows side by side did. */
const uint8_t *loaded_bank(uint8_t bank);
/* The place in the three scene windows the original's address names (WINDOW_BASE on); NULL outside them. Good to the end of
   its window. */
const uint8_t *loaded_window_at(uint16_t address);

/* Where the scene read of op `op` (1 to 7) starts in the scene image (SceneReadDestinations, disc_load.c:955); UINT32_MAX when
   the table puts it outside the image. */
uint32_t scene_read_offset(unsigned op);
/* The banks the scene's op list maps at step `index` (the numbers of its three windows' banks); false when that step is not
   that op. */
bool scene_step_banks(unsigned scene, unsigned index, uint8_t banks[3]);
/* Up to `max` bytes of the resident kernel from the address a pointer of the kernel's own tables holds; returns how many. */
unsigned kernel_bytes(uint16_t address, uint8_t *out, unsigned max);
/* The pointer the scene overlay's call is given for the table offset `offset` (SceneCallTable, disc_load.c:864). */
uint16_t scene_call_pointer(unsigned offset);

/* Where a stage's overlay keeps the section tables the stage start reads (addresses in the overlay, run at $8000): the list channel's list by
   section, the section scripts (two a section), the section order, the records of the stage lists, the VRAM runs' lists, and the entry
   records. */
typedef struct StageTables {
    uint16_t lists, scripts, order, records, vram_runs, entries;
} StageTables;
StageTables stage_tables(uint8_t stage);

/* ---- the objects' overlay and the stage overlay, for the stage tables' readers (object_tables.c) ---- */
/* The bytes of the objects' overlay from `address` ($A000 to $DFFF: banks 8 and 9) for the stage tables' readers in data/ (the
   stage 2 kinds' tables); a place never leaves data/. */
const uint8_t *overlay_bytes(uint16_t address);

/* A byte of the stage overlay ($8000 to $9FFF, bank 3) for the same readers. */
uint8_t stage_overlay_byte(uint16_t address);
/* The stage overlay ($8000 to $9FFF) comes in two builds: the first (stages 0, 2 and 4 to 11, 14) and the long one (stages 12 and 16
   and every secret route), which has $312 more bytes from $933F on, so that everything from there on (code, tables and the code
   addresses tables hold) lies $312 further on. Checked on the disc for all 24 stage overlays (the spawn code at $93B0 or $96C2).
   An address the overlay's own code uses, given as the first build's, is moved to the loaded build's place. */
bool stage_overlay_long(void);
uint16_t stage_overlay_place(uint16_t first_build_address);
/* The 8 KB of a game bank (counted from the first RAM bank, as the scene scripts count them), for a table the original read through a
   window it mapped itself (stage 2's water tiles). */
const uint8_t *object_bank_window(uint8_t bank);

/* The step of a list of copies the entry bytes at `entry` (lying at `place`) hold (video_tables.c). */
CopyStep copy_step_decode(const uint8_t *entry, uint16_t place, unsigned columns);
/* The map place of entry number `entry` counted along the rows of a map `columns` wide, and the tile word of a video memory word address among the tiles. */
MapPlace map_place_of(unsigned entry, unsigned columns);
TileWord tile_word_of(unsigned address);

/* The disc addresses in the records count from the disc's start; track 02's first user sector is this far in. */
#define TRACK_START 0x000F32u

/* The whole of one packaged file into `out` (at most `max` bytes); returns the bytes read, or UINT32_MAX when the file
   is not in the package. */
uint32_t asset_load(const char *path, void *out, uint32_t max);
bool asset_exists(const char *path);

#endif
