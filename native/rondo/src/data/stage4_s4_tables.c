/*
 * stage4_s4_tables.c: the readers of stage 4's fourth slice's tables (stage4_s4_tables.h), over the tables as the game holds them
 * (stage4_s4_data.h, written by tools/tablegen). Each indexes as the original's code did.
 */
#include "data/stage4_s4_data.h"
#include "data/stage4_s4_tables.h"
#include "data/data_internal.h"
#include "system/fault.h"

#define ENTRIES(table) (sizeof(table) / sizeof((table)[0]))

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
    return stage4_s4_data.break_frames[fault_index("stage4_break_frame", "index", arg, ENTRIES(stage4_s4_data.break_frames))];
}

uint8_t stage4_break_wait(uint8_t arg)
{
    return stage4_s4_data.break_waits[fault_index("stage4_break_wait", "index", arg, ENTRIES(stage4_s4_data.break_waits))];
}

uint8_t stage4_break_load_wait(uint8_t arg)
{
    return stage4_s4_data.break_load_waits[fault_index("stage4_break_load_wait", "index", arg, ENTRIES(stage4_s4_data.break_load_waits))];
}

uint8_t stage4_break_become_kind(uint8_t arg)
{
    return stage4_s4_data.break_become_kinds[fault_index("stage4_break_become_kind", "index", arg, ENTRIES(stage4_s4_data.break_become_kinds))];
}

/* Two bytes an argument. */
Stage4BreakBox stage4_break_size(unsigned arg)
{
    return stage4_s4_data.break_sizes[fault_index("stage4_break_size", "index", arg, ENTRIES(stage4_s4_data.break_sizes))];
}

Stage4BreakOffset stage4_break_offset(unsigned arg)
{
    return stage4_s4_data.break_offsets[fault_index("stage4_break_offset", "index", arg, ENTRIES(stage4_s4_data.break_offsets))];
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
