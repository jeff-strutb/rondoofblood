/*
 * object.c: emptying slots, moving objects, copying places, finding free slots and starting an object from its record.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/object_tables.h"
#include "math/math.h"
#include "object/object.h"

/*
 * @routine 0046:1ED ClearObject
 * @routine 0046:1E7 ClearObjectInY
 * WHAT IT DOES: Empties an object slot altogether: the original zeroes the identity and position fields and then every
 * other column, up to and including the saved attribute byte.
 * WAITS: no.
 */
void object_clear(unsigned slot)
{
    g.objects[slot] = (Object){ 0 };
}

/*
 * @routine 0046:20B ClearObjectExceptPlace
 * WHAT IT DOES: Empties a slot but leaves where it is: kind, state, sprite set, frame and the six position bytes stay.
 * The facing, the attribute and the sub-state, and every column from the X velocity up to the saved attribute, are zeroed.
 * WAITS: no.
 */
void object_clear_except_place(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object kept = { .kind = o->kind, .state = o->state, .sprite_set = o->sprite_set, .frame = o->frame,
                    .x = o->x, .y = o->y };

    *o = kept;
}

/*
 * @routine 0046:28D ClearEnemySlots
 * WHAT IT DOES: Empties every object slot from $10 to $53; the player's and what travels with it stay.
 * WAITS: no.
 */
void object_clear_enemies(void)
{
    for (unsigned slot = OBJECT_FIRST_ENEMY; slot < OBJECT_END_ENEMY; slot++)
        object_clear(slot);
}

/*
 * @routine 0045:61B ApplyVelocityX
 * WHAT IT DOES: Moves an object along X by its X velocity.
 * WAITS: no.
 */
void object_apply_velocity_x(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->x = (o->x + (uint32_t)(int32_t)o->vx) & OBJ_POS_MASK;     /* the speed sign extended to the position's 24 bits */
}

/*
 * @routine 0045:5F6 ApplyVelocityY
 * WHAT IT DOES: Moves an object along Y by its Y velocity.
 * WAITS: no.
 */
void object_apply_velocity_y(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->y = (o->y + (uint32_t)(int32_t)o->vy) & OBJ_POS_MASK;
}

/*
 * @routine 0045:5D2 ApplyVelocity
 * WHAT IT DOES: Moves an object by its velocity on both axes.
 * WAITS: no.
 */
void object_apply_velocity(unsigned slot)
{
    object_apply_velocity_x(slot);
    object_apply_velocity_y(slot);
}

/*
 * @routine 0046:32D NegateVelocityX
 * WHAT IT DOES: Reverses an object's X velocity: the word's two's complement.
 * WAITS: no.
 */
void object_negate_velocity_x(unsigned slot)
{
    g.objects[slot].vx = (int16_t)(0u - (uint16_t)g.objects[slot].vx);
}

/*
 * @routine 0046:343 NegateVelocityY
 * WHAT IT DOES: Reverses an object's Y velocity.
 * WAITS: no.
 */
void object_negate_velocity_y(unsigned slot)
{
    g.objects[slot].vy = (int16_t)(0u - (uint16_t)g.objects[slot].vy);
}

/*
 * @routine 0047:15F CopyObjectPlace
 * @routine 0047:184 CopyObjectPlaceBack
 * WHAT IT DOES: Puts one object where another is: the six position bytes. (The second routine is the first with the two
 * slots the other way round.)
 * WAITS: no.
 */
void object_copy_place(unsigned from, unsigned to)
{
    const Object *a = &g.objects[from];
    Object *b = &g.objects[to];

    b->x = a->x;
    b->y = a->y;
}

/*
 * @routine 0047:15C StartObjectAtPlace
 * WHAT IT DOES: Starts a new object of a kind where another is: stores the kind, then copies the place.
 * WAITS: no.
 */
void object_start_at_place(uint8_t kind, unsigned from, unsigned to)
{
    g.objects[to].kind = kind;
    object_copy_place(from, to);
}

/*
 * @routine 0047:18A StepObjectFrames
 * WHAT IT DOES: Steps an object's animation list one frame. A list is pairs of frames to hold (0 ends it) and a
 * graphic; the list starts over from nothing after its end. Holds while the timer runs; at zero it reads the pair the
 * object's step names, sets the timer one short for the frame just used, and takes the graphic.
 * WAITS: no.
 */
