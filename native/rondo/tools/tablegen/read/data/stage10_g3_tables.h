/*
 * stage10_g3_tables.h: the tables of stage 10's objects' overlay (sector 1019) that kinds $38 to $40 read, at the addresses the original's
 * code read them at, in the objects' overlay. A frame list is a pointer for object_step_frames; a reader says which routine reads it.
 */
#ifndef RONDO_DATA_STAGE10_G3_TABLES_H
#define RONDO_DATA_STAGE10_G3_TABLES_H

#include <stdint.h>

/* @routine 101D:2DF ShootAtFrameAB_101D: its frame list (the kind $39 object's shot). */
const uint8_t *stage10_g3_shoot_list(void);

/* @routine 101D:3B4 FireWhenFacingPlayer101D: the high byte of its X speed (the move it makes once) by its facing (0 or 1). */
uint8_t stage10_g3_fire_speed(unsigned facing_left);

/* @routine 101D:4B0 ListThenHittable101D, 101D:4E8 OrbitSlot1F_101D, 101D:58A SetSpeedAwayFromPlayer101D, 101D:647 HoldAndSwallow101D:
   the frame lists of kind $3D's states. */
const uint8_t *stage10_g3_door_list(void);
const uint8_t *stage10_g3_orbit_list(void);
const uint8_t *stage10_g3_away_list(void);
const uint8_t *stage10_g3_swallow_list(void);

/* @routine 101D:58A SetSpeedAwayFromPlayer101D: the X speed (8.8) by the side of the player (0 right of him, 1 left of him). */
int16_t stage10_g3_away_speed(unsigned side);
/* @routine 101D:5BD MoveXAndAccelerate101D: the step (8.8) its X speed takes each frame, by the same side. */
int16_t stage10_g3_pull_step(unsigned side);

/* @routine 101D:781 PlayC792AndFall101D: the frame list of a falling piece. */
const uint8_t *stage10_g3_fall_list(void);

/* @routine 101D:6F3 StartBySlotThenFall101D: by four times the slot less $10 (a byte, as the original's index), the first move's X
   (axis 0) or Y (axis 1) and the speed's, each 8.8. */
int16_t stage10_g3_start_move(unsigned index, unsigned axis);
int16_t stage10_g3_start_speed(unsigned index, unsigned axis);

#endif
