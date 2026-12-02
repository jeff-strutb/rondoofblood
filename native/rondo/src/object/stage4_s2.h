/*
 * stage4_s2.h: stage 4's objects of the overlay at sectors 07DC and 07DD ($B9xx to $C7xx), the second slice: kinds $23 to
 * $2C, $30, $31 and $33. Each is the handler the stage's dispatch table (the overlay's table at $AA72) names for its kind; the
 * dispatch is in stage4.c. Written from the record's stage04_objects_b, _c, _d, _e and _i and enemies_stage04_temp.
 */
#ifndef RONDO_STAGE4_S2_H
#define RONDO_STAGE4_S2_H

#include "object/object.h"

void stage4_kind_23(unsigned slot);     /* @routine 07DC:1E6 StartLobTowardPlayer */
void stage4_kind_24(unsigned slot);     /* @routine 07DC:250 FallAnimatedThenBecomeKind9B */

#endif
