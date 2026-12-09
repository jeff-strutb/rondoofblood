/*
 * stage10_g4_tables.c: the readers of the tables of stage 10's objects' overlay that kinds $41 to $4A read (stage10_g4_tables.h),
 * over the tables as the game holds them (stage10_g4_data.h, written by tools/tablegen). Each indexes as the original's code did:
 * an index in a byte where it took one (a word at twice an index in a byte is one of 128, four bytes at four times one of 64).
 */
#include "data/data_internal.h"
#include "data/stage10_g4_data.h"
#include "data/stage10_g4_tables.h"
#include "system/fault.h"

#define SCOUT_FIRST_BOX_FRAME 0x74u

FrameList g4_lead_land_list(void) { return stage10_g4_data.lead_land_list; }
FrameList g4_lead_walk_list(void) { return stage10_g4_data.lead_walk_list; }
FrameList g4_lead_turn_list(void) { return stage10_g4_data.lead_turn_list; }
FrameList g4_lead_bob_list(void) { return stage10_g4_data.lead_bob_list; }
int16_t g4_lead_walk_speed(unsigned way) { return stage10_g4_data.lead_walk_speeds[fault_index("g4_lead_walk_speed", "index", way, 2u)]; }
uint8_t g4_lead_turn(unsigned facing) { return stage10_g4_data.lead_turns[fault_index("g4_lead_turn", "index", facing, 2u)]; }
uint16_t g4_lead_offset(unsigned pick) { return stage10_g4_data.lead_offsets[fault_index("g4_lead_offset", "index", pick, 2u)]; }

uint8_t g4_piece_frame(unsigned index) { return stage10_g4_data.piece_frames[fault_index("g4_piece_frame", "index", index, 15u)]; }
uint8_t g4_piece_lag(unsigned index) { return stage10_g4_data.piece_lags[fault_index("g4_piece_lag", "index", index, 16u)]; }

/* Two bytes a frame of the lead from 1: frames 1 to 19 ($CC5C to $CC82). */
G4Move g4_piece_first_move(uint8_t lead_frame)
{
    return stage10_g4_data.piece_first_moves[fault_index("g4_piece_first_move", "index", (uint8_t)(lead_frame - 1u), 19u)];
}

uint8_t g4_orbit_turn(unsigned facing) { return stage10_g4_data.orbit_turns[fault_index("g4_orbit_turn", "index", facing, 2u)]; }

G4Move g4_drop_move(unsigned nth) { return stage10_g4_data.drop_moves[fault_index("g4_drop_move", "index", nth, 9u)]; }
G4DropSpeed g4_drop_speed(unsigned nth) { return stage10_g4_data.drop_speeds[fault_index("g4_drop_speed", "index", nth, 8u)]; }

G4Point g4_circle_point(unsigned pick) { return stage10_g4_data.circle_points[fault_index("g4_circle_point", "index", pick, 8u)]; }
FrameList g4_circle_list(void) { return stage10_g4_data.circle_list; }

/* The box of the animation frame, frames $74 to $9B (the 40 sizes at $BAD9 to $BB01, the shooter's table). The handler (101C:289) takes
   it on every call, the first of them in state 0 with the frame 0 of a slot just cleared, where the original's index (frame - $74 in a
   byte, 140) reads the class byte at $BAD9 + 140 = $BB65 ($7F) and from it the two bytes at $BB01 + $FE = $BBFF: $86 $01 (half width,
   half height; hit_checks_b.c:272-279 HitBoxSizeByFrame101C). The dispatcher (checked_jump_b.c:275-283,
   101C:64B) runs that routine and then the state's handler, which for state 0 is $BE70 (calls_b37.c:345-366 LoadThenTakeBit7_101C,
   which calls LoadThenSet101C_307: load_record), and LoadObjectRecord (spawn.c:30-69) then overwrites the box from the record. Whether
   anything runs between the box and the load is not proven for every spawn, so the reader returns the bytes the original has there:
   the named entry past the table at $BBFF, $86 $01. Any other frame outside the table is a fault, and the first entry. */
G4Box g4_scout_box(uint8_t frame)
{
    if (frame == 0) {
        G4Box past_the_table = { 0x86, 0x01 }; /* $BBFF: the two bytes the original reads for frame 0 */

        return past_the_table;
    }
    return stage10_g4_data.scout_boxes[fault_index("g4_scout_box", "index", (uint8_t)(frame - SCOUT_FIRST_BOX_FRAME), 40u)];
}

FrameList g4_scout_walk_list(void) { return stage10_g4_data.scout_walk_list; }
int16_t g4_scout_walk_speed(unsigned facing) { return stage10_g4_data.scout_walk_speeds[fault_index("g4_scout_walk_speed", "index", facing, 2u)]; }
uint8_t g4_scout_next_substate(unsigned cycle) { return stage10_g4_data.scout_next_substates[data_index(cycle, 8u, __func__)]; }
uint8_t g4_scout_next_count(unsigned cycle) { return stage10_g4_data.scout_next_counts[data_index(cycle, 8u, __func__)]; }
FrameList g4_scout_twice_list(void) { return stage10_g4_data.scout_twice_list; }
FrameList g4_scout_end_list(void) { return stage10_g4_data.scout_end_list; }
FrameList g4_scout_frame_list(void) { return stage10_g4_data.scout_frame_list; }
