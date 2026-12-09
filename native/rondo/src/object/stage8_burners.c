/*
 * stage8_burners.c: stage 8's attacks that keep to another object's height (the record's stage08_calls_c.c and stage08_more_c.c,
 * sector 0D5F): kind $53 the flier, which waits, arms and flies off; kind $54 the burner, which waits, arms and burns in place. Each
 * starts a kind $55 at its place (stage8_spawners.c) and keeps the Y of the object its starter named (Stage8Follower's owner).
 */
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage8_tables.h"
#include "object/stage8.h"
#include "system/fault.h"

#define FLAME_FIRST_SLOT 0x50u          /* FindFreeSlotFrom50: slots $50 to $53 */
#define FLAME_END_SLOT 0x54u
#define KIND_FLAME 0x55
#define OWNER_LEAVING 4                 /* the owner's state at which the follower goes */
#define STRIKING 2                      /* hit box on: it strikes */

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/*
 * @routine 0D5F:5DA KeepYOfWorkFSlot0D5F
 * WHAT IT DOES: Puts the object at the Y (low byte) of its owner, and clears it once the owner is in state 4.
 */
void stage8_keep_owner_y(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *owner = &g.objects[OBJECT_OWN(Stage8Follower, o)->owner];

    object_set_px_y_in_screen(o, object_px_y_in_screen(owner));
    if (owner->state == OWNER_LEAVING)
        object_clear(slot);
}

/* Moves once along X, its speed turned round first when it faces left. */
static void first_step(unsigned slot, const Object *o)
{
    if (o->facing_left != 0)
        object_negate_velocity_x(slot);
    object_apply_velocity_x(slot);
}

/* ---- kind $53, the flier ---- */

#define FLIER_WAIT 0x28
#define FLIER_SOUND 0x25
#define FLIER_FALLING_PICK 1            /* the pick that gains Y speed as it flies */
#define FLIER_FALL 0x18                 /* Y speed (8.8) gained a frame */

/*
 * @routine 0D5F:54A ActByState0D5F_54A
 * @routine 0D5F:562 StartWithKind55AndSpeed0D5F
 * @routine 0D5F:5BF CountThenArm0D5F
 * @routine 0D5F:5EE FlyListByWorkD0D5F
 * WHAT IT DOES: Kind $53. In state 0 loads its record and waits $28 frames, moves once along X, takes the speeds its pick and facing
 * give and starts a kind $55 at its place from a free slot from $50 with its owner. In state 1 counts its wait down; at 0 sounds $25,
 * strikes, restarts its animation and goes on; it keeps to its owner's Y. In state 2 plays the list its pick names and moves; with
 * pick 1 it gains $18 of Y speed a frame.
 */
void stage8_kind_53(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8Follower *f = OBJECT_OWN(Stage8Follower, o);
    Stage8Speed speed;
    int flame;

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        f->frames = FLIER_WAIT;
        first_step(slot, o);
        speed = stage8_flier_speed(f->pick, o->facing_left);
        o->vx = speed.vx;
        o->vy = speed.vy;
        flame = object_find_free(FLAME_FIRST_SLOT, FLAME_END_SLOT);
        if (flame >= 0) {
            object_start_at_place(KIND_FLAME, slot, (unsigned)flame);
            OBJECT_OWN(Stage8Follower, &g.objects[flame])->owner = f->owner;
        }
        break;
    case 1:
        if (--f->frames == 0) {
            sound_play(FLIER_SOUND);
            o->hitbox_on = STRIKING;
            restart_animation(o);
            o->state++;
        }
        stage8_keep_owner_y(slot);
        break;
    case 2:
        (void)object_play_list(slot, stage8_flier_list(f->pick));
        object_apply_velocity(slot);
        if (f->pick == FLIER_FALLING_PICK)
            o->vy = (int16_t)(o->vy + FLIER_FALL);
        break;
    default:
        fault("kind $53 (ActByState0D5F_54A)", "state", o->state, 3);
        break;
    }
}

/* ---- kind $54, the burner ---- */

#define BURNER_WAIT 0x40
#define BURNER_FLAME_PICK 1
#define BURNER_SOUND 0x26
#define BURNER_FRAMES 0x40

/*
 * @routine 0D5F:62A ActThenKeepYOfSlot0D5F
 * @routine 0D5F:630 ActByState0D5F_630
 * @routine 0D5F:648 StartWithKind55Step0D5F
 * @routine 0D5F:67F WaitThenSoundAndHitBox0D5F
 * @routine 0D5F:697 AnimateHitBoxForCount0D5F
 * @routine 0D5F:6D1 HitBoxByFrame0D5F
 * WHAT IT DOES: Kind $54. In state 0 loads its record and waits $40 frames, moves once along X, starts a kind $55 at its place from a
 * free slot from $50 (pick 1, its owner), then moves once more by its facing's step. In state 1 counts its wait down; at 0 sounds
 * $26, strikes and burns for $40 frames. In state 2 plays its list with its frame's hit box and goes when its frames run out. Every
 * frame, after its state's step (even the one that cleared it, as the original did), it keeps to its owner's Y.
 */
void stage8_kind_54(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8Follower *f = OBJECT_OWN(Stage8Follower, o);
    Stage8Box box;
    int flame;

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        f->frames = BURNER_WAIT;
        first_step(slot, o);
        flame = object_find_free(FLAME_FIRST_SLOT, FLAME_END_SLOT);
        if (flame >= 0) {
            object_start_at_place(KIND_FLAME, slot, (unsigned)flame);
            OBJECT_OWN(Stage8Follower, &g.objects[flame])->pick = BURNER_FLAME_PICK;
            OBJECT_OWN(Stage8Follower, &g.objects[flame])->owner = f->owner;
        }
        o->vx = stage8_burner_step(o->facing_left);   /* the slot started empty: vx 0 (the first step's negation of 0 is 0) */
        object_apply_velocity_x(slot);
        break;
    case 1:
        if (--f->frames == 0) {
            sound_play(BURNER_SOUND);
            f->frames = BURNER_FRAMES;
            o->hitbox_on = STRIKING;
            o->state++;
        }
        break;
    case 2:
        (void)object_play_list(slot, stage8_burner_list());
        box = stage8_burner_box(o->frame);
        o->hitbox_dx = box.dx;
        o->hitbox_dy = box.dy;
        o->hitbox_half_w = box.half_w;
        o->hitbox_half_h = box.half_h;
        if (--f->frames == 0)
            object_clear(slot);
        break;
    default:
        fault("kind $54 (ActByState0D5F_630)", "state", o->state, 3);
        break;
    }
    stage8_keep_owner_y(slot);
}
