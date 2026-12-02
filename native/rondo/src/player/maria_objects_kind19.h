/*
 * maria_objects_kind19.h: Maria's objects of kinds 11 (the falling piece), 18 (what rides with her) and 19 (the nine that fly
 * to their places, wait, fall and end). The routines they want from the rest of her objects are declared in
 * maria_objects_kind15.h.
 */
#ifndef RONDO_MARIA_OBJECTS_KIND19_H
#define RONDO_MARIA_OBJECTS_KIND19_H

#include "player/maria_objects_kind15.h"

/* @routine 01E4:1B3 MariaKind11: one frame of a kind 11 object. Never waits. */
void maria_kind11(unsigned slot);
/* @routine 01E4:225 MariaKind18: one frame of a kind 18 object. Never waits. */
void maria_kind18(unsigned slot);
/* @routine 01E4:27D MariaKind19: one frame of a kind 19 object. Never waits. */
void maria_kind19(unsigned slot);

#endif
