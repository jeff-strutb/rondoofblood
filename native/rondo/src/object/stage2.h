/*
 * stage2.h: stage 2's object kinds, one function for each handler its table (the objects' overlay at sector 0519, the table at
 * $AB3A) names. The files stage2_*.c hold them; stage2.c is the dispatch. A kind is added here and as a case in stage2.c.
 */
#ifndef RONDO_OBJECT_STAGE2_H
#define RONDO_OBJECT_STAGE2_H

#include "object/object.h"
#include "player/player.h"

/* The player's forced pad, which the stages' scene objects set to make him walk on by himself (player.h's PlayerOwn). */
#define PLAYER_PAD_FORCE_FRAMES(o) (OBJECT_OWN(PlayerOwn, o)->pad_force_frames)
#define PLAYER_PAD_FORCED(o) (OBJECT_OWN(PlayerOwn, o)->pad_forced)

void stage2_kind_17(unsigned slot);     /* @routine 051A:01D TilePieceObject051A: the tile piece, drawn by tile script */

#include "system/tile_script.h"

#include "object/stage2_h_own.h"   /* its own state's view: Stage2Trigger */

void stage2_kind_27(unsigned slot);     /* @routine 050E:2A4 StageTriggerObject */
void stage2_kind_28(unsigned slot);     /* @routine 092E:2FC StageTriggerObjectB */

#endif
