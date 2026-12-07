/*
 * stage2_data.h: zStage 2's objects' tables as the game holds them: the schema of gen/stage2_data.c, which tools/tablegen writes
 * from the disc (gen_stage2.c). data/stage2_a_tables.c, stage2_b_tables.c and stage2_c_tables.c read them for the rest of the game
 * (the .h of each says what every table is). An array's length is the table's own entry count (as the original's tables lie on
 * the disc; gen_stage2.c says where each ends and what the game's own code passes); a reader checks its index against it.
 */
#ifndef RONDO_STAGE2_DATA_H
#define RONDO_STAGE2_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage2_a_tables.h"
#include "data/stage2_b_tables.h"
#include "data/stage2_c_tables.h"

#define STAGE2_A_THROWS 7
#define STAGE2_A_NUMBER_LISTS 11
#define STAGE2_C_HEAD_LISTS 3
#define STAGE2_C_FLIER_LISTS 3

typedef struct Stage2Data {
    /* ---- slice A ---- */
    FrameList a_lists[S2A_LIST_COUNT];                  /* by Stage2AList */
    FrameList a_fall_lists[4];                          /* by PIECE_NUMBER, 0 to 3 (the walker starts four) */
    Stage2ASpeed a_release_speeds[4];                   /* by PIECE_NUMBER (the original's rows of four bytes, the number doubled twice) */
    Stage2ASpeed a_bounce_speeds[8];
    uint16_t a_spawn_timers[4];
    FrameList a_turn_lists[2];                           /* by WALK_SIDE xor the facing, 0 and 1 */
    int16_t a_side_speeds[2];
    int16_t a_walk_near_speeds[2];
    uint8_t a_throw_kinds[STAGE2_A_THROWS];             /* by the throw number: under the throwing list's throwing steps */
    Stage2APair a_throw_speeds[STAGE2_A_THROWS];
    Stage2ASpeed a_land_speeds[6];                      /* by BLOCK_BOUNCES, 0 to 5 (the original's rows of four bytes, the number doubled twice) */
    uint8_t a_sway_speeds[2];
    uint8_t a_attack_order[8];
    uint8_t a_drip_times[8];
    Stage2APair a_drip_speeds[8];
    uint16_t a_water_levels[32];                        /* by the entry: four distance steps of eight clock counts (the step * 8 plus the clock's low three bits) */
    uint8_t a_launch_angles[3];                         /* by the start argument, 0 to 2 (object/stage2_a_things.c starts three) */
    Stage2ABurst a_bursts[2];
    int16_t a_player_side_speeds[12];                  /* by the player's side xor PIECE_PLACE: the places 0, 1, 2, 4, 6 and $0B of kind $4E, each with its side */
    int16_t a_slow_steps[2];
    int16_t a_leap_speeds[2];
    uint8_t a_box_rows[57];                             /* by the frame less $29, frames $29 to $61 */
    Stage2ABox a_boxes[6];
    FrameList a_number_lists[STAGE2_A_NUMBER_LISTS];    /* by half the number a state names */

    /* ---- slice B ---- */
    FrameList b_rubble_lists[2];                        /* by the start argument, 0 and 1 (the burst gives them; the stream places none) */
    FrameList b_puff_list;
    FrameList b_picture_lists[3];                       /* by the start argument (the stream's kind $3F records hold the entry 0, 1 or 2; the original held the byte offset 0, 2 or 4) */
    uint8_t b_flicker_scripts[16];
    uint8_t b_door_scripts[6];                         /* the stage's section scripts (three sections, two characters each): by twice (the section + 1) plus the character */
    Stage2WaterRow b_water_wave_rows[16][8];            /* by the wave place and the row's low three bits */
    Stage2WaterRow b_water_merge_rows[4];
    FrameList b_raft_list;
    uint8_t b_raft_bob_ys[16];

    /* ---- slice C ---- */
    Stage2PieceRecord c_piece_records[6];               /* by the place, sixteen to a record: the start arguments 0 to 5 */
    Stage2PieceSpeed c_piece_speeds[6][5];              /* by the record, then the hit less one (the record's five pairs after its six bytes) */
    uint8_t c_piece_takes_hit[32];                      /* by sixteen times the record's row, plus the hit type: two rows of sixteen */
    uint8_t c_piece_slot_frames[6];
    uint16_t c_piece_slot_speeds_x[6];
    uint16_t c_piece_slot_speeds_y[6];
    uint8_t c_bubble_first_rows[2];
    Stage2BubbleMotion c_bubble_motions[8];             /* by the entry: the place plus the first row's (0 or 4) */
    uint16_t c_bubble_swings[4];                        /* by the place */
    FrameList c_bubble_list;
    uint8_t c_chain_pieces[8];
    uint8_t c_chain_frames[8];
    FrameList c_head_lists[STAGE2_C_HEAD_LISTS];        /* by the head's list number, 0 to 2 */
    uint8_t c_segment_waits[8];
    uint8_t c_segment_kinds[8];
    uint8_t c_segment_sounds[8];
    Stage2Point c_remains_places[8];                    /* by the count of pieces thrown, 0 to 7 */
    FrameList c_wobbling_list;
    uint16_t c_wobbling_drifts[4];
    FrameList c_flier_lists[STAGE2_C_FLIER_LISTS];
    FrameList c_bubble_picture_list;
    uint16_t c_drip_offsets[4];
    uint16_t c_drip_offsets_past[4];                    /* the words after the table, which the original reads (DripFromBody's pick is a random number's low three bits: stage02_objects_g.c:321-323) */
    uint8_t c_spawn_rows[2];
    Stage2Point c_spawn_points[16];                     /* by the entry: the point's count (0 to 7) plus the row's (0 or 8) */
    FrameList c_sink_list;
    FrameList c_wait_list;
} Stage2Data;

extern const Stage2Data stage2_data;

#endif
