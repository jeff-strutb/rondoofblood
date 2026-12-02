/*
 * stage2_c_tables.c: the tables of stage 2's objects of slice C (stage2_c_tables.h), at the addresses the original's code
 * read them at, in the two banks of the stage's object overlay.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage2_c_tables.h"

#define WINDOW_FIRST 0xA000u            /* the overlay's first bank is mapped here, the second 8 KB on */
#define WINDOW_SECOND 0xC000u
#define WINDOW_END 0xE000u
#define BANK_BYTES 0x2000u

static const uint8_t *bank_first;
static const uint8_t *bank_second;

void stage2_c_tables_bind(const uint8_t *first, const uint8_t *second)
{
    bank_first = first;
    bank_second = second;
}

/* The overlay's byte at a run address from $A000 to $DFFF. */
static const uint8_t *at(uint16_t address)
{
    if (!bank_first || !bank_second || address < WINDOW_FIRST || address >= WINDOW_END) {
        fprintf(stderr, "data: stage 2's overlay is not bound or %04X lies outside it\n", address);
        exit(1);
    }
    return address < WINDOW_SECOND ? bank_first + (address - WINDOW_FIRST) : bank_second + (address - WINDOW_SECOND);
}

static uint8_t byte_at(uint16_t address)
{
    return *at(address);
}

static uint16_t word_at(uint16_t address)
{
    return (uint16_t)(byte_at(address) | byte_at((uint16_t)(address + 1u)) << 8);
}

#define PIECE_RECORDS 0xB07Fu
#define PIECE_TAKES 0xB0DEu
#define PIECE_SLOT_FRAMES 0xC85Eu
#define PIECE_SLOT_X_SPEEDS 0xC864u
#define PIECE_SLOT_Y_SPEEDS 0xC870u
#define BUBBLE_ROWS 0xC97Cu
#define BUBBLE_MOTION 0xCAE4u
#define BUBBLE_SWING 0xCB04u
#define BUBBLE_LIST 0xCAD9u
#define CHAIN_PIECES 0xCE67u
#define CHAIN_FRAMES 0xCE6Fu
#define HEAD_LISTS 0xCEBBu
#define SEGMENT_WAITS 0xD2A6u
#define SEGMENT_KINDS 0xD2AEu
#define SEGMENT_SOUNDS 0xD2D6u
#define REMAINS_PLACES 0xD2B6u
#define WOBBLING_LIST 0xCE9Fu
#define WOBBLING_DRIFT 0xD386u
#define FLIER_LISTS_FIRST 0xD4C4u
#define FLIER_LISTS_SECOND 0xD4C9u
#define FLIER_LISTS_THIRD 0xD4D0u
#define BUBBLE_PICTURE_LIST 0xD4DBu
#define DRIP_OFFSETS 0xD72Cu
#define SPAWN_ROWS 0xC97Au
#define SPAWN_PLACES 0xCA99u
#define SINK_LIST 0xC8D0u
#define WAIT_LIST 0xD443u

uint8_t stage2_piece_record_byte(int offset, uint8_t place)
{
    return byte_at((uint16_t)(PIECE_RECORDS + offset + place));
}

bool stage2_piece_takes_hit(uint8_t row)
{
    return byte_at((uint16_t)(PIECE_TAKES + row)) != 0;
}

uint8_t stage2_piece_slot_frame(uint8_t index)
{
    return byte_at((uint16_t)(PIECE_SLOT_FRAMES + index));
}

uint16_t stage2_piece_slot_speed_x(uint8_t index)
{
    return word_at((uint16_t)(PIECE_SLOT_X_SPEEDS + 2u * index));
}

uint16_t stage2_piece_slot_speed_y(uint8_t index)
{
    return word_at((uint16_t)(PIECE_SLOT_Y_SPEEDS + 2u * index));
}

uint8_t stage2_bubble_first_row(uint8_t start_arg)
{
    return byte_at((uint16_t)(BUBBLE_ROWS + start_arg));
}

uint8_t stage2_bubble_motion(uint8_t row, unsigned k)
{
    return byte_at((uint16_t)(BUBBLE_MOTION + row + k));
}

uint8_t stage2_bubble_swing(uint8_t row, unsigned k)
{
    return byte_at((uint16_t)(BUBBLE_SWING + row + k));
}

const uint8_t *stage2_bubble_list(void)
{
    return at(BUBBLE_LIST);
}

uint8_t stage2_chain_piece(uint8_t index)
{
    return byte_at((uint16_t)(CHAIN_PIECES + index));
}

uint8_t stage2_chain_frame(uint8_t index)
{
    return byte_at((uint16_t)(CHAIN_FRAMES + index));
}

const uint8_t *stage2_head_list(uint8_t row)
{
    return at(word_at((uint16_t)(HEAD_LISTS + row)));
}

uint8_t stage2_segment_wait(uint8_t index)
{
    return byte_at((uint16_t)(SEGMENT_WAITS + index));
}

uint8_t stage2_segment_kind(uint8_t index)
{
    return byte_at((uint16_t)(SEGMENT_KINDS + index));
}

uint8_t stage2_segment_sound(uint8_t index)
{
    return byte_at((uint16_t)(SEGMENT_SOUNDS + index));
}

uint8_t stage2_remains_place(uint8_t row, unsigned k)
{
    return byte_at((uint16_t)(REMAINS_PLACES + row + k));
}

const uint8_t *stage2_wobbling_list(void)
{
    return at(WOBBLING_LIST);
}

uint8_t stage2_wobbling_drift(uint8_t row, unsigned k)
{
    return byte_at((uint16_t)(WOBBLING_DRIFT + row + k));
}

const uint8_t *stage2_flier_list(unsigned which)
{
    return at(which == 0 ? FLIER_LISTS_FIRST : which == 1 ? FLIER_LISTS_SECOND : FLIER_LISTS_THIRD);
}

const uint8_t *stage2_bubble_picture_list(void)
{
    return at(BUBBLE_PICTURE_LIST);
}

uint8_t stage2_drip_offset(uint8_t row, unsigned k)
{
    return byte_at((uint16_t)(DRIP_OFFSETS + row + k));
}

uint8_t stage2_spawn_row(uint8_t start_arg)
{
    return byte_at((uint16_t)(SPAWN_ROWS + start_arg));
}

uint8_t stage2_spawn_place(uint8_t index, unsigned k)
{
    return byte_at((uint16_t)(SPAWN_PLACES + index + k));
}

const uint8_t *stage2_sink_list(void)
{
    return at(SINK_LIST);
}

const uint8_t *stage2_wait_list(void)
{
    return at(WAIT_LIST);
}
