/*
 * lob_tables.h: the tables of the lob and the faller (object/lob.c), in each stage overlay that has a copy of their code: stage 4's
 * (sector 07DC, the record's StartLobTowardPlayer, StepLobArc and FallAnimatedThenBecomeKind9B), stage 7's (sector 0BFC,
 * LeapAtPlayer0BFC, ArcWithGravity24_0BFC and HopThenBecome9B_0BFC) and stage 8's (sector 0D5E, StartLobTowardPlayerB, StepLobArcB
 * and FlyArcThenKind9B0D5E). The overlay names which copy. They are read over the tables as the game holds them (lob_data.h,
 * written by tools/tablegen).
 */
#ifndef RONDO_LOB_TABLES_H
#define RONDO_LOB_TABLES_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/object_tables.h"

/* The lob's X speed (8.8) by the player's distance in steps of 32 pixels, and the list it plays in the air. */
int16_t lob_speed(ObjectTablesStage stage, unsigned distance_step);
FrameList lob_list(ObjectTablesStage stage);
/* The faller's lists, by its pick. */
FrameList lob_fall_list(ObjectTablesStage stage, unsigned pick);

#endif
