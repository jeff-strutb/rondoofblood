/*
 * stage16_boss.h: stage 16's boss (kind $24 in slot $10, the record's ChannelByFrame18DB; run as its woken kind $A4). stage16.c's dispatch
 * calls stage16_kind_24 for it.
 * Kinds $25 (its shields, slots $11 to $13) and $2F (its orbiters, slots $11 to $14) ride it: they read its place, facing, kind and
 * hit-testing only.
 */
#ifndef RONDO_OBJECT_STAGE16_BOSS_H
#define RONDO_OBJECT_STAGE16_BOSS_H

#include "object/object.h"

#include "object/stage16_boss_h_own.h"   /* its own state's view: Stage16Boss */

void stage16_kind_24(unsigned slot);

#endif
