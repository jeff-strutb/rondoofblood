/*
 * tile_script_tables.c: the tile scripts' place in the overlay (see tile_script_tables.h).
 */
#include "data/data_internal.h"
#include "data/object_tables.h"
#include "data/tile_script_tables.h"

#define TILE_SCRIPTS_POINTER 0x8014u    /* the stage overlay's pointer to its tile scripts */
#define OBJECT_BANKS_FIRST 0xA000u      /* from here an address is in the objects' two banks, below it in the stage overlay's */

/* One byte of the overlay's address space at `address` (what the tables and scripts point to). */
static uint8_t script_byte(uint16_t address)
{
    if (address >= OBJECT_BANKS_FIRST)
        return overlay_bytes(address)[0];
    return stage_overlay_byte(address);
}

static uint16_t script_word(uint16_t address)
{
    return (uint16_t)(script_byte(address) | script_byte((uint16_t)(address + 1u)) << 8);
}

TileScript tile_script_find(uint8_t group, uint8_t item)
{
    uint16_t groups = script_word(TILE_SCRIPTS_POINTER);
    uint16_t scripts = script_word((uint16_t)(groups + (uint8_t)(group << 1)));
    TileScript script = { script_word((uint16_t)(scripts + (uint8_t)(item << 1))) };

    return script;
}

uint8_t tile_script_next(TileScript *script)
{
    return script_byte(script->at++);
}

MapPlace tile_script_map_place(TileScript *script)
{
    unsigned low = tile_script_next(script);

    return map_place_of(low | (unsigned)tile_script_next(script) << 8, SCREEN_MAP_COLUMNS);
}

void tile_script_jump(TileScript *script)
{
    script->at = script_word(script->at);
}
