/*
 * stage1_end_tables.c: the tables of stage 1's kinds $2B and $2D (stage1_end_tables.h), at the addresses the original's code read
 * them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage1_end_tables.h"

#define FIGURE_X_LOW 0xB44Eu
#define FIGURE_Y_LOW 0xB453u
#define FIGURE_X_SCREEN 0xB458u
#define FIGURE_Y_SCREEN 0xB45Du
#define FIGURE_VX_HIGH 0xB462u
#define FIGURE_VY_HIGH 0xB467u
#define FIGURE_WAIT 0xB46Cu
#define FLYER_SHED_COUNTS 0xC028u
#define FLYER_SHED_STEPS 0xC030u        /* X then Y speed's high byte, a pair a count */

uint8_t stage1_figure_x_low(unsigned arg) { return overlay_bytes(FIGURE_X_LOW)[arg & 0xFFu]; }
uint8_t stage1_figure_x_screen(unsigned arg) { return overlay_bytes(FIGURE_X_SCREEN)[arg & 0xFFu]; }
uint8_t stage1_figure_y_low(unsigned arg) { return overlay_bytes(FIGURE_Y_LOW)[arg & 0xFFu]; }
uint8_t stage1_figure_y_screen(unsigned arg) { return overlay_bytes(FIGURE_Y_SCREEN)[arg & 0xFFu]; }
uint8_t stage1_figure_vx_high(unsigned arg) { return overlay_bytes(FIGURE_VX_HIGH)[arg & 0xFFu]; }
uint8_t stage1_figure_vy_high(unsigned arg) { return overlay_bytes(FIGURE_VY_HIGH)[arg & 0xFFu]; }
uint8_t stage1_figure_wait(unsigned arg) { return overlay_bytes(FIGURE_WAIT)[arg & 0xFFu]; }

static const uint16_t flyer_lists[S1F_LISTS] = {
    [S1F_LIST_ENTER] = 0xBF16u, [S1F_LIST_FLY] = 0xBF8Eu, [S1F_LIST_FALL] = 0xBFDCu,
};

const uint8_t *stage1_flyer_list(Stage1FlyerList list)
{
    return overlay_bytes(flyer_lists[list]);
}

uint8_t stage1_flyer_shed_count(unsigned n) { return overlay_bytes(FLYER_SHED_COUNTS)[n & 7u]; }
uint8_t stage1_flyer_shed_vx_high(unsigned n) { return overlay_bytes(FLYER_SHED_STEPS)[(n & 7u) << 1]; }
uint8_t stage1_flyer_shed_vy_high(unsigned n) { return overlay_bytes(FLYER_SHED_STEPS)[((n & 7u) << 1) + 1u]; }
