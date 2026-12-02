/*
 * stage4.h: stage 4's object kinds, one function for each handler its table (the objects' overlay at sector 07D9, the table at
 * $AA72) names. The files stage4_*.c hold them; stage4.c is the dispatch. A kind is added here and as a case in stage4.c.
 */
#ifndef RONDO_OBJECT_STAGE4_H
#define RONDO_OBJECT_STAGE4_H

#include "object/object.h"

/* wanted: the core's ExpandStageListsE (the stage 4 copy of ExpandStageLists, 07CF:277): the stage's lists expanded for the part
   stage_field_82 names; weak stand-in in object/wanted.c until the core makes it public. */
void expand_stage_lists_e(void);

#endif
