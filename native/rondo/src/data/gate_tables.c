/*
 * gate_tables.c: the gate's and stage 2's tile pieces' tables (see gate_tables.h). The gate's lie in the stage overlay's bank
 * ($8000 to $9FFF, relative bank 3), the tile pieces' in the objects' banks.
 */
#include "data/gate_tables.h"
#include "data/object_tables.h"

#define GATE_FRAMES 0x99EBu             /* two bytes, by side */
#define GATE_LISTS 0x99EDu              /* and two more */
#define TILE_PIECE_RECORDS 0xB07Eu      /* 16 bytes each: the first is the breaks the piece takes */
#define TILE_PIECE_ENTRIES 0xB0DEu

uint8_t gate_first_frame(unsigned side)
{
    return stage_overlay_byte((uint16_t)(GATE_FRAMES + side));
}

uint8_t gate_list_offset(unsigned side)
{
    return stage_overlay_byte((uint16_t)(GATE_LISTS + side));
}

uint8_t tile_piece_record(uint8_t y, unsigned field)
{
    return overlay_bytes((uint16_t)(TILE_PIECE_RECORDS + y + field))[0];
}

uint8_t tile_piece_entry(uint8_t index)
{
    return overlay_bytes((uint16_t)(TILE_PIECE_ENTRIES + index))[0];
}
