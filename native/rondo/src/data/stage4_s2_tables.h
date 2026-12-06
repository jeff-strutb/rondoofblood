/*
 * stage4_s2_tables.h: the tables of stage 4's second slice of objects (the overlay at sectors 07DC and 07DD, $B9xx to $C7xx), held
 * in data/stage4_s2_data.h. A reader says which routine reads it. A row or a number a reader takes is what the original's caller
 * computed (a byte, doubled for a word table); a reader gives the entry that byte names for every value the callers can pass,
 * which stage4_s2_data.h says for each table. A frame list is a FrameList for object_play_list.
 */
#ifndef RONDO_STAGE4_S2_TABLES_H
#define RONDO_STAGE4_S2_TABLES_H

#include <stdint.h>

#include "data/frame_list.h"

/* (the lob's and the faller's tables, kinds $23 and $24, are data/lob_tables.h's) */

/* The X and Y speeds of a table row (8.8; whole pixels a frame, no fraction). */
typedef struct Stage4Speed {
    int16_t vx, vy;
} Stage4Speed;
/* The step and the limit of a steering row. */
typedef struct Stage4Steer {
    uint16_t step, limit;
} Stage4Steer;

/* ---- the shots and the boss's parts (kinds $26, $27, $2A, $2B; the record's stage04_objects_c.c) ---- */
uint16_t stage4_shot_level_speed(uint8_t number);       /* the X speed word by shot number, 0 or 1 (LaunchByKindOfShot07DB) */
uint16_t stage4_shot_hop_speed(uint8_t row);            /* the hop's X speed word by the distance's 32-pixel steps, row doubled */
Stage4Speed stage4_shot_start(unsigned number);         /* X and Y speed by shot number, 0 to 2 */
FrameList stage4_shot_list(void);
Stage4Steer stage4_steer(unsigned row);                 /* by direction: 0 (launched right) or 1 (left) */
int16_t stage4_leap_vx(uint8_t facing);                  /* (LeapByBodyFacing07DB): X speed by facing (whole pixels) */
uint16_t stage4_boss_place(uint8_t row);                /* (BossSetUp07DD): the boss's X word by section less 1, row doubled in a byte */
FrameList stage4_circle_list(void);                     /* (CircleBodyTwoBelow07DD) */
uint8_t stage4_spark_time(uint8_t index);               /* (SparksAtCounts07DD): sixteen counts */
int16_t stage4_spark_vx(uint8_t index);                  /* X speed by count (whole pixels) */
FrameList stage4_water_list(void);                      /* (FlickerWaterThenNext07DD) */
uint16_t stage4_water_level(uint8_t row);               /* the water level word by row, doubled in a byte */

/* ---- the boss's tail, the burning water and the walkers (kinds $28, $29, $2C; the record's stage04_objects_d.c) ---- */
uint8_t stage4_tail_bob(uint8_t phase);                 /* (TailByBodyState07DD): the Y step by phase */
uint16_t stage4_tail_speed(uint8_t row);                /* the X speed word by screen side, row doubled */
FrameList stage4_tail_list(void);
FrameList stage4_burning_list(void);                    /* (BurningWaterAtCounts07DD) */
uint16_t stage4_burning_level(uint8_t row);             /* the water level word by row, doubled */
uint8_t stage4_burning_time(uint8_t index);             /* eight counts */
Stage4Speed stage4_ember_speed(unsigned row);           /* (ThrowEmberOfRow07DD): by row, 0 to 7 */
uint8_t stage4_spawn_wait(uint8_t row);                 /* (SpawnWhenSlotsFree07DD): four waits by argument, in a byte */
uint16_t stage4_enter_place(uint8_t row);               /* (EnterFromRandomSide07DD): the X word by number and facing, row doubled in a byte */
uint16_t stage4_walk_speed(uint8_t row);                /* (WalkOnLanding07DD): the X speed word by facing, row doubled */
FrameList stage4_walk_list(uint8_t row);                /* (WalkUntilNearSlot4D07DD): by argument, row = argument doubled in a byte */
FrameList stage4_spark_list(void);                      /* (SparkOnFirstScreen07DD) */

/* ---- the emitter, the entering part, the chain and the rider (kinds $30, $31, $33; stage04_objects_e.c and _f.c) ---- */
uint16_t stage4_emit_wait(unsigned number);             /* (EmitAfterWait07DD): the wait word by the start argument's low two bits */
FrameList stage4_step_list(void);                       /* (StepList07DDC610) */
uint8_t stage4_chain_power(uint8_t link);               /* (BreakChainOnHit07DD): the attack power by link, 0 to 5 */
uint8_t stage4_rider_place(uint8_t argument);           /* (StopAtPlaceOfRider07DD): the X to stop at, by argument (bit 7 dropped) */
uint16_t stage4_bounce_speed(uint8_t row);              /* (BounceToRest07DD): the Y speed word by bounce, row doubled */
FrameList stage4_raise_list(void);                      /* (RaiseSixSegments07DE) */
FrameList stage4_homing_list(void);                     /* (HomingOnPlayer07DE) */

/* ---- the thrower (kind $25; the record's stage04_objects_b.c) ---- */
uint8_t stage4_thrower_faces(uint8_t state);            /* (FacePlayerInSomeStates07DB): whether the state, 0 to 5, faces the player */
uint16_t stage4_thrower_walk_speed(uint8_t row);        /* (StepAndWalk07DB): the X speed word by direction, row doubled */
FrameList stage4_thrower_walk_list(void);
uint8_t stage4_thrower_wait(uint8_t row);               /* (AttackWhenWaitOver07DB): eight waits by number, in a byte */
uint8_t stage4_thrower_move(uint8_t row);               /* (ChooseNextMove07DB): sixteen substates by number, in a byte */
FrameList stage4_thrower_list(unsigned which);          /* (the three throws, ThrowAlongList07DB), 0 to 2 */
FrameList stage4_thrower_dash_list(void);               /* (DashAlongList07DB) */
uint16_t stage4_thrower_dash_speed(uint8_t row);        /* the X speed word by facing, row doubled */
uint16_t stage4_thrower_bounce(uint8_t row);            /* (BurningDebris07DB): the Y speed word by bounce, row doubled, bounce 0 to 6 */
FrameList stage4_thrower_burning_list(void);
uint8_t stage4_thrower_spark_time(uint8_t index);       /* (SparkByCount07DB): eight counts */
Stage4Speed stage4_thrower_spark_speed(unsigned row);   /* X and Y speed by row, 0 to 7 */
Stage4Speed stage4_thrower_throw_speed(unsigned frame_less_1);  /* (ThrowFromHandAndMove07DB): by the thrower's frame from 1, in a byte doubled */

#endif
