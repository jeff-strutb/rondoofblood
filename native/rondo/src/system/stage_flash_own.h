/*
 * stage_flash_own.h: the own-state view of system/stage_flash.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_SYSTEM_STAGE_FLASH_OWN_H
#define RONDO_SYSTEM_STAGE_FLASH_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The flash object's own state: its frame timer and its list counter. */
typedef OBJECT_OWN_VIEW {
    uint8_t timer;
    int8_t list_counter;                /* 0 to 4 counting up, 3 down to -1 counting down (a negative one ends the flash) */
} StageFlash;
OBJECT_OWN_FITS(StageFlash);

#endif
