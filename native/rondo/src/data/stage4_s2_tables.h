/*
 * stage4_s2_tables.h: the tables of stage 4's second slice of objects (the overlay at sectors 07DC and 07DD, $B9xx to $C7xx),
 * read from the objects' overlay (object_tables.h overlay_bytes). Each lies at the address the original's code read it at; a
 * reader says which routine reads it. A frame list is a pointer for object_step_frames.
 */
#ifndef RONDO_STAGE4_S2_TABLES_H
#define RONDO_STAGE4_S2_TABLES_H

#include <stdint.h>

/* ---- the lob and the falling kind ($23, $24) ---- */
uint16_t stage4_lob_speed(uint8_t row);                 /* $BA21 (StartLobTowardPlayer): a word each, by the distance's 32-pixel steps, row doubled */
const uint8_t *stage4_lob_list(void);                   /* $B848 (StepLobArc) */
const uint8_t *stage4_fall_list(uint8_t row);           /* the list the word at $BA89 + row names (FallAnimatedThenBecomeKind9B) */

/* ---- the shots and the boss's parts (kinds $26, $27, $2A, $2B; the record's stage04_objects_c.c) ---- */
uint16_t stage4_shot_level_speed(uint8_t number);       /* $BEC9: the X speed word by shot number (LaunchByKindOfShot07DB) */
uint16_t stage4_shot_hop_speed(uint8_t row);            /* $BECD: the hop's X speed word by the distance's 32-pixel steps, row doubled */
uint8_t stage4_shot_start(uint8_t row, unsigned k);     /* $BEF9: X speed high (k 0) and Y speed high (k 1) by number, row doubled */
const uint8_t *stage4_shot_list(void);                  /* $BF2F */
uint8_t stage4_steer(uint8_t row, unsigned k);          /* $BF78: four bytes by direction doubled twice: step word (k 0, 1), limit word (k 2, 3) */
uint8_t stage4_leap_speed(uint8_t facing);              /* $C00C (LeapByBodyFacing07DB): X speed high by facing */
uint16_t stage4_boss_place(uint8_t row);                /* $C0D7 (BossSetUp07DD): the boss's X word by section from 1, row doubled */
const uint8_t *stage4_circle_list(void);                /* $C11A (CircleBodyTwoBelow07DD) */
uint8_t stage4_spark_time(uint8_t index);               /* $C166 (SparksAtCounts07DD): sixteen counts */
uint8_t stage4_spark_speed(uint8_t index);              /* $C176: X speed high by count */
const uint8_t *stage4_water_list(void);                 /* $C21A (FlickerWaterThenNext07DD) */
uint16_t stage4_water_level(uint8_t row);               /* $C21F: the water level word by row */

#endif
