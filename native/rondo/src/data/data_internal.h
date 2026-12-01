/*
 * data_internal.h: data/'s own access to the packaged assets. Not for the rest of the game: this is where a disc place
 * is allowed to be a number.
 */
#ifndef RONDO_DATA_INTERNAL_H
#define RONDO_DATA_INTERNAL_H

#include <stdbool.h>
#include <stdint.h>

/* The resident kernel's bytes the original kept in RAM from $4000 to $7FFF, as the disc holds them (the three boot
   blocks, packaged whole). A table's place in it is the address the original's code reads it at. */
#define KERNEL_FIRST 0x4000u
#define KERNEL_END 0x8000u
uint8_t kernel8(uint32_t at);
uint16_t kernel16(uint32_t at);
uint32_t kernel24(uint32_t at);

/* The disc addresses in the records count from the disc's start; track 02's first user sector is this far in. */
#define TRACK_START 0x000F32u

/* The whole of one packaged file into `out` (at most `max` bytes); returns the bytes read, or UINT32_MAX when the file
   is not in the package. */
uint32_t asset_load(const char *path, void *out, uint32_t max);
bool asset_exists(const char *path);

#endif
