/*
 * stage5.h: zStage 5's object kinds (the zStage 5 overlay, the objects' overlay at sector 0939, its table at $AB3A),
 * one function for each handler the table names that the stage owns. The files stage5_*.c hold them; stage5.c is the
 * dispatch. A kind is added here and as a case in stage5.c.
 */
#ifndef RONDO_OBJECT_STAGE5_H
#define RONDO_OBJECT_STAGE5_H

#include "object/object.h"

/* ---- stage5_extra.c ---- */
void stage5_kind_27(unsigned slot);     /* @routine 093C:3FF */
void stage5_kind_2d(unsigned slot);     /* @routine 093D:6A4 */

/* ---- stage5_e.c: the drops, doors, lift platform, fish and summoner ---- */
void stage5_kind_30(unsigned slot);     /* @routine 0940:1AC ByState0940D9AC (the lift platform) */
void stage5_kind_3d(unsigned slot);     /* @routine 0940:0CB SplashOfDrop0940 */
void stage5_kind_3e(unsigned slot);     /* @routine 0940:129 TrailOfDrop0940 */
void stage5_kind_3f(unsigned slot);     /* @routine 0940:08B DripEmitter0940 */
void stage5_kind_45(unsigned slot);     /* @routine 0940:4C6 SpawnAtScreensEnds0940 */
void stage5_kind_46(unsigned slot);     /* @routine 0940:4FD FishLeapOut0940 */
void stage5_kind_48(unsigned slot);     /* @routine 0940:1A4 ReadyDoorThenTrigger0940 */
void stage5_kind_49(unsigned slot);     /* @routine 0940:19C ReadyDoorThenExit0940 */
/* @routine 0940:01C BySubstate0940D81C: the summoner's substates (run by a kind of another file of the stage). */
void stage5_by_substate_summon(unsigned slot);
/* @routine 0940:29A FloatToLine0940: moves down the Y speed; at or past `line` stops there, else eases it upward. */
void stage5_float_to_line(uint8_t line, unsigned slot);

/* @routine 093B:0CF ExitWhenDoorHit093A (stage5_a.c): the exit door: state 0 loads, then a hit takes the player out. */
void stage5_exit_when_door_hit(unsigned slot);
/* @routine 025A:10B StartDebrisBurst (n-object, object/debris_burst): the burst of debris at the object in `slot`. */

#endif
