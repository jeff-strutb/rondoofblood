/*
 * stage10_g3.h: stage 10's object kinds $38 to $40 (the objects' overlay at sector 1019, the table at $AB77), written from the reference
 * C (src/rondo: calls_b38.c, check_jump_b.c, calls_b11.c, calls_b23.c, checked_jump_b.c, stage0a_objects_c.c, calls_b10.c). Kind $3B is
 * stage10_kinds.c's. A kind is added here and as a case in stage10.c's dispatch.
 */
#ifndef RONDO_OBJECT_STAGE10_G3_H
#define RONDO_OBJECT_STAGE10_G3_H

#include "object/object.h"

void stage10_kind_38(unsigned slot);
void stage10_kind_39(unsigned slot);
void stage10_kind_3a(unsigned slot);
void stage10_kind_3c(unsigned slot);
void stage10_kind_3d(unsigned slot);
void stage10_kind_3e(unsigned slot);
void stage10_kind_3f(unsigned slot);
void stage10_kind_40(unsigned slot);

#endif
