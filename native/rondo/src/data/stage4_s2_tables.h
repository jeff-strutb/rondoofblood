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

/* ---- the boss's tail, the burning water and the walkers (kinds $28, $29, $2C; the record's stage04_objects_d.c) ---- */
uint8_t stage4_tail_bob(uint8_t phase);                 /* $C360 (TailByBodyState07DD): the Y step by phase */
uint16_t stage4_tail_speed(uint8_t row);                /* $C362: the X speed word by screen side, row doubled */
const uint8_t *stage4_tail_list(void);                  /* $C366 */
const uint8_t *stage4_burning_list(void);               /* $C3B4 (BurningWaterAtCounts07DD) */
uint16_t stage4_burning_level(uint8_t row);             /* $C3C1: the water level word by row */
uint8_t stage4_burning_time(uint8_t index);             /* $C3F5: eight counts */
uint8_t stage4_ember_speed(uint8_t row, unsigned k);    /* $C3FD (ThrowEmberOfRow07DD): X speed high (k 0) and Y speed high (k 1), row doubled */
uint8_t stage4_spawn_wait(uint8_t row);                 /* $C445 (SpawnWhenSlotsFree07DD): four waits by argument */
uint16_t stage4_enter_place(uint8_t row);               /* $C4C6 (EnterFromRandomSide07DD): the X word by number and facing */
uint16_t stage4_walk_speed(uint8_t row);                /* $C4EA (WalkOnLanding07DD): the X speed word by facing, row doubled */
const uint8_t *stage4_walk_list(uint8_t row);           /* the list the word at $C544 + row names (WalkUntilNearSlot4D07DD), row = argument doubled */
const uint8_t *stage4_spark_list(void);                 /* $C573 (SparkOnFirstScreen07DD) */

/* ---- the emitter, the entering part, the chain and the rider (kinds $30, $31, $33; stage04_objects_e.c and _f.c) ---- */
uint8_t stage4_emit_wait(uint8_t row, unsigned k);      /* $C5E7 (EmitAfterWait07DD): a word by number (k 0 low, 1 high), row doubled */
const uint8_t *stage4_step_list(void);                  /* $C610 (StepList07DDC610) */
uint8_t stage4_chain_power(uint8_t link);               /* $C740 (BreakChainOnHit07DD): the attack power by link */
uint8_t stage4_rider_place(uint8_t argument);           /* $C7A9 (StopAtPlaceOfRider07DD): the X to stop at, by argument */
uint16_t stage4_bounce_speed(uint8_t row);              /* $C7E3 (BounceToRest07DD): the Y speed word by bounce, row doubled */
const uint8_t *stage4_raise_list(void);                 /* $C8BC (RaiseSixSegments07DE) */
const uint8_t *stage4_homing_list(void);                /* $C922 (HomingOnPlayer07DE) */

/* ---- the thrower (kind $25; the record's stage04_objects_b.c) ---- */
uint8_t stage4_thrower_faces(uint8_t state);            /* $BAF4 (FacePlayerInSomeStates07DB): whether the state faces the player */
uint16_t stage4_thrower_walk_speed(uint8_t row);        /* $BBD4 (StepAndWalk07DB): the X speed word by direction, row doubled */
const uint8_t *stage4_thrower_walk_list(void);          /* $BBD8 */
uint8_t stage4_thrower_wait(uint8_t row);               /* $BC16 (AttackWhenWaitOver07DB): eight waits by number */
uint8_t stage4_thrower_move(uint8_t row);               /* $BCA5 (ChooseNextMove07DB): sixteen substates by number */
const uint8_t *stage4_thrower_list(unsigned which);     /* $BCF7, $BD3B, $BD59 (the three throws, ThrowAlongList07DB) */
const uint8_t *stage4_thrower_dash_list(void);          /* $BD98 (DashAlongList07DB) */
uint16_t stage4_thrower_dash_speed(uint8_t row);        /* $BDB1: the X speed word by facing, row doubled */
uint16_t stage4_thrower_bounce(uint8_t row);            /* $BDF5 (BurningDebris07DB): the Y speed word by bounce, row doubled */
const uint8_t *stage4_thrower_burning_list(void);       /* $BE03 */
uint8_t stage4_thrower_spark_time(uint8_t index);       /* $BE46 (SparkByCount07DB): eight counts */
uint8_t stage4_thrower_spark_speed(uint8_t row, unsigned k);   /* $BE4E: X speed high (k 0) and Y speed high (k 1), row doubled */
uint8_t stage4_thrower_throw_speed(uint8_t row, unsigned k);   /* $BFCC (ThrowFromHandAndMove07DB): X speed high (k 0) and Y speed high (k 1) by frame from 1, row doubled */

#endif
