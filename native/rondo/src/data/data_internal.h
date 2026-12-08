/*
 * data_internal.h: data/'s own access to the packaged assets. Not for the rest of the game: this is where a disc place
 * is allowed to be a number.
 */
#ifndef RONDO_DATA_INTERNAL_H
#define RONDO_DATA_INTERNAL_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "data/video_tables.h"

/* The whole of one packaged file into `out` (at most `max` bytes); returns the bytes read, or UINT32_MAX when the file
   is not in the package. */
uint32_t asset_load(const char *path, void *out, uint32_t max);

/* A reader's index checked against its table's entries: a value outside prints the reader, the value and the limit and ends the run. */
static inline unsigned data_index(unsigned index, unsigned count, const char *reader)
{
    if (index >= count) {
        fprintf(stderr, "rondo: %s: index %u, the table has %u entries\n", reader, index, count);
        exit(1);
    }
    return index;
}

#endif
