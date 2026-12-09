/*
 * stage1_kinds_own.h: the own-state view of object/stage1_kinds.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE1_KINDS_OWN_H
#define RONDO_OBJECT_STAGE1_KINDS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The own state of the stage's small kinds: one byte, and kind $25's and $2A's second. */
typedef OBJECT_OWN_VIEW {
    uint8_t first;                      /* kinds $22 and $25: 1 once the list has been switched (kind $25: the slow list is running);
                                           kind $26: 1 once it has waited its one round; kind $28: the boss's mode its frame was last
                                           picked for */
    uint8_t second;                     /* kind $25: frames left of its wait (state 2); kind $2A: frames left of its flight */
} Stage1Small;
OBJECT_OWN_FITS(Stage1Small);

#endif
