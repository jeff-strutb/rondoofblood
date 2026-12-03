/*
 * stage4_s2.h: stage 4's objects of the overlay at sectors 07DC and 07DD ($B9xx to $C7xx), the second slice: kinds $23 to
 * $2C, $30, $31 and $33. Each is the handler the stage's dispatch table (the overlay's table at $AA72) names for its kind; the
 * dispatch is in stage4.c. Written from the record's stage04_objects_b, _c, _d, _e and _i and enemies_stage04_temp.
 */
#ifndef RONDO_STAGE4_S2_H
#define RONDO_STAGE4_S2_H

#include "object/object.h"
#include "object/stage4.h"

/* Kind $26, the shot the thrower (kind $25, stage4_s2_b.c) starts and the shot's own code (stage4_s2_c.c) runs; and kinds $2A and
   $2B, the boss's parts (stage4_s2_c.c), and the swing kind $2B's state 2 runs (stage4_s2_d.c): their own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* the parts: the angle of their circle or swing (kind $2B: $80 once the water has flickered) */
    uint8_t second;                     /* the shot: which it is, 0 to 2 (the thrower's substate less one): picks its speeds; 2 hops;
                                           the parts: frames they wait or flicker the water, counted down */
} Stage4Part;
OBJECT_OWN_FITS(Stage4Part);
#define SHOT_NUMBER(o) (OBJECT_OWN(Stage4Part, o)->second)
#define PART_ANGLE(o) (OBJECT_OWN(Stage4Part, o)->angle)
#define PART_WAIT(o) (OBJECT_OWN(Stage4Part, o)->second)

void stage4_kind_23(unsigned slot);     /* @routine 07DC:1E6 StartLobTowardPlayer */
void stage4_kind_24(unsigned slot);     /* @routine 07DC:250 FallAnimatedThenBecomeKind9B */

void stage4_kind_25(unsigned slot);     /* @routine 07DC:291 ThrowFromHandAndMove07DB */
void stage4_kind_26(unsigned slot);     /* @routine 07DC:65E ByState07DABE5E */
void stage4_kind_27(unsigned slot);     /* @routine 07DC:78E ByState07DABF8E */
void stage4_kind_2a(unsigned slot);     /* @routine 07DD:014 HitsThenByState07DC014 */
void stage4_kind_2b(unsigned slot);     /* @routine 07DD:186 CheckHeadThenByState07DD */

void stage4_kind_28(unsigned slot);     /* @routine 07DD:40D SpawnWhenSlotsFree07DD */
void stage4_kind_29(unsigned slot);     /* @routine 07DD:45D ByState07DAC45D */
void stage4_kind_2c(unsigned slot);
void stage4_kind_30(unsigned slot);     /* @routine 07DD:586 EmitAfterWait07DD */
void stage4_kind_31(unsigned slot);     /* @routine 07DD:5EB StepThenByState07DDC5EB */
void stage4_kind_33(unsigned slot);     /* @routine 07DD:6E1 HitThenByState07DDC6E1 */     /* @routine 07DD:2AB CountHitsThenByState07DD */
/* @routine 07DD:25F SwingAroundNextAndSound07DD: state 2 of kind $2B. */
void stage4_swing_around_next_and_sound(unsigned slot);

/* @routine 07DA:235 BounceOffWallsHigh07DA (stage 4 slice 1's): moves sideways and turns back at a wall; true when it turned. `flip_mask` is the
   sprite flip mask the caller leaves for it (6). */
bool stage4_bounce_off_walls_high(unsigned slot, uint8_t flip_mask);

#endif
