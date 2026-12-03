/*
 * stage5_shared.h: the routines zStage 5's objects share, converted from the record's src/rondo/object/enemies_stage05_temp.c
 * (sectors 093C and 093D) that piece B's kinds ($26, $28, $2A, $2B, $2C) call. Their declarations are in object/stage5_b1.h
 * and object/stage5_b2.h under "wanted" and are not repeated; they keep the names and signatures declared there, so no caller
 * changes. What is declared here is what the file adds for the other files of the stage.
 */
#ifndef RONDO_OBJECT_STAGE5_SHARED_H
#define RONDO_OBJECT_STAGE5_SHARED_H

#include "object/stage5_b1.h"
#include "object/stage5_b2.h"

/* @routine 093C:1A5 PickTimersAtRandom: the timer pair (object_group_timer) from one of four pairs of a table, picked at random. */
void stage5_pick_timers_at_random(unsigned slot);
/* @routine 093C:1C1 PickAngleAtRandom: the angle pair (object_group_angle_wait) from one of four pairs of a table, picked at random. */
void stage5_pick_angle_at_random(unsigned slot);

#endif
