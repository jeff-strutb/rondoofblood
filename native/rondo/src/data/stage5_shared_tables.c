/*
 * stage5_shared_tables.c: the readers of the tables of the routines zStage 5's objects share (stage5_shared_tables.h), over the
 * tables as the game holds them (stage5_data.h, written by tools/tablegen). Each reader indexes as the original's code did; an
 * index the callers can never pass (tools/tablegen gen_stage5.c gives each table's reason) is a fault (system/fault.h), and the
 * reader reads the table's first entry.
 */
#include "data/stage5_data.h"
#include "data/stage5_shared_tables.h"
#include "data/data_internal.h"
#include "system/fault.h"

/* The list a reader gives for one the tables have none of: no pairs, so it ends at its first step. */
static const FrameListData no_list[1] = { { NULL, 0, NULL, 0 } };

/* By the frame less one (frames 1 to 6; stage5_shared.c guards the call). */
uint8_t stage5_shared_mark_dx(unsigned index)
{
    return stage5_data.shared_mark_dx[fault_index("stage5_shared_mark_dx", "mark frame", index, STAGE5_MARK_FRAMES)];
}

/* By bit 0 of the lists count. */
FrameList stage5_shared_group_list(unsigned side)
{
    return stage5_data.shared_group_lists[data_index(side, 2u, __func__)];
}

/* By a random nibble. */
uint8_t stage5_shared_phase(unsigned index)
{
    return stage5_data.shared_phases[data_index(index, STAGE5_PHASE_PICKS, __func__)];
}

/* By four times the phase plus two random bits: the phase table's values are 0 to 2. */
uint8_t stage5_shared_phase_wait(unsigned index)
{
    return stage5_data.shared_phase_waits[fault_index("stage5_shared_phase_wait", "phase wait", index, STAGE5_SHARED_PHASE_WAITS)];
}

uint8_t stage5_shared_piece_pick(unsigned bit)
{
    return stage5_data.shared_piece_picks[data_index(bit, 2u, __func__)];
}

/* The word index twice the phase plus the side pick, halved: only those the phase and piece pick tables reach have a list. */
FrameList stage5_shared_step_list(unsigned entry)
{
    FrameList found = stage5_data.shared_step_lists[fault_index("stage5_shared_step_list", "step list", entry, STAGE5_SHARED_STEP_LISTS)];

    if (!found) {
        fault("stage5_shared_step_list", "step list", entry, STAGE5_SHARED_STEP_LISTS);
        found = no_list;
    }
    return found;
}

FrameList stage5_shared_number_list(unsigned side)
{
    return stage5_data.shared_number_lists[data_index(side, 2u, __func__)];
}

FrameList stage5_shared_expire_list(void)
{
    return stage5_data.shared_expire_list;
}

/* The rows of the hit box AnimateHitboxThenExpire's frames show: 0 to 6. */
Stage5Box stage5_shared_expire_box(unsigned row)
{
    return stage5_data.shared_expire_boxes[fault_index("stage5_shared_expire_box", "expire box", row, STAGE5_EXPIRE_BOX_FRAMES)];
}

int16_t stage5_shared_throw_speed(unsigned bit)
{
    return stage5_data.shared_throw_speeds[data_index(bit, 2u, __func__)];
}

/* The pair is picked by two random bits. */
uint16_t stage5_shared_timer(unsigned pair)
{
    return stage5_data.shared_timers[data_index(pair, 4u, __func__)];
}

uint16_t stage5_shared_angle(unsigned pair)
{
    return stage5_data.shared_angles[data_index(pair, 4u, __func__)];
}

int16_t stage5_shared_sideways_speed(unsigned facing)
{
    return stage5_data.shared_sideways_speeds[data_index(facing, 2u, __func__)];
}

