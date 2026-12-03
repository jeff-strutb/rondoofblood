/*
 * item_views.h: the own state of the common items' objects (items.c, stage1_items.c, and the stages that start them): an item that
 * drops, bounces and waits; the score marker; a thrown item. One typed view; each name below is its field for the items' code.
 */
#ifndef RONDO_ITEM_VIEWS_H
#define RONDO_ITEM_VIEWS_H

#include <stdint.h>

#include "object/object_own.h"
#include "system/state.h"

typedef OBJECT_OWN_VIEW {
    uint8_t first;                      /* an item: the frames its wait or its flicker has left; the score marker: the value its maker
                                           gave, an index into the pickup tables; a thrown item: the number that picks its frame */
    uint8_t second;                     /* an item: the frame it shows on the beats of its flicker (its start sets it; a kind $88
                                           object keeps its animation's frame in it); the score marker: its frames left on its rise,
                                           then of its wait; a thrown item: the row of the speed table */
    uint16_t angle;                     /* a bouncing item's angle, 8.8: the whole part is the angle the cosine is taken of */
} ItemOwn;
OBJECT_OWN_FITS(ItemOwn);

#define ITEM_TIMER(o) (OBJECT_OWN(ItemOwn, o)->first)
#define ITEM_FRAME(o) (OBJECT_OWN(ItemOwn, o)->second)
#define MARKER_VALUE(o) (OBJECT_OWN(ItemOwn, o)->first)
#define MARKER_COUNT(o) (OBJECT_OWN(ItemOwn, o)->second)
#define THROWN_NUMBER(o) (OBJECT_OWN(ItemOwn, o)->first)
#define THROWN_ROW(o) (OBJECT_OWN(ItemOwn, o)->second)

static inline uint16_t item_angle(const Object *o) { return OBJECT_OWN(const ItemOwn, o)->angle; }
static inline void item_set_angle(Object *o, uint16_t angle) { OBJECT_OWN(ItemOwn, o)->angle = angle; }

#endif
