/*
 * stage10_g2.h: stage 10's kinds $2F, $30, $31, $32, $33, $34, $36 and $37 (the objects' overlay at sector 1019, the table at $AB77),
 * one function for each. The dispatch (stage10.c) names them; kinds $B1 and $B3 (the pieces $32 and $34 start) are the same handlers
 * through the table's wrap of a kind from $81 on.
 */
#ifndef RONDO_OBJECT_STAGE10_G2_H
#define RONDO_OBJECT_STAGE10_G2_H

#include "object/object.h"

void stage10_kind_2f(unsigned slot);    /* @routine 101C:289 CheckedJump101C289 */
void stage10_kind_30(unsigned slot);    /* @routine 101C:52B JumpByStateTable101C52B */
void stage10_kind_31(unsigned slot);    /* @routine 1020:1EA DriftingBackground1020 */
void stage10_kind_32(unsigned slot);    /* @routine 1020:190 StartSixDrifting1020 */
void stage10_kind_33(unsigned slot);    /* @routine 1020:063 StartAtOffsetByWorkG1020 */
void stage10_kind_34(unsigned slot);    /* @routine 101F:7FF RearmInPlay101F */
void stage10_kind_36(unsigned slot);    /* @routine 101C:76E CheckedJump101C76E */
void stage10_kind_37(unsigned slot);    /* @routine 101F:73E CrossFromRandomSide101F */

#endif
