/*
 * maria_objects_kind15.h: Maria's flying objects of kinds 16, 22 and 15 (her ride on the swooping attack), and what
 * maria_objects_kind15.c and maria_objects_kind19.c want from the rest of her objects.
 *
 * An object is a slot of g.objects, named by an `unsigned` index. The handlers are what her objects' run (area D1) calls
 * for the slot of each kind; each steps the object by its state.
 */
#ifndef RONDO_MARIA_OBJECTS_KIND15_H
#define RONDO_MARIA_OBJECTS_KIND15_H

#include <stdbool.h>
#include <stdint.h>

#include "player/maria_e2.h"
#include "player/maria_objects.h"
#include "player/maria_twins.h"

/* @routine 01E3:5FD MariaKind16: one frame of a kind 16 object (start, fly, wait, drift, circle). Never waits. */
void maria_kind16(unsigned slot);
/* @routine 01E3:71B MariaKind22: one frame of a kind 22 object (the piece that falls sideways). Never waits. */
void maria_kind22(unsigned slot);
/* @routine 01E3:77D MariaKind15: one frame of a kind 15 object (start, fly, swoop, ride, spawn, rain). Never waits. */
void maria_kind15(unsigned slot);

#endif
