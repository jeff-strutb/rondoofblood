/*
 * lob.h: the lob, which throws itself at the player on an arc, and the faller, which falls animated and becomes debris
 * (object/lob.c): stage 4's (kinds $23 and $24) and stage 8's (kinds $41 and $42) are the same code with their own tables.
 */
#ifndef RONDO_OBJECT_LOB_H
#define RONDO_OBJECT_LOB_H

#include "data/object_tables.h"
#include "object/object_own.h"

/* The faller's own state, which its spawner sets. */
typedef OBJECT_OWN_VIEW {
    uint8_t list;                       /* the pick of its list */
    uint8_t wait;                       /* frames to its end: at 0 it becomes debris */
} Faller;
OBJECT_OWN_FITS(Faller);

void object_lob(unsigned slot, ObjectTablesStage stage);
void object_faller(unsigned slot, ObjectTablesStage stage);

#endif
