/*
 * maria_kinds.h: Maria's objects of kinds 2 (a walker of the terrain), 12 (item 4's second object), 10 (the object of her
 * sequence), 17, 23 and 24 (the pieces of her item 6), as the frame's run of her objects calls them.
 *
 * Files: maria_kind2.c, maria_kind10.c (with kind 12), maria_kind23.c (with kinds 17 and 24). Each handler steps one object, the
 * slot of g.objects it is given, by that object's state. Slot 0 is Maria herself. None waits.
 */
#ifndef RONDO_MARIA_KINDS_H
#define RONDO_MARIA_KINDS_H

#include <stdbool.h>
#include <stdint.h>

#include "system/state.h"
#include "player/maria_d4.h"
#include "player/maria_e2.h"
#include "player/maria_objects.h"
#include "player/maria_twins.h"

/* ---- exported: the handlers (the run of her objects picks them by the kind byte) ---- */
/* @routine 01E2:14B MariaKind2: one frame of a kind 2 object. */
void maria_kind2(unsigned slot);
/* @routine 01E2:5B0 MariaItem4Extra: one frame of a kind 12 object. */
void maria_item4_extra(unsigned slot);
/* @routine 01E2:671 MariaSequenceObject: one frame of a kind 10 object. */
void maria_sequence_object(unsigned slot);
/* @routine 01E4:3DD MariaKind17: one frame of a kind 17 object. */
void maria_kind17(unsigned slot);
/* @routine 01E4:464 MariaKind23: one frame of a kind 23 object. */
void maria_kind23(unsigned slot);
/* @routine 01E4:513 MariaKind24: one frame of a kind 24 object. */
void maria_kind24(unsigned slot);

/* Maria's object is slot 0 of g.objects. */
static inline Object *maria_kind_player(void)
{
    return &g.objects[0];
}

#endif
