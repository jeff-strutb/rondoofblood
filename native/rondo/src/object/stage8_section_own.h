/*
 * stage8_section_own.h: the own-state view of object/stage8_section.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE8_SECTION_OWN_H
#define RONDO_OBJECT_STAGE8_SECTION_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $57's own state: the frames to its next leaper. */
typedef OBJECT_OWN_VIEW { uint8_t wait; } Stage8Sender;
OBJECT_OWN_FITS(Stage8Sender);

#endif
