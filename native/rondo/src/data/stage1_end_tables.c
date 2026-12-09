/*
 * stage1_end_tables.c: the readers of stage 1's kinds $2B and $2D's tables (stage1_end_tables.h), over the tables as the game holds
 * them (stage1_end_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it
 * took one.
 */
#include "data/data_internal.h"
#include "data/stage1_end_data.h"
#include "data/stage1_end_tables.h"
#include "system/fault.h"

uint16_t stage1_figure_x(unsigned arg) { return stage1_end_data.figure_xs[fault_index("stage1_figure_x", "index", arg, STAGE1_FIGURES)]; }
uint16_t stage1_figure_y(unsigned arg) { return stage1_end_data.figure_ys[fault_index("stage1_figure_y", "index", arg, STAGE1_FIGURES)]; }
int16_t stage1_figure_vx(unsigned arg) { return stage1_end_data.figure_vxs[fault_index("stage1_figure_vx", "index", arg, STAGE1_FIGURES)]; }
int16_t stage1_figure_vy(unsigned arg) { return stage1_end_data.figure_vys[fault_index("stage1_figure_vy", "index", arg, STAGE1_FIGURES)]; }
uint8_t stage1_figure_wait(unsigned arg) { return stage1_end_data.figure_waits[fault_index("stage1_figure_wait", "index", arg, STAGE1_FIGURES)]; }

FrameList stage1_flyer_list(Stage1FlyerList list)
{
    return stage1_end_data.flyer_lists[list];
}

uint8_t stage1_flyer_shed_count(unsigned n) { return stage1_end_data.flyer_shed_counts[data_index(n, 8u, __func__)]; }
int16_t stage1_flyer_shed_vx(unsigned n) { return stage1_end_data.flyer_shed_steps[data_index(n, 8u, __func__)].vx; }
int16_t stage1_flyer_shed_vy(unsigned n) { return stage1_end_data.flyer_shed_steps[data_index(n, 8u, __func__)].vy; }
