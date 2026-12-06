/*
 * stage5_b2_tables.h: the tables of zStage 5's kinds $2B, $2C and $2E (the record's src/rondo/object/stage05_objects_b.c, the
 * routines of runs C016 to CF61), read from the objects' overlay (data_internal.h overlay_bytes). Each lies at the address the
 * original's code read it at; a reader says which routine reads it. A frame list is a pointer for object_step_frames.
 */
#ifndef RONDO_STAGE5_B2_TABLES_H
#define RONDO_STAGE5_B2_TABLES_H

#include <stdint.h>

uint16_t stage5_b2_pull(unsigned side);                 /* $C0BC (ChaseAndRise093D): the X speed it gains by side, a word */
uint8_t stage5_b2_slash_speed(uint8_t number);          /* $C50A (SlashAlongList093D): the X speed high byte by byte E */
const uint8_t *stage5_b2_slash_list(void);              /* $C50C (SlashAlongList093D) */
const uint8_t *stage5_b2_land_list(void);               /* $C5BA (LandThenWait093DC595) */
uint16_t stage5_b2_hop_speed(unsigned side);            /* $C602 (HopAtPlayer093D): the X speed by side, a word */
uint8_t stage5_b2_faces_player(uint8_t state);          /* $C80D (FacePlayerInSomeStates093D): whether the state faces the player */
uint8_t stage5_b2_grabs(uint8_t state);                 /* $C842 (GrabWhenStruckOrIdle093E): whether the state grabs */
uint8_t stage5_b2_hitbox_row(uint8_t index);            /* $CF4A (SetHitBoxByFrame093E): the box's row by the frame less $59 */
uint8_t stage5_b2_hitbox_byte(uint8_t offset, unsigned k);  /* $CF61: the row's four bytes (X, Y offset, half width, half height); offset is row*4 */

#endif
