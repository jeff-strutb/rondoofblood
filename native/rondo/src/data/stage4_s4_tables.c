/*
 * stage4_s4_tables.c: the readers of stage 4's fourth slice's tables (stage4_s4_tables.h), over the tables as the game holds them
 * (stage4_s4_data.h, written by tools/tablegen). Each indexes as the original's code did.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage4_s4_data.h"
#include "data/stage4_s4_tables.h"
#include "data/data_internal.h"

#define ENTRIES(table) (sizeof(table) / sizeof((table)[0]))

/* An index past the table's entries: the tables hold the original's own entries (tools/tablegen gen_stage4.c says where each ends
   and what the stream gives), so a bigger index is a fault of the caller. */
static unsigned checked(const char *reader, unsigned index, unsigned entries)
{
    if (index >= entries) {
        fprintf(stderr, "rondo: %s: index %u is past the table's %u entries\n", reader, index, entries);
        exit(1);
    }
    return index;
}

FrameList stage4_s4_list(Stage4S4List which)
{
    return stage4_s4_data.lists[which];
}

/* Four bytes a dive at four times the dive, the dive a random number masked to three bits. */
Stage4Dive stage4_dive_speed(unsigned dive)
{
    return stage4_s4_data.dives[data_index(dive, 8u, __func__)];
}

uint8_t stage4_break_frame(uint8_t arg)
{
    return stage4_s4_data.break_frames[checked("stage4_break_frame", arg, ENTRIES(stage4_s4_data.break_frames))];
}

uint8_t stage4_break_wait(uint8_t arg)
{
    return stage4_s4_data.break_waits[checked("stage4_break_wait", arg, ENTRIES(stage4_s4_data.break_waits))];
}

uint8_t stage4_break_load_wait(uint8_t arg)
{
    return stage4_s4_data.break_load_waits[checked("stage4_break_load_wait", arg, ENTRIES(stage4_s4_data.break_load_waits))];
}

uint8_t stage4_break_become_kind(uint8_t arg)
{
    return stage4_s4_data.break_become_kinds[checked("stage4_break_become_kind", arg, ENTRIES(stage4_s4_data.break_become_kinds))];
}

/* Two bytes an argument. */
Stage4BreakBox stage4_break_size(unsigned arg)
{
    return stage4_s4_data.break_sizes[checked("stage4_break_size", arg, ENTRIES(stage4_s4_data.break_sizes))];
}

Stage4BreakOffset stage4_break_offset(unsigned arg)
{
    return stage4_s4_data.break_offsets[checked("stage4_break_offset", arg, ENTRIES(stage4_s4_data.break_offsets))];
}

uint8_t stage4_torch_script(uint8_t index)
{
    return stage4_s4_data.torch_scripts[data_index(index, 2u, __func__)];
}

/* A byte at the slot number: the chain's eighteen slots, $2D to $3E. */
uint8_t stage4_chain_slot_value(uint8_t slot)
{
    return stage4_s4_data.chain_slot_values[data_index((unsigned)(slot - STAGE4_CHAIN_FIRST_SLOT), STAGE4_CHAIN_SLOTS, __func__)];
}

uint8_t stage4_chain_kind(uint8_t index)
{
    return stage4_s4_data.chain_kinds[data_index(index, 32u, __func__)];
}

uint8_t stage4_chain_tile(uint8_t index)
{
    return stage4_s4_data.chain_tiles[data_index(index, 32u, __func__)];
}
