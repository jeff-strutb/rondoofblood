/*
 * stage12_tables.c: the readers of stage 12's objects' overlay tables (stage12_tables.h), over the tables as the game holds them
 * (stage12_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it took one,
 * so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage12_data.h"
#include "data/stage12_tables.h"

/* An index a table has no entry for: one the code does not give (tools/tablegen gen_stage12.c names each table's domain). */
static unsigned within(unsigned index, unsigned count, const char *what)
{
    if (index >= count) {
        fprintf(stderr, "rondo: %s: index %u, the table has %u entries\n", what, index, count);
        exit(1);
    }
    return index;
}

int16_t stage12_spew_step_x(unsigned direction)
{
    return stage12_data.spew_steps[within(direction, STAGE12_SPEW_DIRECTIONS, "stage12_spew_step_x")].vx;
}

int16_t stage12_spew_step_y(unsigned direction)
{
    return stage12_data.spew_steps[within(direction, STAGE12_SPEW_DIRECTIONS, "stage12_spew_step_y")].vy;
}

int16_t stage12_splash_vx(unsigned pick)
{
    return stage12_data.splash_vx[within(pick, STAGE12_SPLASH_PICKS, "stage12_splash_vx")];
}

int16_t stage12_splash_vy(unsigned pick)
{
    return stage12_data.splash_vy[within(pick, STAGE12_SPLASH_PICKS, "stage12_splash_vy")];
}

FrameList stage12_sink_list(void)
{
    return stage12_data.sink_list;
}

int16_t stage12_piece_vx(unsigned number)
{
    return stage12_data.piece_speeds[within(number, STAGE12_PIECES, "stage12_piece_vx")].vx;
}

int16_t stage12_piece_vy(unsigned number)
{
    return stage12_data.piece_speeds[within(number, STAGE12_PIECES, "stage12_piece_vy")].vy;
}

uint8_t stage12_box_dx(unsigned row)
{
    return stage12_data.boxes[within(row, STAGE12_BOX_ROWS, "stage12_box_dx")].dx;
}

uint8_t stage12_box_dy(unsigned row)
{
    return stage12_data.boxes[within(row, STAGE12_BOX_ROWS, "stage12_box_dy")].dy;
}

uint8_t stage12_box_half_w(unsigned row)
{
    return stage12_data.boxes[within(row, STAGE12_BOX_ROWS, "stage12_box_half_w")].half_w;
}

uint8_t stage12_box_half_h(unsigned row)
{
    return stage12_data.boxes[within(row, STAGE12_BOX_ROWS, "stage12_box_half_h")].half_h;
}

FrameList stage12_cross_list(void) { return stage12_data.cross_list; }
FrameList stage12_pop_list(void) { return stage12_data.pop_list; }
FrameList stage12_slowing_list(void) { return stage12_data.slowing_list; }
FrameList stage12_hover_list(void) { return stage12_data.hover_list; }
FrameList stage12_burst_list(void) { return stage12_data.burst_list; }
FrameList stage12_bit_list(void) { return stage12_data.bit_list; }

uint8_t stage12_scatter_step(unsigned facing_left) { return stage12_data.scatter_steps[within(facing_left, STAGE12_FACINGS, "stage12_scatter_step")]; }
uint8_t stage12_scatter_heading(unsigned facing_left) { return stage12_data.scatter_headings[within(facing_left, STAGE12_FACINGS, "stage12_scatter_heading")]; }

int16_t stage12_start_step(unsigned facing_left) { return stage12_data.start_steps[within(facing_left, STAGE12_FACINGS, "stage12_start_step")]; }
uint8_t stage12_start_angle(unsigned index) { return stage12_data.start_angles[within(index, STAGE12_START_ANGLES, "stage12_start_angle")]; }

int16_t stage12_above_step(unsigned facing_left) { return stage12_data.above_steps[within(facing_left, STAGE12_FACINGS, "stage12_above_step")]; }

uint8_t stage12_shield_dx(unsigned row)
{
    return stage12_data.shield_offsets[within(row, STAGE12_SHIELD_ROWS, "stage12_shield_dx")].x;
}

uint8_t stage12_shield_dy(unsigned row)
{
    return stage12_data.shield_offsets[within(row, STAGE12_SHIELD_ROWS, "stage12_shield_dy")].y;
}
