/*
 * stage5_d_tables.h: the tables of zStage 5's kinds $39, $3B, $3C and $41 and of the routines the stage's rider-carrying kind $38
 * runs (the record's src/rondo/object/stage05_objects_d.c, runs D083 to D81B), read from the objects' overlay (object_tables.h
 * overlay_bytes). Each lies at the address the original's code read it at; a reader says which routine reads it. A frame list is a
 * pointer for object_step_frames.
 */
#ifndef RONDO_STAGE5_D_TABLES_H
#define RONDO_STAGE5_D_TABLES_H

#include <stdint.h>

#include "data/video_tables.h"

#define STAGE5_D_STRIPS 10u             /* the tile strips the dissolve works on */

uint8_t stage5_d_walk_speed(uint8_t direction);         /* StepAndPickSpeed093F: the X speed high byte by direction (0 left, 1 right) */
const uint8_t *stage5_d_walk_list(void);                /* StepAndPickSpeed093F */
uint8_t stage5_d_next_attack(uint8_t row);              /* PickNextAttack093F: the substate to go to, by the attack count's low three bits */
const uint8_t *stage5_d_slash_list(void);               /* SlashForward093F */
uint8_t stage5_d_slash_speed(uint8_t facing);           /* SlashForward093F: the X speed high byte by facing */
const uint8_t *stage5_d_backstep_list(void);            /* BackStepWaiting093F */
uint8_t stage5_d_backstep_speed(uint8_t facing);        /* BackStepWaiting093F */
uint8_t stage5_d_thrust_speed(uint8_t facing);          /* ThrustForward093F */
const uint8_t *stage5_d_thrust_list(void);              /* ThrustForward093F */
const uint8_t *stage5_d_throw_list(void);               /* ThrowRepeatedly093F */
uint8_t stage5_d_attack_pause(uint8_t row);             /* EndAttack093F: the next pause, by the attack count's low two bits */
const uint8_t *stage5_d_rain_list(void);                /* RainDown093F */
uint8_t stage5_d_rain_count(uint8_t row);               /* RainAtCounts093F: the eight counts a drop starts at */
uint8_t stage5_d_rain_speed(uint8_t row, unsigned k);   /* RainAtCounts093F: the drop's X (k 0) and Y (k 1) speed high bytes by row */
TileWord stage5_d_strip_place(unsigned strip);          /* DissolveStripX093F: where the strip lies */
uint8_t stage5_d_dagger_speed(uint8_t facing);          /* ThrownDagger093F: the one step it takes at its start, by facing */
const uint8_t *stage5_d_dagger_list(void);              /* FlyDagger093F */
uint8_t stage5_d_dagger_box(uint8_t row, unsigned k);   /* FlyDagger093F: the hit box (X offset, Y offset, half width, half height) by frame less the first */
uint16_t stage5_d_hop_speed(uint8_t facing);            /* HopFromFacing093F: the X speed word by facing */
uint8_t stage5_d_shield_box(uint8_t row, unsigned k);   /* ShieldOnHolder093F: the hit box by the holder's frame less one */
uint8_t stage5_d_wait(uint8_t argument);                /* WaitByArgument093F: the wait by start argument */
const uint8_t *stage5_d_walk_pause_list(uint8_t argument);   /* WalkAndPause093F: the list by start argument */

#endif
