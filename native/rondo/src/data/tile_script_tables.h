/*
 * tile_script_tables.h: where the stage overlay's tile scripts are (the record's OverlayTileScripts, src/rondo/system/tile_script.c):
 * the overlay's pointer to its table of groups, and the bytes any pointer in the scripts' tables leads to, which lie in the stage
 * overlay's bank or in the objects' banks.
 */
#ifndef RONDO_TILE_SCRIPT_TABLES_H
#define RONDO_TILE_SCRIPT_TABLES_H

#include <stdint.h>

/* The table of groups, each a table of scripts (the stage overlay's pointer at $8014). */
uint16_t tile_script_groups(void);
/* One byte of the overlay's address space at `address` (what the tables and scripts point to). */
uint8_t tile_script_byte(uint16_t address);

#endif
