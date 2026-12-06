/*
 * stage5_shared_tables.c: the readers of the tables of the routines zStage 5's objects share (stage5_shared_tables.h), over the
 * tables as the game holds them (stage5_data.h, written by tools/tablegen). Each reader indexes as the original's code did; an
 * index the callers can never pass (tools/tablegen gen_stage5.c gives each table's reason) stops the game with a message.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage5_data.h"
#include "data/stage5_shared_tables.h"

/* An index the tables have no entry for: one no caller of the game passes. */
static unsigned inside(unsigned index, unsigned count, const char *what)
{
    if (index >= count) {
        fprintf(stderr, "rondo: stage 5 has no %s %u\n", what, index);
        exit(1);
    }
    return index;
}

/* A list a word names that the tables have none for: an entry no caller of the game passes. */
static FrameList present(FrameList list, const char *what, unsigned index)
{
    if (!list) {
        fprintf(stderr, "rondo: stage 5 has no %s %u\n", what, index);
        exit(1);
    }
    return list;
}

/* By the frame less one (frames 1 to 6; stage5_shared.c guards the call). */
uint8_t stage5_shared_mark_dx(unsigned index)
{
    return stage5_data.shared_mark_dx[inside(index, STAGE5_MARK_FRAMES, "mark frame")];
}

/* By bit 0 of the lists count. */
FrameList stage5_shared_group_list(unsigned side)
{
    return stage5_data.shared_group_lists[side & 1u];
}

/* By a random nibble. */
uint8_t stage5_shared_phase(unsigned index)
{
    return stage5_data.shared_phases[index & (STAGE5_PHASE_PICKS - 1u)];
}

/* By four times the phase plus two random bits: the phase table's values are 0 to 2. */
uint8_t stage5_shared_phase_wait(unsigned index)
{
    return stage5_data.shared_phase_waits[inside(index, STAGE5_SHARED_PHASE_WAITS, "phase wait")];
}

uint8_t stage5_shared_piece_pick(unsigned bit)
{
    return stage5_data.shared_piece_picks[bit & 1u];
}

/* The word index twice the phase plus the side pick, halved: only those the phase and piece pick tables reach have a list. */
FrameList stage5_shared_step_list(unsigned entry)
{
    return present(stage5_data.shared_step_lists[inside(entry, STAGE5_SHARED_STEP_LISTS, "step list")], "step list", entry);
}

FrameList stage5_shared_number_list(unsigned side)
{
    return stage5_data.shared_number_lists[side & 1u];
}

FrameList stage5_shared_expire_list(void)
{
    return stage5_data.shared_expire_list;
}

/* The rows of the hit box AnimateHitboxThenExpire's frames show: 0 to 6. */
uint8_t stage5_shared_expire_box(unsigned row, unsigned k)
{
    return stage5_data.shared_expire_boxes[inside(row, STAGE5_EXPIRE_BOX_FRAMES, "expire box")][k & 3u];
}

int16_t stage5_shared_throw_speed(unsigned bit)
{
    return stage5_data.shared_throw_speeds[bit & 1u];
}

/* The pair is picked by two random bits. */
uint16_t stage5_shared_timer(unsigned pair)
{
    return stage5_data.shared_timers[pair & 3u];
}

uint16_t stage5_shared_angle(unsigned pair)
{
    return stage5_data.shared_angles[pair & 3u];
}

int16_t stage5_shared_sideways_speed(unsigned facing)
{
    return stage5_data.shared_sideways_speeds[facing & 1u];
}

/* The entries the callers name: 0, 1, 2 and 4 (tools/tablegen gen_stage5.c facing_entry_reached). */
FrameList stage5_shared_facing_list(unsigned entry)
{
    return present(stage5_data.shared_facing_lists[inside(entry, STAGE5_FACING_LISTS, "facing list")], "facing list", entry);
}

/* By the low nibble of the player's distance sum. */
uint8_t stage5_shared_distance_state(unsigned index)
{
    return stage5_data.shared_distance_states[index & (STAGE5_DISTANCE_STATES - 1u)];
}

/* The row is a nibble (the walker's row byte masked by the caller). */
int16_t stage5_shared_speed_x(unsigned row)
{
    return stage5_data.shared_speed_xs[row & 15u];
}

int16_t stage5_shared_speed_y(unsigned row)
{
    return stage5_data.shared_speed_ys[row & 15u];
}

int16_t stage5_shared_beat_speed(unsigned side)
{
    return stage5_data.shared_beat_speeds[side & 1u];
}

/* By three random bits. */
uint8_t stage5_shared_beat_wait(unsigned index)
{
    return stage5_data.shared_beat_waits[index & 7u];
}

/* By the state, 0 to 7 (stage5_shared.c guards the call). */
uint8_t stage5_shared_faces_player(unsigned state)
{
    return stage5_data.shared_faces_player[inside(state, 8u, "state")];
}

/* The entries the callers name: 0 and 1 (stage5_b2.c LIST_WALK_NEAR and LIST_WALK_FAR). */
FrameList stage5_shared_walk_list(unsigned entry)
{
    return stage5_data.shared_walk_lists[inside(entry, 2u, "walk list")];
}

uint8_t stage5_shared_walk_speed(unsigned number)
{
    return stage5_data.shared_walk_speeds[number & 1u];
}

int16_t stage5_shared_hop_speed(unsigned number)
{
    return stage5_data.shared_hop_speeds[number & 1u];
}

uint8_t stage5_shared_phase_timer(unsigned index)
{
    return stage5_data.shared_phase_timers[index & 3u];
}

/* By the player's distance in 32 pixel steps: the distance is a byte, so 0 to 7. */
uint16_t stage5_shared_leap_speed(unsigned step)
{
    return stage5_data.shared_leap_speeds[inside(step, STAGE5_LEAP_STEPS, "leap step")];
}

FrameList stage5_shared_next_step_list_b(void)
{
    return stage5_data.shared_next_step_list_b;
}

/* A frame pick and a life a piece, and its whole speeds, for the eight pieces the burst starts. */
uint8_t stage5_shared_burst_byte(unsigned piece, unsigned k)
{
    return stage5_data.shared_burst[inside(piece, STAGE5_BURST_PIECES, "burst piece")][inside(k, 2u, "burst byte")];
}

int16_t stage5_shared_burst_vx(unsigned piece)
{
    return stage5_data.shared_burst_vxs[inside(piece, STAGE5_BURST_PIECES, "burst piece")];
}

int16_t stage5_shared_burst_vy(unsigned piece)
{
    return stage5_data.shared_burst_vys[inside(piece, STAGE5_BURST_PIECES, "burst piece")];
}

/* The walker's frames $27 to $3F: 25 entries. */
uint8_t stage5_shared_box_row(unsigned index)
{
    return stage5_data.shared_box_rows[inside(index, STAGE5_INDIRECT_BOX_FRAMES, "box frame")];
}

/* The rows the row-number table names: 0 to 6. */
uint8_t stage5_shared_box_byte(unsigned row, unsigned k)
{
    return stage5_data.shared_boxes[inside(row, STAGE5_SHARED_BOXES, "box row")][k & 3u];
}
