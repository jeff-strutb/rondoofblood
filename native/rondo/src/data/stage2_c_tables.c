/*
 * stage2_c_tables.c: the readers of stage 2's slice C tables (stage2_c_tables.h), over the tables as the game holds them
 * (stage2_data.h, written by tools/tablegen). Each indexes as the original's code did: an index in a byte where it took one, so a
 * reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage2_c_tables.h"
#include "data/stage2_data.h"

/* The piece's place is its start argument times sixteen in a byte, so a multiple of sixteen: a record of sixteen bytes. */
Stage2PieceRecord stage2_piece_record(uint8_t place)
{
    return stage2_data.c_piece_records[place >> 4];
}

/* The speed pair at the byte `speeds`, which is twice (hits less one) plus the place, in a byte: both even, so always even. */
Stage2PieceSpeed stage2_piece_speed(uint8_t speeds)
{
    return stage2_data.c_piece_speeds[speeds >> 1];
}

bool stage2_piece_takes_hit(uint8_t row)
{
    return stage2_data.c_piece_takes_hit[row] != 0;
}

uint8_t stage2_piece_slot_frame(uint8_t index)
{
    return stage2_data.c_piece_slot_frames[index];
}

uint16_t stage2_piece_slot_speed_x(uint8_t index)
{
    return stage2_data.c_piece_slot_speeds_x[index];
}

uint16_t stage2_piece_slot_speed_y(uint8_t index)
{
    return stage2_data.c_piece_slot_speeds_y[index];
}

uint8_t stage2_bubble_first_row(uint8_t start_arg)
{
    return stage2_data.c_bubble_first_rows[start_arg];
}

Stage2BubbleMotion stage2_bubble_motion(uint8_t row)
{
    return stage2_data.c_bubble_motions[row];
}

/* The word at the place doubled in a byte, so at an even byte. */
uint16_t stage2_bubble_swing(uint8_t row)
{
    return stage2_data.c_bubble_swings[row >> 1];
}

FrameList stage2_bubble_list(void)
{
    return stage2_data.c_bubble_list;
}

uint8_t stage2_chain_piece(uint8_t index)
{
    return stage2_data.c_chain_pieces[index];
}

uint8_t stage2_chain_frame(uint8_t index)
{
    return stage2_data.c_chain_frames[index];
}

/* The head's list number is 0, then 1 and 2 as the head moves on (object/stage2_c_chain.c head_attacks, once each): `row` is it
   doubled in a byte. */
FrameList stage2_head_list(uint8_t row)
{
    unsigned number = (unsigned)(row >> 1);

    if (number >= STAGE2_C_HEAD_LISTS) {
        fprintf(stderr, "rondo: stage 2's head has no list %u\n", number);
        exit(1);
    }
    return stage2_data.c_head_lists[number];
}

uint8_t stage2_segment_wait(uint8_t index)
{
    return stage2_data.c_segment_waits[index];
}

uint8_t stage2_segment_kind(uint8_t index)
{
    return stage2_data.c_segment_kinds[index];
}

uint8_t stage2_segment_sound(uint8_t index)
{
    return stage2_data.c_segment_sounds[index];
}

/* Four bytes a place at the count times four in a byte: the X word, then the Y word. */
Stage2Point stage2_remains_place(uint8_t row)
{
    return stage2_data.c_remains_places[row >> 2];
}

FrameList stage2_wobbling_list(void)
{
    return stage2_data.c_wobbling_list;
}

/* The word at the slot's low two bits doubled, so at 0, 2, 4 or 6. */
uint16_t stage2_wobbling_drift(uint8_t row)
{
    return stage2_data.c_wobbling_drifts[(row >> 1) & 3u];
}

/* The original took the third list for any number past 1. */
FrameList stage2_flier_list(unsigned which)
{
    return stage2_data.c_flier_lists[which > 2u ? 2u : which];
}

FrameList stage2_bubble_picture_list(void)
{
    return stage2_data.c_bubble_picture_list;
}

/* The word at a random number's low three bits doubled. */
uint16_t stage2_drip_offset(uint8_t row)
{
    return stage2_data.c_drip_offsets[(row >> 1) & 7u];
}

uint8_t stage2_spawn_row(uint8_t start_arg)
{
    return stage2_data.c_spawn_rows[start_arg];
}

Stage2Point stage2_spawn_point(uint8_t index)
{
    return stage2_data.c_spawn_points[index];
}

FrameList stage2_sink_list(void)
{
    return stage2_data.c_sink_list;
}

FrameList stage2_wait_list(void)
{
    return stage2_data.c_wait_list;
}
