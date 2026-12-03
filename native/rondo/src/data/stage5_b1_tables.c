/*
 * stage5_b1_tables.c: the tables of zStage 5's objects of the first part of stage05_objects_b (stage5_b1_tables.h), at the
 * addresses the original's code read them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/object_tables.h"
#include "data/stage5_b1_tables.h"

#define TOSS_KINDS 0xBB35u
#define SCATTER_ROWS 0xBE93u

static uint8_t byte_at(unsigned address)
{
    return *overlay_bytes((uint16_t)address);
}

uint8_t stage5_toss_kind(uint8_t count)
{
    return byte_at(TOSS_KINDS + count);
}

uint8_t stage5_scatter_byte(uint8_t piece, unsigned k)
{
    return byte_at(SCATTER_ROWS + ((unsigned)piece << 2) + k);
}
