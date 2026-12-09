/*
 * stage12_tables.c: the readers of stage 12's objects' overlay tables (stage12_tables.h), over the tables as the game holds them
 * (stage12_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it took one,
 * so a reader gives what the original read for every index the game can pass.
 */
#include "data/stage12_data.h"
#include "data/stage12_tables.h"
#include "system/fault.h"

int16_t stage12_spew_step_x(unsigned direction)
{
    return stage12_data.spew_steps[fault_index("stage12_spew_step_x", "index", direction, STAGE12_SPEW_DIRECTIONS)].vx;
}

int16_t stage12_spew_step_y(unsigned direction)
{
    return stage12_data.spew_steps[fault_index("stage12_spew_step_y", "index", direction, STAGE12_SPEW_DIRECTIONS)].vy;
}

int16_t stage12_splash_vx(unsigned pick)
{
    return stage12_data.splash_vx[fault_index("stage12_splash_vx", "index", pick, STAGE12_SPLASH_PICKS)];
}

int16_t stage12_splash_vy(unsigned pick)
{
    return stage12_data.splash_vy[fault_index("stage12_splash_vy", "index", pick, STAGE12_SPLASH_PICKS)];
}

FrameList stage12_sink_list(void)
{
    return stage12_data.sink_list;
}

int16_t stage12_piece_vx(unsigned number)
{
    return stage12_data.piece_speeds[fault_index("stage12_piece_vx", "index", number, STAGE12_PIECES)].vx;
}

int16_t stage12_piece_vy(unsigned number)
{
    return stage12_data.piece_speeds[fault_index("stage12_piece_vy", "index", number, STAGE12_PIECES)].vy;
}

uint8_t stage12_box_dx(unsigned row)
{
    return stage12_data.boxes[fault_index("stage12_box_dx", "index", row, STAGE12_BOX_ROWS)].dx;
}

uint8_t stage12_box_dy(unsigned row)
{
    return stage12_data.boxes[fault_index("stage12_box_dy", "index", row, STAGE12_BOX_ROWS)].dy;
}

uint8_t stage12_box_half_w(unsigned row)
{
    return stage12_data.boxes[fault_index("stage12_box_half_w", "index", row, STAGE12_BOX_ROWS)].half_w;
}

uint8_t stage12_box_half_h(unsigned row)
{
    return stage12_data.boxes[fault_index("stage12_box_half_h", "index", row, STAGE12_BOX_ROWS)].half_h;
}

FrameList stage12_cross_list(void) { return stage12_data.cross_list; }
FrameList stage12_pop_list(void) { return stage12_data.pop_list; }
FrameList stage12_slowing_list(void) { return stage12_data.slowing_list; }
FrameList stage12_hover_list(void) { return stage12_data.hover_list; }
FrameList stage12_burst_list(void) { return stage12_data.burst_list; }
FrameList stage12_bit_list(void) { return stage12_data.bit_list; }

uint8_t stage12_scatter_step(unsigned facing_left) { return stage12_data.scatter_steps[fault_index("stage12_scatter_step", "index", facing_left, STAGE12_FACINGS)]; }
uint8_t stage12_scatter_heading(unsigned facing_left) { return stage12_data.scatter_headings[fault_index("stage12_scatter_heading", "index", facing_left, STAGE12_FACINGS)]; }

int16_t stage12_start_step(unsigned facing_left) { return stage12_data.start_steps[fault_index("stage12_start_step", "index", facing_left, STAGE12_FACINGS)]; }
uint8_t stage12_start_angle(unsigned index) { return stage12_data.start_angles[fault_index("stage12_start_angle", "index", index, STAGE12_START_ANGLES)]; }

int16_t stage12_above_step(unsigned facing_left) { return stage12_data.above_steps[fault_index("stage12_above_step", "index", facing_left, STAGE12_FACINGS)]; }

uint8_t stage12_shield_dx(unsigned row)
{
    return stage12_data.shield_offsets[fault_index("stage12_shield_dx", "index", row, STAGE12_SHIELD_ROWS)].x;
}

uint8_t stage12_shield_dy(unsigned row)
{
    return stage12_data.shield_offsets[fault_index("stage12_shield_dy", "index", row, STAGE12_SHIELD_ROWS)].y;
}
