/*
 * stage10_g2_tables.c: the readers of the tables of stage 10's objects' overlay that kinds $2F, $30, $31, $32, $33, $34, $36 and
 * $37 read (stage10_g2_tables.h), over the tables as the game holds them (stage10_g2_data.h, written by tools/tablegen). Each
 * indexes as the original's code did: an index in a byte where it took one (a word at twice an index in a byte is one of 128).
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage10_g2_data.h"
#include "data/stage10_g2_tables.h"

#define SHOOTER_FIRST_BOX_FRAME 0x74u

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

Stage10G2Box stage10_g2_shooter_box(uint8_t frame)
{
    return stage10_g2_data.shooter_boxes[(uint8_t)(frame - SHOOTER_FIRST_BOX_FRAME)];
}

FrameList stage10_g2_shooter_walk_list(void) { return stage10_g2_data.shooter_walk_list; }
int16_t stage10_g2_shooter_walk_vx(unsigned facing_left) { return stage10_g2_data.shooter_walk_vxs[facing_left & 0x7Fu]; }
uint8_t stage10_g2_shooter_pick_substate(unsigned pick) { return stage10_g2_data.shooter_pick_substates[pick & 7u]; }
uint8_t stage10_g2_shooter_pick_wait(unsigned pick) { return stage10_g2_data.shooter_pick_waits[pick & 7u]; }
FrameList stage10_g2_shooter_fire_twice_list(void) { return stage10_g2_data.shooter_fire_twice_list; }
FrameList stage10_g2_shooter_fire_end_list(void) { return stage10_g2_data.shooter_fire_end_list; }
FrameList stage10_g2_shooter_fire_frame_list(void) { return stage10_g2_data.shooter_fire_frame_list; }
uint8_t stage10_g2_signal_slot(unsigned step) { return stage10_g2_data.signal_slots[step & 0xFFu]; }

int16_t stage10_g2_shot_start_vx(unsigned facing_left) { return stage10_g2_data.shot_start_vxs[facing_left & 0xFFu]; }
int16_t stage10_g2_shot_start_vy(unsigned arg) { return stage10_g2_data.shot_start_vys[arg & 0xFFu]; }
int16_t stage10_g2_shot_vx(unsigned facing_left) { return stage10_g2_data.shot_vxs[facing_left & 0x7Fu]; }
int16_t stage10_g2_shot_struck_vx(unsigned facing_left) { return stage10_g2_data.shot_struck_vxs[facing_left & 0x7Fu]; }

uint8_t stage10_g2_drift_y(uint8_t index) { return stage10_g2_data.drift_ys[index]; }
int16_t stage10_g2_drift_vx(unsigned pick) { return stage10_g2_data.drift_vxs[pick & 3u]; }
uint16_t stage10_g2_drift_place(unsigned piece) { return stage10_g2_data.drift_places[piece & 0x7Fu]; }

uint8_t stage10_g2_waver_list_number(unsigned pick) { return stage10_g2_data.waver_list_numbers[pick & 7u]; }
int16_t stage10_g2_waver_offset(unsigned pick) { return stage10_g2_data.waver_offsets[pick & 7u]; }
uint16_t stage10_g2_waver_step(unsigned pick) { return stage10_g2_data.waver_steps[pick & 7u]; }

/* The list the word at twice the number, in a byte, names. */
FrameList stage10_g2_waver_list(unsigned number)
{
    return present(stage10_g2_data.waver_lists[number & 0x7Fu], "waver", number & 0x7Fu);
}

/* Four bytes a segment, at four times the start argument in a byte. */
Stage10G2SegmentBox stage10_g2_segment_box(uint8_t arg)
{
    return stage10_g2_data.segment_boxes[arg & 0x3Fu];
}

Stage10G2Point stage10_g2_signal_point(unsigned pick)
{
    return stage10_g2_data.signal_points[pick & 0x3Fu];
}

uint16_t stage10_g2_homing_offset(unsigned arg) { return stage10_g2_data.homing_offsets[arg & 1u]; }

int16_t stage10_g2_cross_vx(unsigned facing_left) { return stage10_g2_data.cross_vxs[facing_left & 0x7Fu]; }
uint16_t stage10_g2_cross_x(unsigned facing_left) { return stage10_g2_data.cross_xs[facing_left & 0x7Fu]; }
int16_t stage10_g2_cross_step(unsigned bit) { return stage10_g2_data.cross_steps[bit & 0x7Fu]; }
