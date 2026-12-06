/*
 * stage4_s4_tables.c: the tables of stage 4's fourth slice of objects (stage4_s4_tables.h), at the addresses the original's code
 * read them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/object_tables.h"
#include "data/stage4_s4_tables.h"

#define LIST_BAT 0xD08Fu
#define DIVES 0xD098u
#define LIST_CANDLE 0xD344u
#define LIST_STAND_WITH_BOX 0xD38Eu
#define BREAK_FRAMES 0xD3EAu
#define BREAK_WAITS 0xD3ECu
#define BREAK_LOAD_WAITS 0xD3EEu
#define BREAK_KINDS 0xD3F0u
#define BREAK_SIZES 0xD3F2u
#define BREAK_OFFSETS 0xD3F6u
#define LIST_RISE 0xD524u
#define CHAIN_SLOT_VALUES 0xD68Du
#define CHAIN_TILES 0xD845u
#define LIST_TORCH 0xD8DFu
#define TORCH_SCRIPTS 0xD8EAu

static uint8_t byte_at(unsigned address)
{
    return *overlay_bytes((uint16_t)address);
}

const uint8_t *stage4_s4_list(Stage4S4List which)
{
    static const unsigned lists[] = { LIST_BAT, LIST_CANDLE, LIST_STAND_WITH_BOX, LIST_RISE, LIST_TORCH };

    return overlay_bytes((uint16_t)lists[which]);
}

uint8_t stage4_dive_speed(uint8_t row, unsigned k)
{
    return byte_at(DIVES + row + k);
}

uint8_t stage4_break_frame(uint8_t arg)
{
    return byte_at(BREAK_FRAMES + arg);
}

uint8_t stage4_break_wait(uint8_t arg)
{
    return byte_at(BREAK_WAITS + arg);
}

uint8_t stage4_break_load_wait(uint8_t arg)
{
    return byte_at(BREAK_LOAD_WAITS + arg);
}

uint8_t stage4_break_become_kind(uint8_t arg)
{
    return byte_at(BREAK_KINDS + arg);
}

uint8_t stage4_break_size(uint8_t row, unsigned k)
{
    return byte_at(BREAK_SIZES + row + k);
}

uint8_t stage4_break_offset(uint8_t row, unsigned k)
{
    return byte_at(BREAK_OFFSETS + row + k);
}

uint8_t stage4_torch_script(uint8_t index)
{
    return byte_at(TORCH_SCRIPTS + index);
}

uint8_t stage4_chain_slot_value(uint8_t slot)
{
    return byte_at(CHAIN_SLOT_VALUES + slot);
}

uint8_t stage4_chain_tile(uint8_t index)
{
    return byte_at(CHAIN_TILES + index);
}