/* The entries the callers name: 0, 1, 2 and 4 (tools/tablegen gen_stage5.c facing_entry_reached). */
FrameList stage5_shared_facing_list(unsigned entry)
{
    FrameList found = stage5_data.shared_facing_lists[fault_index("stage5_shared_facing_list", "facing list", entry, STAGE5_FACING_LISTS)];

    if (!found) {
        fault("stage5_shared_facing_list", "facing list", entry, STAGE5_FACING_LISTS);
        found = no_list;
    }
    return found;
}

/* By the low nibble of the player's distance sum. */
uint8_t stage5_shared_distance_state(unsigned index)
{
    return stage5_data.shared_distance_states[data_index(index, STAGE5_DISTANCE_STATES, __func__)];
}

/* The row is a nibble (the walker's row byte masked by the caller). */
int16_t stage5_shared_speed_x(unsigned row)
{
    return stage5_data.shared_speed_xs[data_index(row, 16u, __func__)];
}

int16_t stage5_shared_speed_y(unsigned row)
{
    return stage5_data.shared_speed_ys[data_index(row, 16u, __func__)];
}

int16_t stage5_shared_beat_speed(unsigned side)
{
    return stage5_data.shared_beat_speeds[data_index(side, 2u, __func__)];
}

/* By three random bits. */
uint8_t stage5_shared_beat_wait(unsigned index)
{
    return stage5_data.shared_beat_waits[data_index(index, 8u, __func__)];
}

/* By the state, 0 to 7 (stage5_shared.c guards the call). */
uint8_t stage5_shared_faces_player(unsigned state)
{
    return stage5_data.shared_faces_player[fault_index("stage5_shared_faces_player", "state", state, 8u)];
}

/* The entries the callers name: 0 and 1 (stage5_b2.c LIST_WALK_NEAR and LIST_WALK_FAR). */
FrameList stage5_shared_walk_list(unsigned entry)
{
    return stage5_data.shared_walk_lists[fault_index("stage5_shared_walk_list", "walk list", entry, 2u)];
}

int8_t stage5_shared_walk_speed(unsigned number)
{
    return stage5_data.shared_walk_speeds[data_index(number, 2u, __func__)];
}

int16_t stage5_shared_hop_speed(unsigned number)
{
    return stage5_data.shared_hop_speeds[data_index(number, 2u, __func__)];
}

uint8_t stage5_shared_phase_timer(unsigned index)
{
    return stage5_data.shared_phase_timers[data_index(index, 4u, __func__)];
}

/* By the player's distance in 32 pixel steps: the distance is a byte, so 0 to 7. */
uint16_t stage5_shared_leap_speed(unsigned step)
{
    return stage5_data.shared_leap_speeds[fault_index("stage5_shared_leap_speed", "leap step", step, STAGE5_LEAP_STEPS)];
}

FrameList stage5_shared_next_step_list_b(void)
{
    return stage5_data.shared_next_step_list_b;
}

/* A frame pick and a life a piece, and its whole speeds, for the eight pieces the burst starts. */
Stage5BurstPiece stage5_shared_burst_piece(unsigned piece)
{
    return stage5_data.shared_burst[fault_index("stage5_shared_burst_piece", "burst piece", piece, STAGE5_BURST_PIECES)];
}

int16_t stage5_shared_burst_vx(unsigned piece)
{
    return stage5_data.shared_burst_vxs[fault_index("stage5_shared_burst_vx", "burst piece", piece, STAGE5_BURST_PIECES)];
}

int16_t stage5_shared_burst_vy(unsigned piece)
{
    return stage5_data.shared_burst_vys[fault_index("stage5_shared_burst_vy", "burst piece", piece, STAGE5_BURST_PIECES)];
}

/* The walker's frames $27 to $3F: 25 entries. */
uint8_t stage5_shared_box_row(unsigned index)
{
    return stage5_data.shared_box_rows[fault_index("stage5_shared_box_row", "box frame", index, STAGE5_INDIRECT_BOX_FRAMES)];
}

/* The rows the row-number table names: 0 to 6. */
Stage5Box stage5_shared_box(unsigned row)
{
    return stage5_data.shared_boxes[fault_index("stage5_shared_box", "box row", row, STAGE5_SHARED_BOXES)];
}
