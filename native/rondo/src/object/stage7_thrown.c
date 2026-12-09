/*
 * stage7_thrown.c: what zStage 7's column of throwers throws (the record's stage07_calls_c.c, stage07_more_c.c and leaf_c.c, sector
 * 0BFD): a launched object that waits on its thrower, then flies (kind $3D); a boxed object that waits, then strikes for a time
 * (kind $3E); and the trail both leave (kind $3F). Each keeps its thrower's height and goes when its thrower is beaten.
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage7_tables.h"
#include "object/stage7.h"
#include "system/fault.h"

static Stage7Thrown *thrown(Object *o) { return OBJECT_OWN(Stage7Thrown, o); }

#define KIND_TRAIL 0x3F
#define TRAIL_FIRST_SLOT 0x50
#define TRAIL_END_SLOT 0x54
#define OWNER_BEATEN 4
#define THROWN_HITBOX 2
#define LAUNCH_WAIT 0x28
#define SOUND_LAUNCH 0x25
#define FALLING_PICK 1                  /* the pick whose flight falls */
#define FLIGHT_FALL 0x18
#define BOXED_WAIT 0x40
#define SOUND_BOXED 0x26
#define BOXED_LIFE 0x40
#define TRAIL_LIFE 0x28
#define TRAIL_FIRST_SPRITES 3

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/*
 * @routine 0BFD:3C0 FollowOwnerY0BFD
 * WHAT IT DOES: Takes its thrower's Y low byte, and goes once its thrower is beaten.
 */
static void follow_owner_y(unsigned slot, Object *o)
{
    const Object *owner;

    if (thrown(o)->owner >= OBJECT_SLOTS) {
        fault("follow_owner_y", "slot", thrown(o)->owner, OBJECT_SLOTS);
        return;
    }
    owner = &g.objects[thrown(o)->owner];
    object_set_px_y_in_screen(o, object_px_y_in_screen(owner));
    if (owner->state == OWNER_BEATEN)
        object_clear(slot);
}

/* A trail (kind $3F) in a free slot from $50 with the same thrower; -1 when none is free. */
static int start_trail(unsigned slot, Object *o)
{
    int to = object_find_free(TRAIL_FIRST_SLOT, TRAIL_END_SLOT);

    if (to < 0)
        return -1;
    object_start_at_place(KIND_TRAIL, slot, (unsigned)to);
    thrown(&g.objects[to])->owner = thrown(o)->owner;
    return to;
}

/*
 * @routine 0BFD:330 LaunchFlyByState0BFD
 * @routine 0BFD:348 LaunchWithKind3F0BFD
 * @routine 0BFD:3A5 WaitThenBoxOn0BFD
 * @routine 0BFD:3D4 FlyByListWorkD0BFD
 * WHAT IT DOES: Kind $3D. State 0 loads the record, waits $28 frames, moves once by its X speed (turned by its facing), takes its
 * flight's speeds by its pick and facing and leaves a trail; 1 waits on its thrower's height, then sounds and can hit; 2 flies by
 * its pick's list, the falling pick falling $18 a frame.
 */
void stage7_kind_3d(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage7Launch launch;

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        thrown(o)->time = LAUNCH_WAIT;
        if (o->facing_left)
            object_negate_velocity_x(slot);
        object_apply_velocity_x(slot);
        launch = stage7_launch_speeds(thrown(o)->pick, o->facing_left);
        o->vx = launch.vx;
        o->vy = launch.vy;
        (void)start_trail(slot, o);
        break;
    case 1:
        if (--thrown(o)->time == 0) {
            sound_play(SOUND_LAUNCH);
            o->hitbox_on = THROWN_HITBOX;
            restart_animation(o);
            o->state++;
        }
        follow_owner_y(slot, o);
        break;
    case 2:
        (void)object_play_list(slot, stage7_flight_list(thrown(o)->pick));
        object_apply_velocity(slot);
        if (thrown(o)->pick == FALLING_PICK)
            o->vy = (int16_t)(o->vy + FLIGHT_FALL);
        break;
    default:
        fault("stage7_kind_3d", "state", o->state, 3);   /* the table at $C342 has 3 entries */
        break;
    }
}

/*
 * @routine 0BFD:4B7 HitBoxByFrame0BFD
 * WHAT IT DOES: Its hit box by its frame from $6E: offsets and half sizes.
 */
static void boxed_hitbox(Object *o)
{
    Stage7Box box = stage7_boxed_box(o->frame);

    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
}

/*
 * @routine 0BFD:410 ByStateThenFollowY0BFD
 * @routine 0BFD:416 BoxedByState0BFD
 * @routine 0BFD:42E StartWithKind3FAtOne0BFD
 * @routine 0BFD:465 CountSoundBoxOn0BFD
 * @routine 0BFD:47D AnimateBoxedTimed0BFD
 * WHAT IT DOES: Kind $3E. State 0 loads the record, waits $40 frames, moves once by its X speed (turned by its facing), leaves a
 * falling trail and steps again by its facing; 1 waits, then sounds, can hit and lives $40 frames; 2 plays its list with the hit
 * box of each frame until its life is out. Every frame it keeps its thrower's height.
 */
void stage7_kind_3e(unsigned slot)
{
    Object *o = &g.objects[slot];
    int trail;

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        thrown(o)->time = BOXED_WAIT;
        if (o->facing_left)
            object_negate_velocity_x(slot);
        object_apply_velocity_x(slot);
        trail = start_trail(slot, o);
        if (trail >= 0)
            thrown(&g.objects[trail])->pick = FALLING_PICK;
        o->vx = stage7_boxed_step(o->facing_left);   /* the column's throw wrote a whole speed with a zero fraction, or the slot started empty */
        object_apply_velocity_x(slot);
        break;
    case 1:
        if (--thrown(o)->time == 0) {
            sound_play(SOUND_BOXED);
            thrown(o)->time = BOXED_LIFE;
            o->hitbox_on = THROWN_HITBOX;
            o->state++;
        }
        break;
    case 2:
        (void)object_play_list(slot, stage7_boxed_list());
        boxed_hitbox(o);
        if (--thrown(o)->time == 0) {
            object_clear(slot);
            return;
        }
        break;
    default:
        fault("stage7_kind_3e", "state", o->state, 3);   /* the table at $C428 has 3 entries */
        break;
    }
    if (g.objects[slot].kind != 0)
        follow_owner_y(slot, o);
}

/*
 * @routine 0BFD:4F5 TimedListFollowOwner0BFD
 * WHAT IT DOES: Kind $3F. In state 0 loads the record, with sprite set 3 plus its pick and a life of $28 frames; then plays its
 * pick's list and goes when its life is out, keeping its thrower's height.
 */
void stage7_kind_3f(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = (uint8_t)(thrown(o)->pick + TRAIL_FIRST_SPRITES);
        thrown(o)->time = TRAIL_LIFE;
        return;
    }
    (void)object_play_list(slot, stage7_trail_list(thrown(o)->pick));
    if (--thrown(o)->time == 0) {
        object_clear(slot);
        return;
    }
    follow_owner_y(slot, o);
}
