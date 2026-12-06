/*
 * stage12_tables.h: the tables of stage 12's objects' overlay (sector 12D9), read where the original's code read them.
 */
#ifndef RONDO_DATA_STAGE12_TABLES_H
#define RONDO_DATA_STAGE12_TABLES_H

#include <stdint.h>

/* SpewAndSettle12DA's ring: the speed's high bytes, X then Y, by direction (0 to 7). */
uint8_t stage12_spew_step_x(unsigned direction);
uint8_t stage12_spew_step_y(unsigned direction);

/* LoadSplash12DB's two speed words, by a pick (0 to 3). */
int16_t stage12_splash_vx(unsigned pick);
int16_t stage12_splash_vy(unsigned pick);
/* The list a splash sinks along (ListSink12DB). */
const uint8_t *stage12_sink_list(void);

/* LoadPieceByWork12DB's speeds by the piece's number (0 to 7): X then Y words, four bytes each. */
int16_t stage12_piece_vx(unsigned number);
int16_t stage12_piece_vy(unsigned number);

/* BoxByLeader12DD's boxes by the leader's frame less $43 (0 to 5): the box's X offset, Y offset, half width, half height. */
uint8_t stage12_box_dx(unsigned row);
uint8_t stage12_box_dy(unsigned row);
uint8_t stage12_box_half_w(unsigned row);
uint8_t stage12_box_half_h(unsigned row);

/* The lists the kinds step: the water crosser's, the rising pop's, the slowing flight's, the homing kinds', the falling burst's and the
   homing bit's. */
const uint8_t *stage12_cross_list(void);
const uint8_t *stage12_pop_list(void);
const uint8_t *stage12_slowing_list(void);
const uint8_t *stage12_hover_list(void);
const uint8_t *stage12_burst_list(void);
const uint8_t *stage12_bit_list(void);

/* ScatterFromSlot16_12DD: the X speed's high byte and the heading's base by slot $10's facing (0 or 1). */
uint8_t stage12_scatter_step(unsigned facing_left);
uint8_t stage12_scatter_heading(unsigned facing_left);

/* StartAngleByFacingArg12DD: the X speed's high byte by facing, and the angle by facing * 4 + the start argument. */
uint8_t stage12_start_step(unsigned facing_left);
uint8_t stage12_start_angle(unsigned index);

/* LoadAimFromAbove12DE: the X speed's high byte by slot $10's facing. */
uint8_t stage12_above_step(unsigned facing_left);

/* ShieldOnSlot10_12DE: the shield's hitbox offsets by the leader's frame less $74 (0 to 2): X offset then Y offset. */
uint8_t stage12_shield_dx(unsigned row);
uint8_t stage12_shield_dy(unsigned row);

#endif
