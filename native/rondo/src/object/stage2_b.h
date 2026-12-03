/*
 * stage2_b.h: stage 2's objects of the overlay at sector $519, slice B: the kinds whose code the record keeps in
 * src/rondo/object/stage02_objects_d.c (and the last routines of _c.c), the rafts, the water, the door and the pieces.
 * Each is the handler the stage's dispatch table (the overlay's table at $AB3A) names for its kind; the dispatch is in stage2.c.
 */
#ifndef RONDO_STAGE2_B_H
#define RONDO_STAGE2_B_H

#include "object/object.h"

/* ---- the kinds' own state, shared by the files of the slice ---- */
/* Kind $4F, the rubble (the big walker starts two): frames it has left, counted down; the walker gives each its count. */
typedef OBJECT_OWN_VIEW { uint8_t count; } Rubble;
OBJECT_OWN_FITS(Rubble);
#define RUBBLE_COUNT(o) (OBJECT_OWN(Rubble, o)->count)

void stage2_kind_20(unsigned slot);     /* @routine 051D:40D LoadPictureByStartArg051B */
void stage2_kind_29(unsigned slot);     /* @routine 051D:5C8 LoadAndRecordFlipped051B */
void stage2_kind_2a(unsigned slot);     /* @routine 051D:624 StartScriptWhenOtherAdvances051B */
void stage2_kind_2b(unsigned slot);     /* @routine 051D:66E RaftOnWater051B */
void stage2_kind_34(unsigned slot);     /* @routine 051D:4C6 FlickerColoursThenDrawWater051B */
void stage2_kind_3e(unsigned slot);     /* @routine 051D:5D3 CloseScrollOnce051B */
void stage2_kind_3f(unsigned slot);     /* @routine 051D:484 StepListByStartArg051B */
void stage2_kind_40(unsigned slot);     /* @routine 051D:44D EndAfterScripts051B */
void stage2_kind_41(unsigned slot);     /* @routine 051D:600 MarkOtherWhenFlag051B */
void stage2_kind_44(unsigned slot);     /* @routine 051D:421 FadeOutWhenDoorHit051B */
void stage2_kind_4c(unsigned slot);     /* @routine 051D:7F6 DebrisFall051B */
void stage2_kind_4f(unsigned slot);     /* @routine 051D:302 FallingRubble051B */
void stage2_kind_50(unsigned slot);     /* @routine 051D:3C2 RisingPuff051B */

#endif
