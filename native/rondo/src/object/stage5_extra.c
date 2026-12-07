/*
 * stage5_extra.c: stage 5's kinds $27 and $2D (the overlay at sector 0939), written from the overlay's bytes on the disc.
 */
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage5_extra_tables.h"
#include "object/object.h"
#include "object/stage5_stop.h"

#define KIND_PIECE 0x29

typedef OBJECT_OWN_VIEW {
    uint8_t throw_kind;                 /* place 0: its kind of throw (0 or 1), set by its maker */
    uint8_t wait;                       /* place 1 */
    uint8_t owner;                      /* place 2: the slot of the object it rides with, set by its maker */
} Stage5Thrown;
OBJECT_OWN_FITS(Stage5Thrown);

/* @routine 093C:48F: at its owner's height; when the owner reaches its state 4, it goes. */
static void ride_owner(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *owner = &g.objects[OBJECT_OWN(Stage5Thrown, o)->owner];

    object_set_px_y_in_screen(o, object_px_y_in_screen(owner));      /* the low byte alone: its own screen and fraction stay (live) */
    if (owner->state == 4)
        object_clear(slot);
}

/*
 * @routine 093C:3FF
 * WHAT IT DOES: Kind $27. Its record, a wait of $28, a step along its facing, speeds by its kind of throw and facing, and a piece
 * (kind $29, riding the same owner) in a free slot from $50; it rides its owner until the wait ends (sound $25, hittable); then its
 * list moving (falling $18 a frame for the second kind of throw).
 * WAITS: no.
 */
void stage5_kind_27(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage5Thrown *t = OBJECT_OWN(Stage5Thrown, o);
    int to;

    switch (o->state) {
    case 0:                             /* @routine 093C:417 */
        (void)object_load_record(slot);
        t->wait = 0x28;
        if (o->facing_left != 0)
            object_negate_velocity_x(slot);
        object_apply_velocity_x(slot);
        o->vx = stage5_throw_vx(t->throw_kind, o->facing_left);
        o->vy = stage5_throw_vy(t->throw_kind, o->facing_left);
        to = object_find_free(0x50, 0x54);
        if (to < 0)
            break;
        object_start_at_place(KIND_PIECE, slot, (unsigned)to);
        OBJECT_OWN(Stage5Thrown, &g.objects[to])->owner = t->owner;
        break;
    case 1:                             /* @routine 093C:474 */
        if (--t->wait == 0) {
            sound_play(0x25);
            o->hitbox_on = 2;
            o->anim_step = 0;
            o->anim_timer = 0;
            o->state++;
        }
        ride_owner(slot);
        break;
    case 2:                             /* @routine 093C:4A3 */
        (void)object_play_list(slot, stage5_throw_list(t->throw_kind));
        object_apply_velocity(slot);
        if (t->throw_kind == 1)
            o->vy = (int16_t)(o->vy + 0x18);
        break;
    default:
        stage5_stop("JumpByStateTable093C3FF", "state", (unsigned)(o->state), 3u);
        break;
    }
}

/*
 * @routine 093D:6A4
 * WHAT IT DOES: Kind $2D. Its record; then at the place of the slot before it, hit-tested as it is, with its facing and a hitbox by its
 * frame from $27 (past $3A the last box).
 * WAITS: no.
 */
void stage5_kind_2d(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *lead = &g.objects[slot - 1u];
    uint8_t n;
    Stage5ExtraBox box;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    object_copy_place(slot - 1u, slot);
    o->hitbox_on = lead->hitbox_on;
    n = (uint8_t)(lead->frame - 0x27u);
    if (n >= 0x13)
        n = 0x13;
    box = stage5_follower_box(n);
    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
    o->facing_left = lead->facing_left;
}
