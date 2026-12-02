/*
 * gate.h: the stage overlay's gate (kind $19), in stage 1's and stage 2's overlays alike (the code lies at $99BB in both).
 */
#ifndef RONDO_GATE_H
#define RONDO_GATE_H

/* @routine 0250:1BB StageGateByState: the gate's handler of its state (show, door, wait, rise, advance, fall). */
void object_kind_19(unsigned slot);

#endif