FrameStep object_step_frames(unsigned slot, const uint8_t *list)
{
    Object *o = &g.objects[slot];
    unsigned at;

    if (o->anim_timer != 0) {
        o->anim_timer--;
        return FRAME_HELD;
    }
    at = (unsigned)(uint8_t)(o->anim_step << 1);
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
 * @routine 0047:18A StepObjectFrames
 * The same step over a list as the tables hold it (data/frame_list.h): the pair the object's step names, the step counted in a
 * byte as the original's (step << 1) was, so a step past 127 comes round to the list's start as it did.
 */
FrameStep object_play_list(unsigned slot, FrameList list)
{
    Object *o = &g.objects[slot];
    const FrameHold *at;

    if (o->anim_timer != 0) {
        o->anim_timer--;
        return FRAME_HELD;
    }
    /* A step carried over from a longer list reads on past the list's end mark, as the original's did: a list in the stage's banks
       holds the 128 pairs it read from its start (tools/tablegen tg_frame_list); a list from an overlay image holds pairs to its
       mark, and its objects never carry a step over. */
    at = &list[o->anim_step & 0x7Fu];
    if (at->hold == 0) {
        o->anim_step = 0;
        o->anim_timer = 0;
        return FRAME_LIST_ENDED;
    }
    o->anim_timer = at->hold;
    o->frame = at->frame;
    o->anim_step++;
    o->anim_timer--;
    return FRAME_CHANGED;
}

/*
 * @routine 0047:3C8 FindFreeSlotFrom30
 * @routine 0047:3DB FindFreeSlotFrom20
 * @routine 0047:3DF FindFreeSlotFrom50
 * WHAT IT DOES: Finds the first empty slot (no kind) in a range and empties it fully. The original has one routine for
 * each of the ranges $30-$3F, $20-$3F and $50-$53.
 * WAITS: no.
 */
int object_find_free(unsigned first, unsigned end)
{
    for (unsigned slot = first; slot < end; slot++) {
        if (g.objects[slot].kind == 0) {
            object_clear(slot);
            return (int)slot;
        }
    }
    return -1;
}

/*
 * @routine 0047:0E6 LoadObjectRecord
 * WHAT IT DOES: Starts an object from the stage's record for its kind: the record's twelve bytes go into the object's
 * fields (the fourth byte packs two fields, a nibble each), the hitbox's offsets are zeroed, and the object moves on one
 * state.
 * WAITS: no.
 */
bool object_load_record(unsigned slot)
{
    Object *o = &g.objects[slot];
    ObjectRecord r = object_record(o->kind);

    o->touch_hit = r.byte_0;
    o->touch_value = r.byte_1;
    o->health = r.health;
    o->hitbox_on = r.hitbox_on;
    o->damage_row = r.nibble;
    o->hitbox_half_w = r.hitbox_half_w;
    o->hitbox_half_h = r.hitbox_half_h;
    o->sprite_set = r.sprite_set;
    o->frame = r.frame;
    o->loop_flags = r.loop_flags;
    o->pace = r.pace;
    o->hit_status = r.hit_status;
    o->hit_reaction = r.hit_reaction;
    o->hitbox_dx = 0;
    o->hitbox_dy = 0;
    o->state++;
    return r.flag;
}

/*
 * @routine 025B:148 (and every object of the overlays that begins "In state 0 loads the record")
 * WHAT IT DOES: When the object has no state yet, loads its record (object_load_record, which moves it to state 1) and
 * says so: true when it did.
 * WAITS: no.
 */
bool object_load_if_new(unsigned slot)
{
    if (g.objects[slot].state != 0)
        return false;
    object_load_record(slot);
    return true;
}

/*
 * @routine 09EB:559 LoadRecordThenRecordEvent
 * WHAT IT DOES: Loads the object's record (object_load_record), then marks its event when it is one the save remembers
 * (record_object_event). Returns the record's flag.
 * WAITS: no.
 */
bool object_load_then_record_event(unsigned slot)
{
    bool flag = object_load_record(slot);

    record_object_event(slot);
    return flag;
}

/*
 * @routine 0720:4ED LoadRecordThenFrameByKind
 * @routine 12D0:4ED LoadFrameByArg12D0
 * WHAT IT DOES: Loads the object's record, then gives it frame 0 or 1 of a two byte table by bit 0 of its start argument.
 * WAITS: no.
 */
bool object_load_then_frame_by_kind(unsigned slot)
{
    bool flag = object_load_record(slot);

    g.objects[slot].frame = loaded_frame_by_kind(g.objects[slot].start_arg & 1u);
    return flag;
}

/*
 * @routine 024D:23B EmptyHandler823B
 * @routine 0720:4FC EmptyHandler9CFC
 * WHAT IT DOES: Nothing: the handler an overlay's table names where an object has nothing to do.
 * WAITS: no.
 */
void object_handler_nothing(void)
{
}

/*
 * @routine 050D:66A StepStageTable9C20
 * WHAT IT DOES: Steps the stage's first counter (g.section_index) and gives its second (g.section_entry) the byte of the
 * stage's table the first now indexes.
 * WAITS: no.
 */
void stage_step_counters(void)
{
    g.section_index++;
    g.section_entry = stage_step_table_byte(g.section_index);
}

/*
 * @routine 0047:3F6 ApplyGravityUnlimited
 * WHAT IT DOES: Adds $38/256 pixel a frame to an object's Y speed, whatever it is (the 8.8 add carries into the high byte).
 * WAITS: no.
 */
void object_apply_gravity_unlimited(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->vy = (int16_t)((uint16_t)o->vy + 0x38u);
}

/*
 * @routine 0047:3ED ApplyGravity
 * WHAT IT DOES: Pulls an object down: adds $38/256 pixel a frame to its Y speed, until the speed reaches 7 pixels a frame (rising
 * speeds always gain; falling speeds of 7 or more do not).
 * WAITS: no.
 */
void object_apply_gravity(unsigned slot)
{
    int16_t speed = g.objects[slot].vy;

    if (speed >= 7 * 0x100)
        return;
    object_apply_gravity_unlimited(slot);
}

/*
 * @routine 0045:640 SetVelocityFromAngle (math/math.h velocity_from_angle)
 * WHAT IT DOES: Sets the object's velocity along an angle at a speed (8.8).
 * WAITS: no.
 */
void object_set_velocity_from_angle(Object *o, uint8_t angle, uint16_t speed)
{
    AngleVelocity v = velocity_from_angle(angle, speed);

    o->vx = (int16_t)v.x;
    o->vy = (int16_t)v.y;
}
