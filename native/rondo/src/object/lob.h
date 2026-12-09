/*
 * lob.h: the lob, which throws itself at the player on an arc, and the faller, which falls animated and becomes debris
 * (object/lob.c): stage 4's (kinds $23 and $24) and stage 8's (kinds $41 and $42) are the same code with their own tables.
 */
#ifndef RONDO_OBJECT_LOB_H
#define RONDO_OBJECT_LOB_H

#include "data/object_tables.h"
#include "system/state.h"

#include "object/lob_h_own.h"   /* its own state's view: Faller */

void object_lob(unsigned slot, ObjectTablesStage stage);
void object_faller(unsigned slot, ObjectTablesStage stage);

#endif
