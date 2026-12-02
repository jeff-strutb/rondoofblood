/*
 * menu_internal.h: what the files of menu/ share with each other and with nobody else.
 */
#ifndef RONDO_MENU_INTERNAL_H
#define RONDO_MENU_INTERNAL_H

#include <stdint.h>

#include "system/wait.h"
#include "object/object.h"
#include "video/video.h"


/* ---- the scene objects (scene_objects.c, object.c) ---- */

/* @routine 00C2:6DE ObjectFrameList: StepObjectFrames along the scene's list number `list`. */
FrameStep object_frame_list(unsigned object, unsigned list);

/* @routine 00DD:000 GlyphObjectByState: one step of a glyph object (glyph_objects.c). */
void glyph_object_step(unsigned object);

/* One frame of every scene object that has a kind (StepSceneObjects, @routine 00C2:16B). */
void scene_objects_step(void);

/* The 512 colours the palette effect of kind 6 keeps (effects.c); 512 words. */
uint16_t *effect_saved_colours(void);

/* A routine of the front end that is not converted yet: names itself once on stderr and does nothing. */
void menu_unconverted(const char *what);


#endif
