/*
 * stage10_g4_tables.c: the readers of the tables of stage 10's objects' overlay that kinds $41 to $4A read (stage10_g4_tables.h),
 * over the tables as the game holds them (stage10_g4_data.h, written by tools/tablegen). Each indexes as the original's code did:
 * an index in a byte where it took one (a word at twice an index in a byte is one of 128, four bytes at four times one of 64).
 */
#include "data/stage10_g4_data.h"
#include "data/stage10_g4_tables.h"

#define SCOUT_FIRST_BOX_FRAME 0x74u

FrameList g4_lead_land_list(void) { return stage10_g4_data.lead_land_list; }
FrameList g4_lead_walk_list(void) { return stage10_g4_data.lead_walk_list; }
FrameList g4_lead_turn_list(void) { return stage10_g4_data.lead_turn_list; }
FrameList g4_lead_bob_list(void) { return stage10_g4_data.lead_bob_list; }
int16_t g4_lead_walk_speed(unsigned way) { return stage10_g4_data.lead_walk_speeds[way & 0x7Fu]; }
uint8_t g4_lead_turn(unsigned facing) { return stage10_g4_data.lead_turns[facing & 0xFFu]; }
uint16_t g4_lead_offset(unsigned pick) { return stage10_g4_data.lead_offsets[pick & 0x7Fu]; }

uint8_t g4_piece_frame(unsigned index) { return stage10_g4_data.piece_frames[index & 0xFFu]; }
uint8_t g4_piece_lag(unsigned index) { return stage10_g4_data.piece_lags[index & 0xFFu]; }

/* Two bytes a frame of the lead from 1, at twice (frame less 1), in a byte. */
G4Move g4_piece_first_move(uint8_t lead_frame)
{
    return stage10_g4_data.piece_first_moves[(uint8_t)(lead_frame - 1u) & 0x7Fu];
}

uint8_t g4_orbit_turn(unsigned facing) { return stage10_g4_data.orbit_turns[facing & 0xFFu]; }

G4Move g4_drop_move(unsigned nth) { return stage10_g4_data.drop_moves[nth & 0x7Fu]; }
G4DropSpeed g4_drop_speed(unsigned nth) { return stage10_g4_data.drop_speeds[nth & 0x3Fu]; }

G4Point g4_circle_point(unsigned pick) { return stage10_g4_data.circle_points[pick & 0x3Fu]; }
FrameList g4_circle_list(void) { return stage10_g4_data.circle_list; }

G4Box g4_scout_box(uint8_t frame)
{
    return stage10_g4_data.scout_boxes[(uint8_t)(frame - SCOUT_FIRST_BOX_FRAME)];
}

FrameList g4_scout_walk_list(void) { return stage10_g4_data.scout_walk_list; }
int16_t g4_scout_walk_speed(unsigned facing) { return stage10_g4_data.scout_walk_speeds[facing & 0x7Fu]; }
uint8_t g4_scout_next_substate(unsigned cycle) { return stage10_g4_data.scout_next_substates[cycle & 7u]; }
uint8_t g4_scout_next_count(unsigned cycle) { return stage10_g4_data.scout_next_counts[cycle & 7u]; }
FrameList g4_scout_twice_list(void) { return stage10_g4_data.scout_twice_list; }
FrameList g4_scout_end_list(void) { return stage10_g4_data.scout_end_list; }
FrameList g4_scout_frame_list(void) { return stage10_g4_data.scout_frame_list; }
