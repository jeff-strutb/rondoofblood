/*
 * stage4_s4_tables.c: the readers of stage 4's fourth slice's tables (stage4_s4_tables.h), over the tables as the game holds them
 * (stage4_s4_data.h, written by tools/tablegen). Each indexes as the original's code did.
 */
#include "data/stage4_s4_data.h"
#include "data/stage4_s4_tables.h"

FrameList stage4_s4_list(Stage4S4List which)
{
    return stage4_s4_data.lists[which];
}

/* Four bytes a dive at four times the dive, the dive a random number masked to three bits. */
Stage4Dive stage4_dive_speed(unsigned dive)
{
    return stage4_s4_data.dives[dive & 7u];
}

uint8_t stage4_break_frame(uint8_t arg)
{
    return stage4_s4_data.break_frames[arg];
}

uint8_t stage4_break_wait(uint8_t arg)
{
    return stage4_s4_data.break_waits[arg];
}

uint8_t stage4_break_load_wait(uint8_t arg)
{
    return stage4_s4_data.break_load_waits[arg];
}

uint8_t stage4_break_become_kind(uint8_t arg)
{
    return stage4_s4_data.break_become_kinds[arg];
}

/* Two bytes an argument at twice the argument, in a byte. */
Stage4BreakBox stage4_break_size(unsigned arg)
{
    return stage4_s4_data.break_sizes[arg & 0x7Fu];
}

Stage4BreakOffset stage4_break_offset(unsigned arg)
{
    return stage4_s4_data.break_offsets[arg & 0x7Fu];
}

uint8_t stage4_torch_script(uint8_t index)
{
    return stage4_s4_data.torch_scripts[index & 1u];
}

/* A byte at the slot number: the chain's eighteen slots, $2D to $3E. */
uint8_t stage4_chain_slot_value(uint8_t slot)
{
    return stage4_s4_data.chain_slot_values[(unsigned)(slot - STAGE4_CHAIN_FIRST_SLOT) % STAGE4_CHAIN_SLOTS];
}

uint8_t stage4_chain_tile(uint8_t index)
{
    return stage4_s4_data.chain_tiles[index & 0x1Fu];
}
