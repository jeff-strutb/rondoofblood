/*
 * stage1_kinds.c: stage 1's objects of the overlay at sector 025B (the record's src/rondo/object/enemies_l8_st12.c, the
 * routines the stage's object stream names for its kinds $21 to $26). The slot $10 they watch is one of the stage's own
 * objects (its state says how far the stage's opening has gone and its work_e is a fall they follow); the record does not
 * name it, and neither do these.
 */
#include "audio/audio.h"
#include "data/object_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "system/channels.h"

#define WATCHED_SLOT 0x10u              /* the stage object these kinds follow (the record's slot $10) */
#define WATCHED_STATE_STARTED 4u        /* its state from which the lists change */

/*
 * @routine 025B:148 LoadRecordPlaceByKind
 * WHAT IT DOES: In state 0 loads the record, sets sprite set 6 and the frame from a table by start_arg; when the object's
 * scroll-band byte is 0 it is placed at X $0120 with a Y from a second table, and that byte takes the low nibble 6.
 * WAITS: no.
 */
void object_kind_21(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t frame, y_low;

    if (!object_load_if_new(slot))
        return;
    o->sprite_set = 6;
    kind21_place(o->start_arg, &frame, &y_low);
    o->frame = frame;
    if (o->scroll_band != 0)
        return;
    o->x_lo = 0x20;
    o->x_hi = 0x01;
    o->y_lo = y_low;
    o->scroll_band = (uint8_t)((o->scroll_band & 0xF0) | 0x06);
}

/*
 * @routine 025B:1BC LoadRecordThenStepListByKind
 * WHAT IT DOES: In state 0 loads the record and moves the object one left (X high less one); then steps an animation list
 * picked by start_arg (two entries each): the first of its two while its work_d is counting; when work_d is 0 the second
 * pair while the watched object's state is under 4, else from the start with work_d counting.
 * WAITS: no.
 */
void object_kind_22(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned entry = o->start_arg;

    if (object_load_if_new(slot))
        o->x_hi--;
    if (o->work_d == 0) {
        if (g.objects[WATCHED_SLOT].state >= WATCHED_STATE_STARTED) {
            o->anim_step = 0;
            o->anim_timer = 0;
            o->work_d++;
        } else {
            entry += 2;
        }
    }
    (void)object_step_frames(slot, kind22_list(entry));
}

/*
 * @routine 025B:229 LoadRecordSinkThenStepListByKind
 * WHAT IT DOES: In state 0 loads the record and moves the object one left; then adds the watched object's work_e to its Y
 * low byte and steps the animation list picked by start_arg.
 * WAITS: no.
 */
void object_kind_23(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_load_if_new(slot))
        o->x_hi--;
    o->y_lo = (uint8_t)(o->y_lo + g.objects[WATCHED_SLOT].work_e);
    (void)object_step_frames(slot, kind23_list(o->start_arg));
}

/*
 * @routine 025B:1A1 LoadRecordThenSinkByF3520
 * WHAT IT DOES: In state 0 loads the record, sets the frame 6 and moves the object one left; then adds the watched object's
 * work_e to its Y low byte.
 * WAITS: no.
 */
void object_kind_24(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_load_if_new(slot)) {
        o->frame = 6;
        o->x_hi--;
    }
    o->y_lo = (uint8_t)(o->y_lo + g.objects[WATCHED_SLOT].work_e);
}

/*
 * @routine 025B:266 StateMachineWithSoundAndList
 * WHAT IT DOES: An object of several phases. State 0 loads the record. State 1 waits on the watched object's state (3 or
 * 6): it steps the animation list (the fast one, or the slow one while work_d counts), plays sound $72 when the scroll's
 * second X low byte is clear and the watched state is 3, and at state 6 goes on. State 2 counts work_e down and goes on.
 * Later states fall, and once off screen to the left start list channel 5 with list $82 and clear the object.
 * WAITS: no.
 */
void object_kind_25(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned watched;

    if (object_load_if_new(slot)) {
        o->x_hi--;
        return;
    }
    if (o->state == 1) {
        bool slow, sound = false;

        watched = g.objects[WATCHED_SLOT].state;
        if (watched == 6) {
            o->frame = 0x1C;
            o->state++;
            o->work_e = 0x0A;
            return;
        }
        if (watched == 3 && o->work_d == 0 && (g.scroll_x_lo[1] & 0x7F) == 0)
            sound = true;
        slow = o->work_d != 0 || sound;
        if (!slow) {
            (void)object_step_frames(slot, kind25_list(false));
            return;
        }
        if (sound) {
            sound_play(0x72);
            o->anim_step = 0;
            o->anim_timer = 0;
            o->work_d++;
        }
        if (object_step_frames(slot, kind25_list(true)) == FRAME_LIST_ENDED)
            o->work_d = 0;
        return;
    }
    if (o->state == 2) {
        o->work_e--;
        if (o->work_e == 0) {
            o->scroll_band = (uint8_t)((o->scroll_band & 0xF0) | 0x05);
            o->state++;
        }
        return;
    }
    o->y_lo++;
    if ((o->x_lo & 0x80) != 0 || (o->x_hi & 0x80) == 0)
        return;
    list_channel_start(5, 2, 0x82);
    object_clear(slot);
}

