/*
 * stage5_c.h: zStage 5's kinds $2F (the burst of a flame), $36 (a flame that flies) and $38 (the two-part boss's head), and the
 * handlers of states 0 to 9 of kind $2E (the pale enemy; the kind itself is in object/stage5_b2.c, which declares them in
 * object/stage5_b2.h). The record's src/rondo/object/stage05_objects_c.c, the routines tagged 093E from the load of the pale
 * enemy and the tags 093F:007 and 093F:032 (runs C8EB to D082). The integrator adds the kinds to object/stage5.h and the
 * dispatch in object/stage5.c.
 */
#ifndef RONDO_OBJECT_STAGE5_C_H
#define RONDO_OBJECT_STAGE5_C_H

#include "object/object.h"
#include "object/stage5_d.h"

void stage5_kind_2f(unsigned slot);     /* @routine 093E:690 FlameBurst093E */
void stage5_kind_36(unsigned slot);     /* @routine 093E:6ED LaunchFlame093E (states 0 and on: 093E:728 FlyFlame093E) */
void stage5_kind_38(unsigned slot);     /* @routine 093E:799 HeadChecksThenBody093E */

/* ---- wanted ---- */
/* @routine 093E:643 SparkOfRow093E (stage05_objects_a.c): sound and a kind $9C spark with the X speed of the row (0 to 7). */
void stage5_spark_of_row(unsigned slot, unsigned row);

#endif
