/*
 * stage16_tables.c: the readers of stage 16's own kinds' tables (stage16_tables.h), over the tables as the game holds them
 * (stage16_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it took one,
 * so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage16_data.h"
#include "data/stage16_tables.h"

FrameList stage16_list(Stage16List list)
{
    return stage16_data.lists[list];
}

/* Four bytes a box, at four times the start argument, in a byte. */
Stage16Box stage16_shield_box(unsigned start_arg)
{
    return stage16_data.shield_boxes[start_arg & 0x3Fu];
}

int16_t stage16_emitter_first_vx(unsigned facing_left) { return stage16_data.emitter_first_vxs[facing_left & 0xFFu]; }
int16_t stage16_emitter_first_vy(unsigned slot_less_30) { return stage16_data.emitter_first_vys[slot_less_30 & 0xFFu]; }
int16_t stage16_emitter_vx(unsigned facing_left) { return stage16_data.emitter_vxs[facing_left & 0x7Fu]; }
int16_t stage16_emitter_pull(unsigned facing_left) { return stage16_data.emitter_pulls[facing_left & 0x7Fu]; }

int16_t stage16_scatter_first_vx(unsigned facing_left) { return stage16_data.scatter_first_vxs[facing_left & 0xFFu]; }
int16_t stage16_flight_second_pull(unsigned facing_left) { return stage16_data.flight_second_pulls[facing_left & 0x7Fu]; }

uint8_t stage16_glow_list_number(unsigned frame_less_73) { return stage16_data.glow_list_numbers[frame_less_73 & 0xFFu]; }

/* Four bytes a box, at four times the frame less $7F, in a byte. */
Stage16Box stage16_glow_box(unsigned frame_less_7f)
{
    return stage16_data.glow_boxes[frame_less_7f & 0x3Fu];
}

uint8_t stage16_flicker_delay(unsigned start_arg) { return stage16_data.flicker_delays[start_arg & 0xFFu]; }

int16_t stage16_waver_first_vx(unsigned facing_left) { return stage16_data.waver_first_vxs[facing_left & 0xFFu]; }
uint8_t stage16_waver_heading(unsigned index) { return stage16_data.waver_headings[index & 0xFFu]; }
uint8_t stage16_waver_aim(unsigned facing_left) { return stage16_data.waver_aims[facing_left & 0xFFu]; }

int16_t stage16_dart_first_vx(unsigned facing_left) { return stage16_data.dart_first_vxs[facing_left & 0xFFu]; }
uint8_t stage16_dart_angle(unsigned index) { return stage16_data.dart_angles[index & 0xFFu]; }

int16_t stage16_hopper_first_vx(unsigned facing_left) { return stage16_data.hopper_first_vxs[facing_left & 0xFFu]; }
int16_t stage16_hopper_vx(unsigned facing_left) { return stage16_data.hopper_vxs[facing_left & 0x7Fu]; }

/* A word at the byte place the index gives. */
int16_t stage16_spurt_vx(unsigned index) { return stage16_data.spurt_vxs[index & 0xFFu]; }

uint8_t stage16_orbiter_angle(unsigned index) { return stage16_data.orbiter_angles[index & 0xFFu]; }
/* Two bytes a place, at twice the index, in a byte. */
uint8_t stage16_orbiter_x(unsigned index) { return stage16_data.orbiter_places[index & 0x7Fu].x; }
uint8_t stage16_orbiter_y(unsigned index) { return stage16_data.orbiter_places[index & 0x7Fu].y; }
uint8_t stage16_orbiter_side(unsigned index) { return stage16_data.orbiter_sides[index & 0xFFu]; }

/* A list a start argument reaches that the tables have none for: an argument the bubble never takes (tools/tablegen gen_stage16.c
   names the arguments the lists are written for). */
FrameList stage16_bubble_list(unsigned start_arg)
{
    FrameList list = stage16_data.bubble_lists[start_arg & 0x7Fu];

    if (!list) {
        fprintf(stderr, "rondo: stage 16 has no bubble list %u\n", start_arg & 0x7Fu);
        exit(1);
    }
    return list;
}
