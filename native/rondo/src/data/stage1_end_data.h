/*
 * stage1_end_data.h: stage 1's closing figures' and flyer's tables as the game holds them: the schema of gen/stage1_end_data.c,
 * which tools/tablegen writes from the disc. data/stage1_end_tables.c reads them for the rest of the game (stage1_end_tables.h says
 * what each is). An array's length is the table's own entry count (the five figures, the eight shed counts); a reader checks its index against it.
 */
#ifndef RONDO_STAGE1_END_DATA_H
#define RONDO_STAGE1_END_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage1_end_tables.h"

typedef struct Stage1EndData {
    uint16_t figure_xs[STAGE1_FIGURES];         /* the pixel: screen byte high, low byte low */
    uint16_t figure_ys[STAGE1_FIGURES];
    int16_t figure_vxs[STAGE1_FIGURES];
    int16_t figure_vys[STAGE1_FIGURES];
    uint8_t figure_waits[STAGE1_FIGURES];
    FrameList flyer_lists[S1F_LISTS];           /* by Stage1FlyerList */
    uint8_t flyer_shed_counts[8];
    Stage1ShedStep flyer_shed_steps[8];         /* a pair a count: two bytes at twice the count */
} Stage1EndData;

extern const Stage1EndData stage1_end_data;

#endif
