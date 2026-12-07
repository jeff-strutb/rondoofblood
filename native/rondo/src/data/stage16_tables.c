/*
 * stage16_tables.c: the readers of stage 16's own kinds' tables (stage16_tables.h), over the tables as the game holds them
 * (stage16_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it took one,
 * so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage16_data.h"
#include "data/stage16_tables.h"

/* An index a table has no entry for: one the game does not give (tools/tablegen gen_stage16.c). */
static unsigned within(unsigned index, unsigned count, const char *reader)
{
    if (index >= count) {
        fprintf(stderr, "rondo: %s: index %u, the table has %u entries\n", reader, index, count);
        exit(1);
    }
    return index;
}

FrameList stage16_list(Stage16List list)
{
    return stage16_data.lists[list];
}

Stage16Box stage16_shield_box(unsigned start_arg)
{
    return stage16_data.shield_boxes[within(start_arg, STAGE16_SHIELD_BOXES, "stage16_shield_box")];
}

int16_t stage16_emitter_first_vx(unsigned facing_left) { return stage16_data.emitter_first_vxs[within(facing_left, STAGE16_PAIR, "stage16_emitter_first_vx")]; }
int16_t stage16_emitter_first_vy(unsigned slot_less_30) { return stage16_data.emitter_first_vys[within(slot_less_30, STAGE16_PAIR, "stage16_emitter_first_vy")]; }
int16_t stage16_emitter_vx(unsigned facing_left) { return stage16_data.emitter_vxs[within(facing_left, STAGE16_PAIR, "stage16_emitter_vx")]; }
int16_t stage16_emitter_pull(unsigned facing_left) { return stage16_data.emitter_pulls[within(facing_left, STAGE16_PAIR, "stage16_emitter_pull")]; }

int16_t stage16_scatter_first_vx(unsigned facing_left) { return stage16_data.scatter_first_vxs[within(facing_left, STAGE16_PAIR, "stage16_scatter_first_vx")]; }
int16_t stage16_flight_second_pull(unsigned facing_left) { return stage16_data.flight_second_pulls[within(facing_left, STAGE16_PAIR, "stage16_flight_second_pull")]; }

uint8_t stage16_glow_list_number(unsigned frame_less_73) { return stage16_data.glow_list_numbers[within(frame_less_73, STAGE16_GLOW_LIST_NUMBERS, "stage16_glow_list_number")]; }

Stage16Box stage16_glow_box(unsigned frame_less_7f)
{
    return stage16_data.glow_boxes[within(frame_less_7f, STAGE16_GLOW_BOXES, "stage16_glow_box")];
}

uint8_t stage16_flicker_delay(unsigned start_arg) { return stage16_data.flicker_delays[within(start_arg, STAGE16_PAIR, "stage16_flicker_delay")]; }

int16_t stage16_waver_first_vx(unsigned facing_left) { return stage16_data.waver_first_vxs[within(facing_left, STAGE16_PAIR, "stage16_waver_first_vx")]; }
uint8_t stage16_waver_heading(unsigned index) { return stage16_data.waver_headings[within(index, STAGE16_WAVER_HEADINGS, "stage16_waver_heading")]; }
uint8_t stage16_waver_aim(unsigned facing_left) { return stage16_data.waver_aims[within(facing_left, STAGE16_PAIR, "stage16_waver_aim")]; }

int16_t stage16_dart_first_vx(unsigned facing_left) { return stage16_data.dart_first_vxs[within(facing_left, STAGE16_PAIR, "stage16_dart_first_vx")]; }
uint8_t stage16_dart_angle(unsigned index) { return stage16_data.dart_angles[within(index, STAGE16_DART_ANGLES, "stage16_dart_angle")]; }

int16_t stage16_hopper_first_vx(unsigned facing_left) { return stage16_data.hopper_first_vxs[within(facing_left, STAGE16_PAIR, "stage16_hopper_first_vx")]; }
int16_t stage16_hopper_vx(unsigned facing_left) { return stage16_data.hopper_vxs[within(facing_left, STAGE16_PAIR, "stage16_hopper_vx")]; }

/* The word the entry names (the caller passes facing * 4 + a pick). */
int16_t stage16_spurt_vx(unsigned entry)
{
    return stage16_data.spurt_vxs[within(entry, STAGE16_SPURT_VXS, "stage16_spurt_vx")];
}

uint8_t stage16_orbiter_angle(unsigned index) { return stage16_data.orbiter_angles[within(index, STAGE16_ORBITERS, "stage16_orbiter_angle")]; }
uint8_t stage16_orbiter_x(unsigned index) { return stage16_data.orbiter_places[within(index, STAGE16_ORBITERS, "stage16_orbiter_x")].x; }
uint8_t stage16_orbiter_y(unsigned index) { return stage16_data.orbiter_places[within(index, STAGE16_ORBITERS, "stage16_orbiter_y")].y; }
uint8_t stage16_orbiter_side(unsigned index) { return stage16_data.orbiter_sides[within(index, STAGE16_ORBITERS, "stage16_orbiter_side")]; }

FrameList stage16_bubble_list(unsigned start_arg)
{
    return stage16_data.bubble_lists[within(start_arg, STAGE16_BUBBLE_LISTS, "stage16_bubble_list")];
}
