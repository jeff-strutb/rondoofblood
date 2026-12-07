/*
 * stage2_c_tables.c: the readers of stage 2's slice C tables (stage2_c_tables.h), over the tables as the game holds them
 * (stage2_data.h, written by tools/tablegen). Each indexes as the original's code did: an index in a byte where it took one, so a
 * reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage2_c_tables.h"
#include "data/stage2_data.h"

#define ENTRIES(table) (sizeof(table) / sizeof((table)[0]))

/* An index past the table's entries: the tables hold the original's own entries (tools/tablegen gen_stage2.c says where each ends
   and what the game passes), so a bigger index is a fault of the caller. */
static unsigned checked(const char *reader, unsigned index, unsigned entries)
{
    if (index >= entries) {
        fprintf(stderr, "rondo: %s: index %u is past the table's %u entries\n", reader, index, entries);
        exit(1);
    }
    return index;
}

/* The record of the piece (its start argument): a record of sixteen bytes in the original. */
Stage2PieceRecord stage2_piece_record(unsigned piece)
{
    return stage2_data.c_piece_records[checked("stage2_piece_record", piece, ENTRIES(stage2_data.c_piece_records))];
}

/* The speed pair of the piece's record for the hit (less one): the pair among the five that the record's bytes 6 to 15 hold. */
Stage2PieceSpeed stage2_piece_speed(unsigned piece, unsigned hit_less_1)
{
    unsigned record = checked("stage2_piece_speed (record)", piece, ENTRIES(stage2_data.c_piece_speeds));

    return stage2_data.c_piece_speeds[record][checked("stage2_piece_speed (hit)", hit_less_1, ENTRIES(stage2_data.c_piece_speeds[0]))];
}

bool stage2_piece_takes_hit(unsigned row, unsigned hit)
{
    return stage2_data.c_piece_takes_hit[checked("stage2_piece_takes_hit", row * 16u + hit, ENTRIES(stage2_data.c_piece_takes_hit))] != 0;
}

uint8_t stage2_piece_slot_frame(uint8_t index)
{
    return stage2_data.c_piece_slot_frames[checked("stage2_piece_slot_frame", index, ENTRIES(stage2_data.c_piece_slot_frames))];
}

uint16_t stage2_piece_slot_speed_x(uint8_t index)
{
    return stage2_data.c_piece_slot_speeds_x[checked("stage2_piece_slot_speed_x", index, ENTRIES(stage2_data.c_piece_slot_speeds_x))];
}

uint16_t stage2_piece_slot_speed_y(uint8_t index)
{
    return stage2_data.c_piece_slot_speeds_y[checked("stage2_piece_slot_speed_y", index, ENTRIES(stage2_data.c_piece_slot_speeds_y))];
}

uint8_t stage2_bubble_first_row(uint8_t start_arg)
{
    return stage2_data.c_bubble_first_rows[checked("stage2_bubble_first_row", start_arg, ENTRIES(stage2_data.c_bubble_first_rows))];
}

/* The motion of the entry: its place plus its first row's entry. */
Stage2BubbleMotion stage2_bubble_motion(unsigned entry)
{
    return stage2_data.c_bubble_motions[checked("stage2_bubble_motion", entry, ENTRIES(stage2_data.c_bubble_motions))];
}

/* The word of the place. */
uint16_t stage2_bubble_swing(unsigned place)
{
    return stage2_data.c_bubble_swings[checked("stage2_bubble_swing", place, ENTRIES(stage2_data.c_bubble_swings))];
}

FrameList stage2_bubble_list(void)
{
    return stage2_data.c_bubble_list;
}

uint8_t stage2_chain_piece(uint8_t index)
{
    return stage2_data.c_chain_pieces[checked("stage2_chain_piece", index, ENTRIES(stage2_data.c_chain_pieces))];
}

uint8_t stage2_chain_frame(uint8_t index)
{
    return stage2_data.c_chain_frames[checked("stage2_chain_frame", index, ENTRIES(stage2_data.c_chain_frames))];
}

/* The head's list number is 0, then 1 and 2 as the head moves on (object/stage2_c_chain.c head_attacks, once each). */
FrameList stage2_head_list(unsigned number)
{
    if (number >= STAGE2_C_HEAD_LISTS) {
        fprintf(stderr, "rondo: stage 2's head has no list %u\n", number);
        exit(1);
    }
    return stage2_data.c_head_lists[number];
}

uint8_t stage2_segment_wait(uint8_t index)
{
    return stage2_data.c_segment_waits[checked("stage2_segment_wait", index, ENTRIES(stage2_data.c_segment_waits))];
}

uint8_t stage2_segment_kind(uint8_t index)
{
    return stage2_data.c_segment_kinds[checked("stage2_segment_kind", index, ENTRIES(stage2_data.c_segment_kinds))];
}

uint8_t stage2_segment_sound(uint8_t index)
{
    return stage2_data.c_segment_sounds[checked("stage2_segment_sound", index, ENTRIES(stage2_data.c_segment_sounds))];
}

/* The place of the count: the X word, then the Y word. */
Stage2Point stage2_remains_place(unsigned count)
{
    return stage2_data.c_remains_places[checked("stage2_remains_place", count, ENTRIES(stage2_data.c_remains_places))];
}

FrameList stage2_wobbling_list(void)
{
    return stage2_data.c_wobbling_list;
}

/* The word at the slot's low two bits (0 to 3). */
uint16_t stage2_wobbling_drift(unsigned low_bits)
{
    return stage2_data.c_wobbling_drifts[checked("stage2_wobbling_drift", low_bits, ENTRIES(stage2_data.c_wobbling_drifts))];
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

/* The word at a random number's low three bits (the pick, 0 to 7): the table holds four words, and the original reads the four after
   them (code, in the original) for the picks 4 to 7 (stage02_objects_g.c:321-323), which c_drip_offsets_past holds. */
uint16_t stage2_drip_offset(unsigned pick)
{
    if (pick >= 8u) {
        fprintf(stderr, "rondo: stage2_drip_offset: pick %u, past the eight words read\n", pick);
        exit(1);
    }
    if (pick < ENTRIES(stage2_data.c_drip_offsets))
        return stage2_data.c_drip_offsets[pick];
    return stage2_data.c_drip_offsets_past[checked("stage2_drip_offset", pick - (unsigned)ENTRIES(stage2_data.c_drip_offsets), ENTRIES(stage2_data.c_drip_offsets_past))];
}

uint8_t stage2_spawn_row(uint8_t start_arg)
{
    return stage2_data.c_spawn_rows[checked("stage2_spawn_row", start_arg, ENTRIES(stage2_data.c_spawn_rows))];
}

/* The point of the entry: the point's count (0 to 7) plus the row's first entry. */
Stage2Point stage2_spawn_point(unsigned entry)
{
    return stage2_data.c_spawn_points[checked("stage2_spawn_point", entry, ENTRIES(stage2_data.c_spawn_points))];
}

FrameList stage2_sink_list(void)
{
    return stage2_data.c_sink_list;
}

FrameList stage2_wait_list(void)
{
    return stage2_data.c_wait_list;
}
