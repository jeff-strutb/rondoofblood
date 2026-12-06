/*
 * data_internal.h: data/'s own access to the packaged assets. Not for the rest of the game: this is where a disc place
 * is allowed to be a number.
 */
#ifndef RONDO_DATA_INTERNAL_H
#define RONDO_DATA_INTERNAL_H

#include <stdbool.h>
#include <stdint.h>

#include "data/video_tables.h"

/* The map place of entry number `entry` counted along the rows of a map `columns` wide, and the tile word of a video memory word address among the tiles. */
MapPlace map_place_of(unsigned entry, unsigned columns);
TileWord tile_word_of(unsigned address);

/* The whole of one packaged file into `out` (at most `max` bytes); returns the bytes read, or UINT32_MAX when the file
   is not in the package. */
uint32_t asset_load(const char *path, void *out, uint32_t max);
bool asset_exists(const char *path);

#endif
