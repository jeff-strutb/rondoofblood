/*
 * stage6_b_views.h: the own state of stage 6's walker (the kinds $2C and $2D, whose handlers are part A's), which more than one file
 * of the second half of the stage's routines reads or writes. A kind's view used by one file only is in that file.
 */
#ifndef RONDO_OBJECT_STAGE6_B_VIEWS_H
#define RONDO_OBJECT_STAGE6_B_VIEWS_H

#include "object/object.h"

#include "object/stage6_b_views_h_own.h"   /* its own state's view: Stage6Walker */

#define WALKER_PICK(o) (OBJECT_OWN(Stage6Walker, o)->pick)
#define WALKER_WAY(o) (OBJECT_OWN(Stage6Walker, o)->way)
#define WALKER_ATTACKS(o) (OBJECT_OWN(Stage6Walker, o)->attacks)

#endif
