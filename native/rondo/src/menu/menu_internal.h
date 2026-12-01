/*
 * menu_internal.h: what the files of menu/ share with each other and with nobody else.
 */
#ifndef RONDO_MENU_INTERNAL_H
#define RONDO_MENU_INTERNAL_H

#include <stdint.h>

#include "system/wait.h"
#include "video/video.h"


/* ---- the scene objects (scene_objects.c, object.c) ---- */

/* What stepping an object's animation list did (StepObjectFrames). */
typedef enum FrameStep { FRAME_HELD, FRAME_CHANGED, FRAME_LIST_ENDED } FrameStep;

/* @routine 0046:1ED ClearObject: empties an object slot altogether (all but its saved attribute byte). */
void object_clear(unsigned object);
/* @routine 0045:5D2 ApplyVelocity: moves an object by its velocity on both axes (16.8 position, 8.8 velocity). */
void object_apply_velocity(unsigned object);
/* @routine 0047:18A StepObjectFrames: steps the object's animation along `list`, pairs of (frames to hold, frame)
   ended by a hold of 0; an ended list starts over from nothing. */
FrameStep object_step_frames(unsigned object, const uint8_t *list);
/* @routine 00C2:6DE ObjectFrameList: StepObjectFrames along the scene's list number `list`. */
FrameStep object_frame_list(unsigned object, unsigned list);

/* @routine 00DD:000 GlyphObjectByState: one step of a glyph object (glyph_objects.c). */
void glyph_object_step(unsigned object);

/* One frame of every scene object that has a kind (StepSceneObjects, @routine 00C2:16B). */
void scene_objects_step(void);

/* `count` colours of the palette from colour `first`. */
static inline void read_palette(unsigned first, unsigned count, uint16_t *out)
{
    unsigned i;

    for (i = 0; i < count; i++)
        out[i] = palette_read((uint16_t)(first + i));
}

/* A routine of the front end that is not converted yet: names itself once on stderr and does nothing. */
void menu_unconverted(const char *what);


#endif
