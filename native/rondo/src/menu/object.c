/*
 * object.c: the object routine the scene objects of the front end keep of their own: the animation list by number.
 * ClearObject, ApplyVelocity and StepObjectFrames are the object system's (object/object.h).
 */
#include <stdint.h>

#include "data/menu_tables.h"
#include "menu/menu_internal.h"
#include "object/object.h"

/*
 * @routine 00C2:6DE ObjectFrameList
 * WHAT IT DOES: Steps an object's animation along the list the scene's table names by number.
 * WAITS: no.
 */
FrameStep object_frame_list(unsigned object, unsigned list)
{
    return object_step_frames(object, menu_frame_list(list));
}