/*
 * @routine 025B:308 DriftRecordThenMoveWithJitter
 * WHAT IT DOES: In state 0 loads the record and sets the speed X -$18 (high byte $E8), Y $0C (high byte). When the watched
 * object's state is 4 or more and start_arg is 0 it waits one round, shows frame $1D, then moves by its speed, nudging X
 * and Y back by random amounts of up to 15 when they are off the edge.
 * WAITS: no.
 */
void object_kind_26(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_load_if_new(slot)) {
        o->vx_hi = 0xE8;
        o->vy_hi = 0x0C;
        return;
    }
    if (g.objects[WATCHED_SLOT].state < WATCHED_STATE_STARTED || o->start_arg != 0)
        return;
    if (o->work_d == 0) {
        o->work_d++;
        o->frame = 0x1D;
        return;
    }
    object_apply_velocity(slot);
    if ((o->x_lo & 0x80) != 0 && (o->x_hi & 0x80) != 0) {
        o->x_hi++;
        o->x_lo = (uint8_t)(o->x_lo + (next_random(g.random) & 0x0F));
    }
    if ((o->y_lo & 0x80) != 0 || o->y_hi == 0)
        return;
    o->y_hi--;
    o->y_lo = (uint8_t)(o->y_lo - (next_random(g.random) & 0x0F));
}

/*
 * @routine 025A:6BA LoadRecordOrCapPlayerX
 * WHAT IT DOES: In state 0 loads the object's record; later it keeps the player's X low byte below $C0 (the player's slot 0
 * is set back to $BF when it reaches $C0).
 * WAITS: no.
 */
void object_kind_2c(unsigned slot)
{
    if (g.objects[slot].state == 0) {
        object_load_record(slot);
        return;
    }
    if (g.objects[0].x_lo >= 0xC0)
        g.objects[0].x_lo = 0xBF;
}

/*
 * @routine 025C:5F8 FollowObject19ThenStepListByMode
 * WHAT IT DOES: In state 0 loads the record. Later it takes the place of slot $19 (the boss), restarts its animation when slot $19's
 * work_i (its mode) changed, and shows a frame by that mode: from the overlay's table when the entry is below $80, otherwise by
 * stepping the list the entry names (its low nibble).
 * WAITS: no.
 */
void object_kind_28(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t mode, entry;

    if (o->state == 0) {
        object_load_record(slot);
        return;
    }
    object_copy_place(0x19, slot);
    mode = g.objects[0x19].work_i;
    if (mode != o->work_d) {
        o->anim_step = 0;
        o->anim_timer = 0;
    }
    o->work_d = mode;
    entry = kind28_entry(mode);
    if ((entry & 0x80) == 0) {
        o->frame = entry;
        return;
    }
    (void)object_step_frames(slot, kind28_list(entry & 0x0F));
}

/*
 * @routine 025D:040 LoadRecordFlashByNumberThenMoveOrClear
 * WHAT IT DOES: In state 0 loads the record, gives it the speed X -$0400 and Y -$0180 and the flash attribute from the overlay's
 * table by work_d. Later it steps its animation list and moves, or is emptied when the list ends.
 * WAITS: no.
 */
void object_kind_2f(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        object_load_record(slot);
        o->vy_hi = 0xFE;
        o->vy_lo = 0x80;
        o->vx_hi = 0xFC;
        o->sprite_attr = kind2f_attribute(o->work_d);
        return;
    }
    if (object_step_frames(slot, kind2f_list()) == FRAME_LIST_ENDED) {
        object_clear(slot);
        return;
    }
    object_apply_velocity(slot);
}

/*
 * @routine 025D:0C0 LoadRecordRandomLiftThenMoveOrClear
 * WHAT IT DOES: In state 0 loads the record, gives it a random Y speed high byte from -$10 to $0F and the X speed high byte $18,
 * moves it once and then sets its speed from the angle $68 at radius $0100. Later it steps its animation list and moves, or is
 * emptied when the list ends.
 * WAITS: no.
 */
