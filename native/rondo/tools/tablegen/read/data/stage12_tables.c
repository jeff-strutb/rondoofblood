/*
 * stage12_tables.c: the tables of stage 12's objects' overlay (stage12_tables.h), at the addresses the original's code read them at,
 * in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage12_tables.h"

#define SPEW_STEPS 0xAECEu              /* X then Y, a pair a direction */
#define SPLASH_X 0xB3EDu                /* words */
#define SPLASH_Y 0xB3F5u
#define SINK_LIST 0xB411u
#define PIECE_SPEEDS 0xB0D0u            /* four bytes a piece: X word, Y word */
#define BOXES 0xC6E1u                   /* four bytes a row */
#define CROSS_LIST 0xC743u
#define POP_LIST 0xCA1Fu
#define SLOWING_LIST 0xC27Du
#define HOVER_LIST 0xC351u
#define BURST_LIST 0xCF0Du
#define BIT_LIST 0xB8BFu
#define SCATTER_STEPS 0xC255u
#define SCATTER_HEADINGS 0xC257u
#define START_STEPS 0xC2B6u
#define START_ANGLES 0xC2B8u
#define ABOVE_STEPS 0xCEEAu
#define SHIELD_OFFSETS 0xD010u          /* two bytes a row */

static int16_t word_at(uint16_t address)
{
    const uint8_t *p = overlay_bytes(address);

    return (int16_t)(p[0] | p[1] << 8);
}

uint8_t stage12_spew_step_x(unsigned direction) { return overlay_bytes(SPEW_STEPS)[(direction & 7u) << 1]; }
uint8_t stage12_spew_step_y(unsigned direction) { return overlay_bytes(SPEW_STEPS)[((direction & 7u) << 1) + 1u]; }

int16_t stage12_splash_vx(unsigned pick) { return word_at((uint16_t)(SPLASH_X + ((pick & 3u) << 1))); }
int16_t stage12_splash_vy(unsigned pick) { return word_at((uint16_t)(SPLASH_Y + ((pick & 3u) << 1))); }
const uint8_t *stage12_sink_list(void) { return overlay_bytes(SINK_LIST); }

int16_t stage12_piece_vx(unsigned number) { return word_at((uint16_t)(PIECE_SPEEDS + (uint8_t)(number << 2))); }
int16_t stage12_piece_vy(unsigned number) { return word_at((uint16_t)(PIECE_SPEEDS + 2u + (uint8_t)(number << 2))); }

uint8_t stage12_box_dx(unsigned row) { return overlay_bytes(BOXES)[(uint8_t)(row << 2)]; }
uint8_t stage12_box_dy(unsigned row) { return overlay_bytes(BOXES)[(uint8_t)(row << 2) + 1u]; }
uint8_t stage12_box_half_w(unsigned row) { return overlay_bytes(BOXES)[(uint8_t)(row << 2) + 2u]; }
uint8_t stage12_box_half_h(unsigned row) { return overlay_bytes(BOXES)[(uint8_t)(row << 2) + 3u]; }

const uint8_t *stage12_cross_list(void) { return overlay_bytes(CROSS_LIST); }
const uint8_t *stage12_pop_list(void) { return overlay_bytes(POP_LIST); }
const uint8_t *stage12_slowing_list(void) { return overlay_bytes(SLOWING_LIST); }
const uint8_t *stage12_hover_list(void) { return overlay_bytes(HOVER_LIST); }
const uint8_t *stage12_burst_list(void) { return overlay_bytes(BURST_LIST); }
const uint8_t *stage12_bit_list(void) { return overlay_bytes(BIT_LIST); }

uint8_t stage12_scatter_step(unsigned facing_left) { return overlay_bytes(SCATTER_STEPS)[facing_left & 0xFFu]; }
uint8_t stage12_scatter_heading(unsigned facing_left) { return overlay_bytes(SCATTER_HEADINGS)[facing_left & 0xFFu]; }

uint8_t stage12_start_step(unsigned facing_left) { return overlay_bytes(START_STEPS)[facing_left & 0xFFu]; }
uint8_t stage12_start_angle(unsigned index) { return overlay_bytes(START_ANGLES)[index & 0xFFu]; }

uint8_t stage12_above_step(unsigned facing_left) { return overlay_bytes(ABOVE_STEPS)[facing_left & 0xFFu]; }

uint8_t stage12_shield_dx(unsigned row) { return overlay_bytes(SHIELD_OFFSETS)[(uint8_t)(row << 1)]; }
uint8_t stage12_shield_dy(unsigned row) { return overlay_bytes(SHIELD_OFFSETS)[(uint8_t)(row << 1) + 1u]; }
