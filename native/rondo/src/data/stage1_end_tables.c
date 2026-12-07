/*
 * stage1_end_tables.c: the readers of stage 1's kinds $2B and $2D's tables (stage1_end_tables.h), over the tables as the game holds
 * them (stage1_end_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it
 * took one.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/data_internal.h"
#include "data/stage1_end_data.h"
#include "data/stage1_end_tables.h"

/* An index past the table's entries: the five figures are started with the arguments 0 to 4 (stage1_sequence.c state_0), so another
   argument is a fault of the caller. */
static unsigned checked(const char *reader, unsigned index, unsigned entries)
{
    if (index >= entries) {
        fprintf(stderr, "rondo: %s: index %u is past the table's %u entries\n", reader, index, entries);
        exit(1);
    }
    return index;
}

uint16_t stage1_figure_x(unsigned arg) { return stage1_end_data.figure_xs[checked("stage1_figure_x", arg, STAGE1_FIGURES)]; }
uint16_t stage1_figure_y(unsigned arg) { return stage1_end_data.figure_ys[checked("stage1_figure_y", arg, STAGE1_FIGURES)]; }
int16_t stage1_figure_vx(unsigned arg) { return stage1_end_data.figure_vxs[checked("stage1_figure_vx", arg, STAGE1_FIGURES)]; }
int16_t stage1_figure_vy(unsigned arg) { return stage1_end_data.figure_vys[checked("stage1_figure_vy", arg, STAGE1_FIGURES)]; }
uint8_t stage1_figure_wait(unsigned arg) { return stage1_end_data.figure_waits[checked("stage1_figure_wait", arg, STAGE1_FIGURES)]; }

FrameList stage1_flyer_list(Stage1FlyerList list)
{
    return stage1_end_data.flyer_lists[list];
}

uint8_t stage1_flyer_shed_count(unsigned n) { return stage1_end_data.flyer_shed_counts[data_index(n, 8u, __func__)]; }
int16_t stage1_flyer_shed_vx(unsigned n) { return stage1_end_data.flyer_shed_steps[data_index(n, 8u, __func__)].vx; }
int16_t stage1_flyer_shed_vy(unsigned n) { return stage1_end_data.flyer_shed_steps[data_index(n, 8u, __func__)].vy; }
