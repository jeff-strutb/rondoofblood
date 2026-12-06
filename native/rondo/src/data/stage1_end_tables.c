/*
 * stage1_end_tables.c: the readers of stage 1's kinds $2B and $2D's tables (stage1_end_tables.h), over the tables as the game holds
 * them (stage1_end_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it
 * took one.
 */
#include "data/stage1_end_data.h"
#include "data/stage1_end_tables.h"

uint16_t stage1_figure_x(unsigned arg) { return stage1_end_data.figure_xs[arg & 0xFFu]; }
uint16_t stage1_figure_y(unsigned arg) { return stage1_end_data.figure_ys[arg & 0xFFu]; }
int16_t stage1_figure_vx(unsigned arg) { return stage1_end_data.figure_vxs[arg & 0xFFu]; }
int16_t stage1_figure_vy(unsigned arg) { return stage1_end_data.figure_vys[arg & 0xFFu]; }
uint8_t stage1_figure_wait(unsigned arg) { return stage1_end_data.figure_waits[arg & 0xFFu]; }

FrameList stage1_flyer_list(Stage1FlyerList list)
{
    return stage1_end_data.flyer_lists[list];
}

uint8_t stage1_flyer_shed_count(unsigned n) { return stage1_end_data.flyer_shed_counts[n & 7u]; }
int16_t stage1_flyer_shed_vx(unsigned n) { return stage1_end_data.flyer_shed_steps[n & 7u].vx; }
int16_t stage1_flyer_shed_vy(unsigned n) { return stage1_end_data.flyer_shed_steps[n & 7u].vy; }
