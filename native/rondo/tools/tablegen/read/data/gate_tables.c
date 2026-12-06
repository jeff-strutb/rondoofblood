/*
 * gate_tables.c: the gate's and stage 2's tile pieces' tables (see gate_tables.h). The gate's lie in the stage overlay's bank
 * ($8000 to $9FFF, relative bank 3), the tile pieces' in the objects' banks (their places are the selected copy of the overlay's, object_tables.h).
 */
#include "data/data_internal.h"
#include "data/gate_tables.h"
#include "data/object_tables.h"

uint8_t gate_first_frame(unsigned side)
{
    return stage_overlay_byte((uint16_t)(gate_tables_place() + side));
}

uint8_t gate_list_offset(unsigned side)
{
    return stage_overlay_byte((uint16_t)(gate_tables_place() + 2u + side));
}

uint8_t tile_piece_record(uint8_t y, unsigned field)
{
    return overlay_bytes((uint16_t)(tile_piece_records_place() + y + field))[0];
}

uint8_t tile_piece_entry(uint8_t index)
{
    return overlay_bytes((uint16_t)(tile_piece_entries_place() + index))[0];
}
