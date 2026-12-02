/*
 * tile_script_tables.c: the tile scripts' place in the overlay (see tile_script_tables.h).
 */
#include "data/object_tables.h"
#include "data/tile_script_tables.h"

#define TILE_SCRIPTS_POINTER 0x8014u    /* the stage overlay's pointer to its tile scripts */
#define OBJECT_BANKS_FIRST 0xA000u      /* from here an address is in the objects' two banks, below it in the stage overlay's */

uint8_t tile_script_byte(uint16_t address)
{
    if (address >= OBJECT_BANKS_FIRST)
        return overlay_bytes(address)[0];
    return stage_overlay_byte(address);
}

uint16_t tile_script_groups(void)
{
    return (uint16_t)(tile_script_byte(TILE_SCRIPTS_POINTER) | tile_script_byte(TILE_SCRIPTS_POINTER + 1u) << 8);
}
