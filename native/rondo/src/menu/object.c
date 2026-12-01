/*
 * object.c: the scene objects' use of the object system's animation lists (the object core itself is object/object.c).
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
