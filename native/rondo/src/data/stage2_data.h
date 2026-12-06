/*
 * stage2_data.h: zStage 2's objects' tables as the game holds them: the schema of gen/stage2_data.c, which tools/tablegen writes
 * from the disc (gen_stage2.c). data/stage2_a_tables.c, stage2_b_tables.c and stage2_c_tables.c read them for the rest of the game
 * (the .h of each says what every table is). An array's length is every index its reader can give: the reader's own index in a
 * byte, as the original indexed it, or the values the game's own code and tables can pass where an index has no bound of its own
 * (gen_stage2.c says which, and why, where it fills each).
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
    FrameList a_fall_lists[256];                        /* by PIECE_NUMBER; only 0 to 3 (the walker starts four) */
    Stage2ASpeed a_release_speeds[64];                  /* by the number in a byte, doubled twice */
    Stage2ASpeed a_bounce_speeds[8];
    uint16_t a_spawn_timers[4];
    FrameList a_turn_lists[128];                        /* by WALK_SIDE xor the facing; only 0 and 1 */
    int16_t a_side_speeds[2];
    int16_t a_walk_near_speeds[2];
    uint8_t a_throw_kinds[STAGE2_A_THROWS];             /* by the throw number: under the throwing list's throwing steps */
    Stage2APair a_throw_speeds[STAGE2_A_THROWS];
    Stage2ASpeed a_land_speeds[64];                     /* by BLOCK_BOUNCES in a byte, doubled twice */
    uint8_t a_sway_speeds[2];
    uint8_t a_attack_order[8];
    uint8_t a_drip_times[8];
    Stage2APair a_drip_speeds[8];
    uint16_t a_water_levels[128];                       /* by the even byte row, halved */
    uint8_t a_launch_angles[256];
    Stage2ABurst a_bursts[2];
    int16_t a_player_side_speeds[128];
    int16_t a_slow_steps[2];
    int16_t a_leap_speeds[2];
    uint8_t a_box_rows[256];
    Stage2ABox a_boxes[256];
    FrameList a_number_lists[STAGE2_A_NUMBER_LISTS];    /* by half the number a state names */

    /* ---- slice B ---- */
    FrameList b_rubble_lists[128];                      /* by the start argument's low seven bits; only those the burst and the stream give */
    FrameList b_puff_list;
    FrameList b_picture_lists[256];                     /* by the start argument; only those the stream's kind $3F records give */
    uint8_t b_flicker_scripts[16];
    uint8_t b_door_scripts[256];
    Stage2WaterRow b_water_wave_rows[16][8];            /* by the wave place and the row's low three bits */
    Stage2WaterRow b_water_merge_rows[4];
    FrameList b_raft_list;
    uint8_t b_raft_bob_ys[16];

    /* ---- slice C ---- */
    Stage2PieceRecord c_piece_records[16];              /* by the place, sixteen to a record */
    Stage2PieceSpeed c_piece_speeds[128];               /* by the even byte `speeds`, halved */
    uint8_t c_piece_takes_hit[256];
    uint8_t c_piece_slot_frames[256];
    uint16_t c_piece_slot_speeds_x[256];
    uint16_t c_piece_slot_speeds_y[256];
    uint8_t c_bubble_first_rows[256];
    Stage2BubbleMotion c_bubble_motions[256];           /* by the byte offset */
    uint16_t c_bubble_swings[128];                      /* by the even byte row, halved */
    FrameList c_bubble_list;
    uint8_t c_chain_pieces[256];
    uint8_t c_chain_frames[256];
    FrameList c_head_lists[STAGE2_C_HEAD_LISTS];        /* by the head's list number, 0 to 2 */
    uint8_t c_segment_waits[256];
    uint8_t c_segment_kinds[256];
    uint8_t c_segment_sounds[256];
    Stage2Point c_remains_places[64];                   /* by the count in a byte, times four, quartered */
    FrameList c_wobbling_list;
    uint16_t c_wobbling_drifts[4];
    FrameList c_flier_lists[STAGE2_C_FLIER_LISTS];
    FrameList c_bubble_picture_list;
    uint16_t c_drip_offsets[8];
    uint8_t c_spawn_rows[256];
    Stage2Point c_spawn_points[256];                    /* by the byte offset */
    FrameList c_sink_list;
    FrameList c_wait_list;
} Stage2Data;

extern const Stage2Data stage2_data;

#endif
