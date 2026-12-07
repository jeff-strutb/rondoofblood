/*
 * stage1_end_tables.h: the tables of stage 1's objects' overlay (sector 0259) its kinds $2B and $2D read, held in
 * data/stage1_end_data.h. A reader says which routine reads it.
 */
#ifndef RONDO_STAGE1_END_TABLES_H
#define RONDO_STAGE1_END_TABLES_H

#include <stdint.h>

#include "data/frame_list.h"

/* @routine 025B:36F: a figure's place, step and wait by its start argument (0 to 4: the five figures kind $2B is started for, object/stage1_sequence.c state_0) */
#define STAGE1_FIGURES 5
uint16_t stage1_figure_x(unsigned arg);                    /* the whole pixel: screen and low byte */
uint16_t stage1_figure_y(unsigned arg);
int16_t stage1_figure_vx(unsigned arg);                   /* the whole speed, 8.8 */
int16_t stage1_figure_vy(unsigned arg);
uint8_t stage1_figure_wait(unsigned arg);

/* @routine 025C:6B9: the flyer's lists, the counts it sheds burning pieces at (0 to 7) and their steps */
typedef enum Stage1FlyerList {
    S1F_LIST_ENTER,                     /* $BF16 */
    S1F_LIST_FLY,                       /* $BF8E */
    S1F_LIST_FALL,                      /* $BFDC */
    S1F_LISTS
} Stage1FlyerList;
FrameList stage1_flyer_list(Stage1FlyerList list);
typedef struct Stage1ShedStep {
    int16_t vx, vy;                     /* the whole speeds, 8.8 */
} Stage1ShedStep;
uint8_t stage1_flyer_shed_count(unsigned n);
int16_t stage1_flyer_shed_vx(unsigned n);
int16_t stage1_flyer_shed_vy(unsigned n);

#endif
