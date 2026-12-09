/*
 * item_views.h: the own state of the common items' objects (items.c, stage1_items.c, and the stages that start them): an item that
 * drops, bounces and waits; the score marker; a thrown item. One typed view; each name below is its field for the items' code.
 */
#ifndef RONDO_ITEM_VIEWS_H
#define RONDO_ITEM_VIEWS_H

#include <stdint.h>

#include "system/state.h"

#include "object/item_views_h_own.h"   /* its own state's view: ItemOwn */

#define ITEM_TIMER(o) (OBJECT_OWN(ItemOwn, o)->first)
#define ITEM_FRAME(o) (OBJECT_OWN(ItemOwn, o)->second)
#define MARKER_VALUE(o) (OBJECT_OWN(ItemOwn, o)->first)
#define MARKER_COUNT(o) (OBJECT_OWN(ItemOwn, o)->second)
#define THROWN_NUMBER(o) (OBJECT_OWN(ItemOwn, o)->first)
#define THROWN_ROW(o) (OBJECT_OWN(ItemOwn, o)->second)

static inline uint16_t item_angle(const Object *o) { return OBJECT_OWN(const ItemOwn, o)->angle; }
static inline void item_set_angle(Object *o, uint16_t angle) { OBJECT_OWN(ItemOwn, o)->angle = angle; }

#endif
