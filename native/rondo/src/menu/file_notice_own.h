/*
 * file_notice_own.h: the own-state view of menu/file_notice.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_MENU_FILE_NOTICE_OWN_H
#define RONDO_MENU_FILE_NOTICE_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t count;
    uint8_t frames_left;
} NoticeFade;
OBJECT_OWN_FITS(NoticeFade);

#endif
