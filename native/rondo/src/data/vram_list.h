/*
 * vram_list.h: a VRAM list as the game holds it (VramListRun and its command streams, src/rondo/system/vram_update.c, the 00C5
 * build): the uploads it comes to, decoded at build time by tools/tablegen (vram.c) in the context the list is read in.
 *
 * A piece is a run of words written from a place on: map entries from a map entry (counted along the rows, made a place at the
 * map's width when the list runs), or tile words from a word of a tile. Its words are its own, except a piece that puts back the
 * video memory the stage kept (SaveVramToRam: system/stage_load.c stage_kept_vram), which takes them from that copy when it runs.
 * The original chose the banks an entry read by the idle flag's bit 0, so a list is decoded for each: `busy` with the bit clear,
 * `idle` with it set.
 */
#ifndef RONDO_VRAM_LIST_H
#define RONDO_VRAM_LIST_H

#include <stdint.h>

#include "npce/npce.h"
#include "data/video_places.h"

typedef struct VramPiece {
    uint8_t in_map;                     /* map entries from `map_entry`, or tile words from `tile` */
    uint8_t kept;                       /* the words come from the stage's kept video memory, from its word `kept_from` */
    uint16_t map_entry;
    TileWord tile;
    uint16_t count;                     /* the entries or words */
    uint16_t kept_from;
    const npce_map_entry *entries;      /* in_map, not kept */
    const uint16_t *words;              /* tile words, not kept */
} VramPiece;

typedef struct VramPieces {
    const VramPiece *pieces;
    uint16_t count;
} VramPieces;

/* A list: its pieces with the idle flag's bit 0 clear, and set. */
typedef struct VramPieceList {
    const VramPieces *busy, *idle;
} VramPieceList;

#endif
