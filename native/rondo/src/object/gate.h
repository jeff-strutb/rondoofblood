/*
 * gate.h: the stage overlay's gate (kind $19), bound by the stages whose object tables name it.
 */
#ifndef RONDO_GATE_H
#define RONDO_GATE_H

#include "object/object.h"

/* @routine 0250:1BB StageGateByState: the gate's handler of its state (show, door, wait, rise, advance, fall). */
void object_kind_19(unsigned slot);

/* ---- a joined map's (world/world.c), where he can come back to a gate ---- */
#define KIND_GATE 0x19
/* Whether it has just opened all the way; it then stays open, or shuts behind him. */
bool gate_is_open(const Object *gate);
void gate_stays_open(Object *gate);
void gate_shuts(Object *gate);
/* He comes to a shut gate from its other side: it opens for him. */
void gate_opens_for_return(Object *gate);

#endif
