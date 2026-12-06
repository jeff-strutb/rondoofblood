/*
 * stage1_end_tables.h: the tables of stage 1's objects' overlay (sector 0259) its kinds $2B and $2D read, at the addresses the
 * original's code read them at.
 */
#ifndef RONDO_STAGE1_END_TABLES_H
#define RONDO_STAGE1_END_TABLES_H

#include <stdint.h>

/* @routine 025B:36F: a figure's place, step and wait by its start argument (0 to 4) */
uint8_t stage1_figure_x_low(unsigned arg);
uint8_t stage1_figure_x_screen(unsigned arg);
uint8_t stage1_figure_y_low(unsigned arg);
uint8_t stage1_figure_y_screen(unsigned arg);
uint8_t stage1_figure_vx_high(unsigned arg);
uint8_t stage1_figure_vy_high(unsigned arg);
uint8_t stage1_figure_wait(unsigned arg);

/* @routine 025C:6B9: the flyer's lists, the counts it sheds burning pieces at (0 to 7) and their steps */
typedef enum Stage1FlyerList {
    S1F_LIST_ENTER,                     /* $BF16 */
    S1F_LIST_FLY,                       /* $BF8E */
    S1F_LIST_FALL,                      /* $BFDC */
    S1F_LISTS
} Stage1FlyerList;
const uint8_t *stage1_flyer_list(Stage1FlyerList list);
uint8_t stage1_flyer_shed_count(unsigned n);
uint8_t stage1_flyer_shed_vx_high(unsigned n);
uint8_t stage1_flyer_shed_vy_high(unsigned n);

#endif
