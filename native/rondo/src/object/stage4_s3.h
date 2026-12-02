/*
 * stage4_s3.h: stage 4's objects of the overlay at sector 07DE, the third slice: kinds $2D (the ghost and the ghoul it falls into),
 * $2E (the bat, the first and last of its states), $2F (the bone the ghoul throws), $34 (the segment chain's head), $35 (a segment) and
 * $37 (the emitter). Each is the handler the stage's dispatch table (the overlay's table at $AA72) names for its kind; the dispatch
 * is in stage4.c.
 */
#ifndef RONDO_STAGE4_S3_H
#define RONDO_STAGE4_S3_H

#include "object/object.h"

void stage4_kind_2d(unsigned slot);     /* @routine 07DE:2C4 AscendHitThenByState07DE */
void stage4_kind_2e(unsigned slot);     /* @routine 07DE:796 DieCheckThenByState07DE */
void stage4_kind_2f(unsigned slot);     /* @routine 07DE:758 DroppedBoneRise07DE */
void stage4_kind_34(unsigned slot);     /* @routine 07DE:231 ByState07DECA31 */
void stage4_kind_35(unsigned slot);     /* @routine 07DE:134 ByState07DEC934 */
void stage4_kind_37(unsigned slot);     /* @routine 07DE:267 EmitFourThenWait07DE */

/* @routine 07DE:70E SinkPaleAndClear07DE: palette $8B, moves down and clears the object when its list ends (kind $2D state 9 and kind $2E state 3). */
void stage4_sink_pale_and_clear(unsigned slot);

/* ---- wanted: owned by slice 4 of stage 4 (the record's src/rondo/object/stage04_objects_h.c); a stand-in in
   stage4_s3_wanted.c names itself once on stderr until the owner implements it there and deletes the stand-in ---- */
/* @routine 07DF:029 BatSwoop07DF: state 1 of kind $2E. */
void stage4_bat_swoop(unsigned slot);
/* @routine 07DF:0B8 FallBurstAtLine07DF: state 2 of kind $2E. */
void stage4_fall_burst_at_line(unsigned slot);
/* @routine 025A:10B StartDebrisBurst (n-object, object/debris_burst): the burst of debris at the object in `slot`. */
void start_debris_burst(unsigned slot, unsigned timer);

#endif
