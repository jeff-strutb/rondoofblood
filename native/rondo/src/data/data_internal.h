/*
 * data_internal.h: data/'s own access to the packaged assets. Not for the rest of the game: this is where a disc place
 * is allowed to be a number.
 */
#ifndef RONDO_DATA_INTERNAL_H
#define RONDO_DATA_INTERNAL_H

#include <stdbool.h>
#include <stdint.h>
#include "data/video_tables.h"
#include "system/fault.h"

/* The whole of one packaged file into `out` (at most `max` bytes); returns the bytes read, or UINT32_MAX when the file
   is not in the package. */
uint32_t asset_load(const char *path, void *out, uint32_t max);

/* A reader's index checked against its table's entries: `index` when inside, else a fault (system/fault.h) and the first entry. */
static inline unsigned data_index(unsigned index, unsigned count, const char *reader)
{
    return fault_index(reader, "index", index, count);
}

#endif
