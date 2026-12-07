/*
 * stage10_g2_tables.c: the readers of the tables of stage 10's objects' overlay that kinds $2F, $30, $31, $32, $33, $34, $36 and
 * $37 read (stage10_g2_tables.h), over the tables as the game holds them (stage10_g2_data.h, written by tools/tablegen). Each
 * indexes as the original's code did: an index in a byte where it took one (a word at twice an index in a byte is one of 128).
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/data_internal.h"
#include "data/stage10_g2_data.h"
#include "data/stage10_g2_tables.h"

#define SHOOTER_FIRST_BOX_FRAME 0x74u

/* An index a table has no entry for: a loud stop (FIX_BRIEF rule 8). */
static unsigned within(unsigned index, unsigned count, const char *reader)
{
    if (index >= count) {
        fprintf(stderr, "rondo: %s: index %u, the table has %u entries\n", reader, index, count);
        exit(1);
    }
    return index;
}

/* A list a number names that the tables have none for: one the game does not give (tools/tablegen gen_stage10_g2.c names the
   numbers it is written for). */
static FrameList present(FrameList list, const char *what, unsigned index)
{
    if (!list) {
        fprintf(stderr, "rondo: stage 10 has no %s list %u\n", what, index);
        exit(1);
    }
    return list;
}

/* The box of the animation frame, frames $74 to $9B (the 40 sizes at $BAD9 to $BB01). The handler (101C:289) takes it on every call, the
   first of them in state 0 with the frame 0 of a slot just cleared, where the original's index (frame - $74 in a byte, 140) reads the
   size byte at $BAD9 + 140 = $BB65 ($7F) and from it the two bytes at $BB01 + $FE = $BBFF: $86 $01 (half width, half height;
   hit_checks_b.c:272-279 HitBoxSizeByFrame101C). The dispatcher (checked_jump_b.c:258-266, 101C:289)
   runs that routine and then the state's handler, which for state 0 is $BB07 (calls_b.c:205-217 LoadThenSet101C_307: load_record), and
   LoadObjectRecord (spawn.c:30-69) then overwrites the box from the record. Whether anything runs between the box and the load is not
   proven for every spawn (a hit routine runs before the box), so the reader returns the bytes the original has there: the named
   entry past the table at $BBFF, $86 $01. Any other frame outside the table stops. */
Stage10G2Box stage10_g2_shooter_box(uint8_t frame)
{
    if (frame == 0) {
        Stage10G2Box past_the_table = { 0x86, 0x01 }; /* $BBFF: the two bytes the original reads for frame 0 */

        return past_the_table;
    }
    return stage10_g2_data.shooter_boxes[within((uint8_t)(frame - SHOOTER_FIRST_BOX_FRAME), 40u, "stage10_g2_shooter_box")];
}

FrameList stage10_g2_shooter_walk_list(void) { return stage10_g2_data.shooter_walk_list; }
int16_t stage10_g2_shooter_walk_vx(unsigned facing_left) { return stage10_g2_data.shooter_walk_vxs[within(facing_left, 2u, "stage10_g2_shooter_walk_vx")]; }
uint8_t stage10_g2_shooter_pick_substate(unsigned pick) { return stage10_g2_data.shooter_pick_substates[data_index(pick, 8u, __func__)]; }
uint8_t stage10_g2_shooter_pick_wait(unsigned pick) { return stage10_g2_data.shooter_pick_waits[data_index(pick, 8u, __func__)]; }
FrameList stage10_g2_shooter_fire_twice_list(void) { return stage10_g2_data.shooter_fire_twice_list; }
FrameList stage10_g2_shooter_fire_end_list(void) { return stage10_g2_data.shooter_fire_end_list; }
FrameList stage10_g2_shooter_fire_frame_list(void) { return stage10_g2_data.shooter_fire_frame_list; }
uint8_t stage10_g2_signal_slot(unsigned step) { return stage10_g2_data.signal_slots[within(step, 14u, "stage10_g2_signal_slot")]; }

int16_t stage10_g2_shot_start_vx(unsigned facing_left) { return stage10_g2_data.shot_start_vxs[within(facing_left, 2u, "stage10_g2_shot_start_vx")]; }
int16_t stage10_g2_shot_start_vy(unsigned arg) { return stage10_g2_data.shot_start_vys[within(arg, 2u, "stage10_g2_shot_start_vy")]; }
int16_t stage10_g2_shot_vx(unsigned facing_left) { return stage10_g2_data.shot_vxs[within(facing_left, 2u, "stage10_g2_shot_vx")]; }
int16_t stage10_g2_shot_struck_vx(unsigned facing_left) { return stage10_g2_data.shot_struck_vxs[within(facing_left, 2u, "stage10_g2_shot_struck_vx")]; }

uint8_t stage10_g2_drift_y(uint8_t index) { return stage10_g2_data.drift_ys[within(index, 8u, "stage10_g2_drift_y")]; }
int16_t stage10_g2_drift_vx(unsigned pick) { return stage10_g2_data.drift_vxs[pick & 3u]; }
uint16_t stage10_g2_drift_place(unsigned piece) { return stage10_g2_data.drift_places[within(piece, 8u, "stage10_g2_drift_place")]; }

uint8_t stage10_g2_waver_list_number(unsigned pick) { return stage10_g2_data.waver_list_numbers[data_index(pick, 8u, __func__)]; }
int16_t stage10_g2_waver_offset(unsigned pick) { return stage10_g2_data.waver_offsets[data_index(pick, 8u, __func__)]; }
uint16_t stage10_g2_waver_step(unsigned pick) { return stage10_g2_data.waver_steps[data_index(pick, 8u, __func__)]; }

/* The list the word at twice the number names: the table has the four words at $DA62 (the first list is at $DA6A). */
FrameList stage10_g2_waver_list(unsigned number)
{
    return present(stage10_g2_data.waver_lists[within(number, 4u, "stage10_g2_waver_list")], "waver", number);
}

/* Four bytes a segment, start arguments 0 to 13. */
Stage10G2SegmentBox stage10_g2_segment_box(uint8_t arg)
{
    return stage10_g2_data.segment_boxes[within(arg, 14u, "stage10_g2_segment_box")];
}

Stage10G2Point stage10_g2_signal_point(unsigned pick)
{
    return stage10_g2_data.signal_points[within(pick, 8u, "stage10_g2_signal_point")];
}

/* The original masks here: object/calls_b40.c:992 (the start argument is masked to a bit before the doubling). */
uint16_t stage10_g2_homing_offset(unsigned arg) { return stage10_g2_data.homing_offsets[arg & 1u]; }

int16_t stage10_g2_cross_vx(unsigned facing_left) { return stage10_g2_data.cross_vxs[within(facing_left, 2u, "stage10_g2_cross_vx")]; }
uint16_t stage10_g2_cross_x(unsigned facing_left) { return stage10_g2_data.cross_xs[within(facing_left, 2u, "stage10_g2_cross_x")]; }
int16_t stage10_g2_cross_step(unsigned bit) { return stage10_g2_data.cross_steps[within(bit, 2u, "stage10_g2_cross_step")]; }
