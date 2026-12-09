/*
 * stage16_tables.c: the readers of stage 16's own kinds' tables (stage16_tables.h), over the tables as the game holds them
 * (stage16_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it took one,
 * so a reader gives what the original read for every index the game can pass.
 */
#include "data/stage16_data.h"
#include "data/stage16_tables.h"
#include "system/fault.h"

FrameList stage16_list(Stage16List list)
{
    return stage16_data.lists[list];
}

Stage16Box stage16_shield_box(unsigned start_arg)
{
    return stage16_data.shield_boxes[fault_index("stage16_shield_box", "index", start_arg, STAGE16_SHIELD_BOXES)];
}

int16_t stage16_emitter_first_vx(unsigned facing_left) { return stage16_data.emitter_first_vxs[fault_index("stage16_emitter_first_vx", "index", facing_left, STAGE16_PAIR)]; }
int16_t stage16_emitter_first_vy(unsigned slot_less_30) { return stage16_data.emitter_first_vys[fault_index("stage16_emitter_first_vy", "index", slot_less_30, STAGE16_PAIR)]; }
int16_t stage16_emitter_vx(unsigned facing_left) { return stage16_data.emitter_vxs[fault_index("stage16_emitter_vx", "index", facing_left, STAGE16_PAIR)]; }
int16_t stage16_emitter_pull(unsigned facing_left) { return stage16_data.emitter_pulls[fault_index("stage16_emitter_pull", "index", facing_left, STAGE16_PAIR)]; }

int16_t stage16_scatter_first_vx(unsigned facing_left) { return stage16_data.scatter_first_vxs[fault_index("stage16_scatter_first_vx", "index", facing_left, STAGE16_PAIR)]; }
int16_t stage16_flight_second_pull(unsigned facing_left) { return stage16_data.flight_second_pulls[fault_index("stage16_flight_second_pull", "index", facing_left, STAGE16_PAIR)]; }

uint8_t stage16_glow_list_number(unsigned frame_less_73) { return stage16_data.glow_list_numbers[fault_index("stage16_glow_list_number", "index", frame_less_73, STAGE16_GLOW_LIST_NUMBERS)]; }

Stage16Box stage16_glow_box(unsigned frame_less_7f)
{
    return stage16_data.glow_boxes[fault_index("stage16_glow_box", "index", frame_less_7f, STAGE16_GLOW_BOXES)];
}

uint8_t stage16_flicker_delay(unsigned start_arg) { return stage16_data.flicker_delays[fault_index("stage16_flicker_delay", "index", start_arg, STAGE16_PAIR)]; }

int16_t stage16_waver_first_vx(unsigned facing_left) { return stage16_data.waver_first_vxs[fault_index("stage16_waver_first_vx", "index", facing_left, STAGE16_PAIR)]; }
uint8_t stage16_waver_heading(unsigned index) { return stage16_data.waver_headings[fault_index("stage16_waver_heading", "index", index, STAGE16_WAVER_HEADINGS)]; }
uint8_t stage16_waver_aim(unsigned facing_left) { return stage16_data.waver_aims[fault_index("stage16_waver_aim", "index", facing_left, STAGE16_PAIR)]; }

int16_t stage16_dart_first_vx(unsigned facing_left) { return stage16_data.dart_first_vxs[fault_index("stage16_dart_first_vx", "index", facing_left, STAGE16_PAIR)]; }
uint8_t stage16_dart_angle(unsigned index) { return stage16_data.dart_angles[fault_index("stage16_dart_angle", "index", index, STAGE16_DART_ANGLES)]; }

int16_t stage16_hopper_first_vx(unsigned facing_left) { return stage16_data.hopper_first_vxs[fault_index("stage16_hopper_first_vx", "index", facing_left, STAGE16_PAIR)]; }
int16_t stage16_hopper_vx(unsigned facing_left) { return stage16_data.hopper_vxs[fault_index("stage16_hopper_vx", "index", facing_left, STAGE16_PAIR)]; }

/* The word the entry names (the caller passes facing * 4 + a pick). */
int16_t stage16_spurt_vx(unsigned entry)
{
    return stage16_data.spurt_vxs[fault_index("stage16_spurt_vx", "index", entry, STAGE16_SPURT_VXS)];
}

uint8_t stage16_orbiter_angle(unsigned index) { return stage16_data.orbiter_angles[fault_index("stage16_orbiter_angle", "index", index, STAGE16_ORBITERS)]; }
uint8_t stage16_orbiter_x(unsigned index) { return stage16_data.orbiter_places[fault_index("stage16_orbiter_x", "index", index, STAGE16_ORBITERS)].x; }
uint8_t stage16_orbiter_y(unsigned index) { return stage16_data.orbiter_places[fault_index("stage16_orbiter_y", "index", index, STAGE16_ORBITERS)].y; }
uint8_t stage16_orbiter_side(unsigned index) { return stage16_data.orbiter_sides[fault_index("stage16_orbiter_side", "index", index, STAGE16_ORBITERS)]; }

FrameList stage16_bubble_list(unsigned start_arg)
{
    return stage16_data.bubble_lists[fault_index("stage16_bubble_list", "index", start_arg, STAGE16_BUBBLE_LISTS)];
}
