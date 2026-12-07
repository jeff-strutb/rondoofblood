/*
 * stage4_s2_lob.c: stage 4's object that throws itself on an arc (kind $23) and the one that falls and becomes debris (kind $24):
 * the lob and the faller of object/lob.c, with stage 4's tables.
 */
#include "object/lob.h"
#include "object/stage4_s2.h"

/* Kind $23: the lob (object_lob). */
void stage4_kind_23(unsigned slot)
{
    object_lob(slot, OBJECT_TABLES_STAGE4);
}

/* Kind $24: the faller (object_faller). */
void stage4_kind_24(unsigned slot)
{
    object_faller(slot, OBJECT_TABLES_STAGE4);
}
