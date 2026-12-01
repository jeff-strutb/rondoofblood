/*
 * object.c: the object routines the scene objects of the front end use. They belong to the object system (stage 6's);
 * until its owner converts them they are kept here, small and typed, as BOOT.md section 5 asks.
 */
#include <stdint.h>

#include "data/menu_tables.h"
#include "menu/menu_internal.h"
#include "system/state.h"

/*
 * @routine 0046:1ED ClearObject
 * @routine 0046:1E7 ClearObjectInY
 * WHAT IT DOES: Empties an object slot altogether: every field but the saved attribute byte.
 * WAITS: no.
 */
void object_clear(unsigned object)
{
    Object *o = &g.objects[object];
    uint8_t saved = o->saved_attr;

    *o = (Object){ 0 };
    o->saved_attr = saved;
}

/* One axis: the 16.8 position moved by the 8.8 velocity (sign extended to the position's three bytes). */
static void apply_axis(uint8_t *high, uint8_t *low, uint8_t *frac, uint8_t velocity_hi, uint8_t velocity_lo)
{
    uint32_t position = (uint32_t)*frac | (uint32_t)*low << 8 | (uint32_t)*high << 16;
    uint32_t velocity = (uint32_t)(int32_t)(int16_t)(velocity_lo | velocity_hi << 8) & 0xFFFFFF;

    position = (position + velocity) & 0xFFFFFF;
    *frac = (uint8_t)position;
    *low = (uint8_t)(position >> 8);
    *high = (uint8_t)(position >> 16);
}

/*
 * @routine 0045:5D2 ApplyVelocity
 * @routine 0045:61B ApplyVelocityX
 * @routine 0045:5F6 ApplyVelocityY
 * WHAT IT DOES: Moves an object by its velocity on both axes.
 * WAITS: no.
 */
void object_apply_velocity(unsigned object)
{
    Object *o = &g.objects[object];

    apply_axis(&o->x_hi, &o->x_lo, &o->x_frac, o->vx_hi, o->vx_lo);
    apply_axis(&o->y_hi, &o->y_lo, &o->y_frac, o->vy_hi, o->vy_lo);
}

/*
 * @routine 0047:18A StepObjectFrames
 * WHAT IT DOES: Steps an object's animation list one frame. A list is pairs of frames to hold (0 ends it) and a
 * frame; the list starts over from nothing after its end. Says whether the frame changed, and whether the list ended.
 * WAITS: no.
 */
FrameStep object_step_frames(unsigned object, const uint8_t *list)
{
    Object *o = &g.objects[object];
    unsigned at;

    if (o->anim_timer != 0) {
        o->anim_timer--;
        return FRAME_HELD;
    }
    at = 2u * o->anim_step;
    if (list[at] == 0) {
        o->anim_step = 0;
        o->anim_timer = 0;
        return FRAME_LIST_ENDED;
    }
    o->anim_timer = list[at];
    o->frame = list[at + 1];
    o->anim_step++;
    o->anim_timer--;
    return FRAME_CHANGED;
}

/*
 * @routine 00C2:6DE ObjectFrameList
 * WHAT IT DOES: Steps an object's animation along the list the scene's table names by number.
 * WAITS: no.
 */
FrameStep object_frame_list(unsigned object, unsigned list)
{
    return object_step_frames(object, menu_frame_list(list));
}
