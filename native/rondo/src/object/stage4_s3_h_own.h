/*
 * stage4_s3_h_own.h: the own-state view of object/stage4_s3.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE4_S3_H_OWN_H
#define RONDO_OBJECT_STAGE4_S3_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $2E, the bat (stage4_s3_bone.c, and the swoop of stage4_s4.c): */
typedef OBJECT_OWN_VIEW { uint8_t phase; /* the random byte it entered with, then the angle whose cosine it bobs on */ } Stage4Bat;
OBJECT_OWN_FITS(Stage4Bat);

#endif