void object_kind_30(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        AngleVelocity v;

        object_load_record(slot);
        o->vy_hi = (uint8_t)((next_random(g.random) & 0x1F) - 0x10);
        o->vx_hi = 0x18;
        object_apply_velocity(slot);
        v = velocity_from_angle(0x68, 0x0100);
        o->vx_hi = (uint8_t)(v.x >> 8);
        o->vx_lo = (uint8_t)v.x;
        o->vy_hi = (uint8_t)(v.y >> 8);
        o->vy_lo = (uint8_t)v.y;
        return;
    }
    if (object_step_frames(slot, kind30_list()) == FRAME_LIST_ENDED) {
        object_clear(slot);
        return;
    }
    object_apply_velocity(slot);
}

/*
 * @routine 025A:6CF StartAtX120OrApplyVelocity
 * WHAT IT DOES: In state 0 loads the object's record and sets its frame $6F, X position $0120, Y position $0038 and X speed -$0020
 * (high byte $FF, low byte $E0); later it moves by its speed.
 * WAITS: no.
 */
void object_kind_2e(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        object_apply_velocity(slot);
        return;
    }
    object_load_record(slot);
    o->frame = 0x6F;
    o->x_hi = 0x01;
    o->x_lo = 0x20;
    o->y_hi = 0;
    o->y_lo = 0x38;
    o->vx_hi = 0xFF;
    o->vx_lo = 0xE0;
}

/*
 * @routine 025B:182 LoadRecordAtPlayerPlace
 * WHAT IT DOES: In state 0 loads the record and takes slot 0's X and Y low bytes; its scroll-band byte takes the low nibble 1.
 * WAITS: no.
 */
void object_kind_31(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (!object_load_if_new(slot))
        return;
    o->x_lo = g.objects[0].x_lo;
    o->y_lo = g.objects[0].y_lo;
    o->scroll_band = (uint8_t)((o->scroll_band & 0xF0) | 0x01);
}

/*
 * @routine 025C:534 LoadRecordThrowByNumber
 * @routine 025C:58E FallThenTurnAtTimerEnd
 * @routine 025C:5B8 StepListCBThenMoveOrClear
 * WHAT IT DOES: A piece thrown from the boss, three states (the overlay's table at $BD2E). State 0 loads the record, then gives it the
 * speed (both axes) and the timer work_e the overlay's tables hold for its number work_d, and the frame $28 plus the number.
 * State 1 pulls it down and moves it; when work_e counts down to zero it takes sprite set 3, frame 0, the speed X -$0400, Y -$0100,
 * clears the animation and goes to the next state. State 2 steps an animation list while it moves by its speed, and empties it when
 * the list ends.
 * WAITS: no.
 */
void object_kind_2a(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0: {
        Kind2aThrow t;

        object_load_record(slot);
        t = kind2a_throw(o->work_d);
        o->vx_hi = t.vx_hi;
        o->vx_lo = t.vx_lo;
        o->vy_hi = t.vy_hi;
        o->vy_lo = t.vy_lo;
        o->work_e = t.timer;
        o->frame = (uint8_t)(o->work_d + 0x28);
        break;
    }
    case 1:
        object_apply_gravity_unlimited(slot);
        object_apply_velocity(slot);
        o->work_e--;
        if (o->work_e == 0) {
            o->sprite_set = 3;
            o->frame = 0;
            o->vx_hi = 0xFC;
            o->vy_hi = 0xFF;
            o->vy_lo = 0;
            o->anim_step = 0;
            o->anim_timer = 0;
            o->state++;
        }
        break;
    case 2:
        if (object_step_frames(slot, kind2a_list()) == FRAME_LIST_ENDED)
            object_clear(slot);
        else
            object_apply_velocity(slot);
        break;
    default:
        break;
    }
}

/*
 * @routine 0519:36D StepFallingItem
 * WHAT IT DOES: A small thing that falls and then goes away (what an enemy turns into when it dies: kinds $9B on). In state 0 it
 * loads its record, resets its animation and takes its Y speed from the overlay's table by its kind less $9B. Each frame after, it
 * moves down by its Y speed, clears its flash flag and steps the animation list the overlay's second table names for the kind;
 * when the list ends the object is emptied.
 * WAITS: no.
 */
void object_kind_debris(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t index = (uint8_t)((uint8_t)(o->kind - 0x9B) << 1);

    if (o->state == 0) {
        uint16_t speed;

        object_load_record(slot);
        o->anim_step = 0;
        o->anim_timer = 0;
        speed = debris_speed(index);
        o->vy_lo = (uint8_t)speed;
        o->vy_hi = (uint8_t)(speed >> 8);
        return;
    }
    object_apply_velocity_y(slot);
    o->sprite_attr = 0;
    if (object_step_frames(slot, debris_list(index)) == FRAME_LIST_ENDED)
        object_clear(slot);
}
