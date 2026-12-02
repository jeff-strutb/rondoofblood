/*
 * stage2_c_head.c: stage 2's flying head and its body (slice C: the record's stage02_objects_g.c, runs D4EA to D84F):
 * kind $49 (the head, with the body in the next slot, kind $4A, which clears itself when the slot below is gone), and
 * kind $4B (the rising bubble picture).
 *
 * The head's states: 0 sets it up, 1 aims it, 2 swells the swing, 3 shrinks it, 4 falls. The swing is two sizes
 * (work_f, work_g and work_h, work_i) the body is placed at, at the angle work_e.
 */
#include "audio/audio.h"
#include "data/stage2_c_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage2_c.h"

#define ANGLE(o) ((o)->work_e)          /* piece_place: the body's angle on the swing */
#define ANGLE_SUM(o) ((o)->work_d)      /* piece_next: what the step has added up to */
#define SIZE_X_LO(o) ((o)->work_f)      /* swoop_speed_lo, swoop_speed_hi: the swing's size along X */
#define SIZE_X_HI(o) ((o)->work_g)
#define SIZE_Y_LO(o) ((o)->work_h)      /* fall_lo, rain_count: its size along Y */
#define SIZE_Y_HI(o) ((o)->work_i)
#define SAVED_SUBSTATE(o) ((o)->work_l)
#define COUNT(o) ((o)->work_k)
#define ANGLE_STEP(o) ((o)->work_m)     /* knock_forward: how far the angle steps a frame */

#define FIND_FIRST 0x30u
#define FIND_END 0x40u
#define FLICKER 0x10u

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* @routine 0046:02D AngleToPlayer: the angle from the object to the player (slot 0). */
static uint8_t angle_to_player(unsigned slot)
{
    const Object *o = &g.objects[slot], *player = &g.objects[0];

    return angle_between((uint16_t)(o->x_hi << 8 | o->x_lo), (uint16_t)(o->y_hi << 8 | o->y_lo),
                         (uint16_t)(player->x_hi << 8 | player->x_lo), (uint16_t)(player->y_hi << 8 | player->y_lo));
}

/* The signed byte `offset` as the high byte of a 16-bit sign extension. */
static uint8_t sign_of(uint8_t offset)
{
    return (offset & 0x80u) ? 0xFF : 0x00;
}

/*
 * @routine 051F:756 MoveWithScroll051B
 * WHAT IT DOES: Adds the camera's signed X speed to the object's X.
 * WAITS: no.
 */
static void move_with_scroll(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t speed = g.speed_x[0];
    unsigned sum = speed + o->x_lo;

    o->x_lo = (uint8_t)sum;
    o->x_hi = (uint8_t)(sign_of(speed) + o->x_hi + (sum > 0xFFu));
}

/*
 * @routine 051F:6E7 DripFromBody051B
 * WHAT IT DOES: Every fourth frame, a kind $4B drop beside the next slot at one of eight offsets, 12 above.
 * WAITS: no.
 */
static void drip_from_body(unsigned slot)
{
    const Object *body = &g.objects[slot + 1u];
    Object *drop;
    int found;
    uint8_t row, offset_lo, offset_hi;
    unsigned sum;

    if ((g.wave_counter & 0x03u) != 0)
        return;
    found = object_find_free(FIND_FIRST, FIND_END);
    if (found < 0)
        return;
    drop = &g.objects[found];
    row = (uint8_t)((next_random(g.random) & 0x07u) << 1);
    offset_lo = stage2_drip_offset(row, 0);
    offset_hi = stage2_drip_offset(row, 1);
    drop->kind = 0x4B;
    sum = body->x_lo + offset_lo;
    drop->x_lo = (uint8_t)sum;
    drop->x_hi = (uint8_t)(body->x_hi + offset_hi + (sum > 0xFFu));
    sum = body->y_lo + 0xF4u;
    drop->y_lo = (uint8_t)sum;
    drop->y_hi = (uint8_t)(0xFFu + drop->y_hi + (sum > 0xFFu));      /* the drop's own Y high, which is still clear */
}

/*
 * @routine 051F:7C6 SplashBesideBody051B
 * WHAT IT DOES: One frame in eight, a kind $9D splash in a free slot within 8 of the next slot each way (two signed random
 * offsets of -8 to +7).
 * WAITS: no.
 */
static void splash_beside_body(unsigned slot)
{
    const Object *body = &g.objects[slot + 1u];
    Object *splash;
    int found;
    uint8_t across, down;
    unsigned sum;

    if ((g.wave_counter & 0x07u) != 0x06)
        return;
    found = object_find_free(FIND_FIRST, FIND_END);
    if (found < 0)
        return;
    splash = &g.objects[found];
    across = (uint8_t)((next_random(g.random) & 0x0Fu) - 0x08u);
    down = (uint8_t)((next_random(g.random) & 0x0Fu) - 0x08u);
    sum = body->x_lo + across;
    splash->x_lo = (uint8_t)sum;
    splash->x_hi = (uint8_t)(body->x_hi + sign_of(across) + (sum > 0xFFu));
    sum = body->y_lo + down;
    splash->y_lo = (uint8_t)sum;
    splash->y_hi = (uint8_t)(body->y_hi + sign_of(down) + (sum > 0xFFu));
    splash->kind = 0x9D;
}

/*
 * @routine 051F:60E FlyingHeadParts051B
 * WHAT IT DOES: Drips. Substate 0 steps the body's list and, five hits taken, remembers the substate and goes to substate 2,
 * speeding the angle when health is low. Substate 1 steps another list the same way. Substate 2 steps the third list and, at
 * its end, goes back.
 * WAITS: no.
 */
static void flying_head_parts(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *body = &g.objects[slot + 1u];

    drip_from_body(slot);
    if (o->substate >= 2) {
        if (object_step_frames(slot + 1u, stage2_flier_list(2)) != FRAME_LIST_ENDED)
            return;
        restart_animation(o);
        o->substate = SAVED_SUBSTATE(o);
        return;
    }
    (void)object_step_frames(slot + 1u, stage2_flier_list(o->substate == 0 ? 0 : 1));
    if (body->hit_taken < 0x05)
        return;
    SAVED_SUBSTATE(o) = o->substate;
    o->substate = 0x02;
    if (body->health >= 0x04)
        return;
    ANGLE_STEP(o) = 0x02;                       /* the original stored $C0 and then $02 here: the second is what stays */
    SAVED_SUBSTATE(o) = 0x01;
}

/*
 * @routine 051F:59C PlaceFlyingBody051B
 * WHAT IT DOES: Places the next slot on the cosine and sine of the angle at the swing sizes from the head, after moving the
 * body with the camera, and advances the angle unless the head is gone.
 * WAITS: no.
 */
static void place_flying_body(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *body = &g.objects[slot + 1u];
    uint8_t across, down, step;
    unsigned sum;

    move_with_scroll(slot + 1u);
    across = (uint8_t)(scale_by_cosine(ANGLE(o), (uint16_t)(SIZE_X_HI(o) << 8 | SIZE_X_LO(o))) >> 16);
    sum = o->x_lo + across;
    body->x_lo = (uint8_t)sum;
    body->x_hi = (uint8_t)(o->x_hi + sign_of(across) + (sum > 0xFFu));
    down = (uint8_t)(scale_by_sine(ANGLE(o), (uint16_t)(SIZE_Y_HI(o) << 8 | SIZE_Y_LO(o))) >> 16);
    sum = o->y_lo + down;
    body->y_lo = (uint8_t)sum;
    body->y_hi = (uint8_t)(o->y_hi + sign_of(down) + (sum > 0xFFu));
    if (o->substate == 0x02)
        return;
    step = ANGLE_STEP(o);
    sum = step + ANGLE_SUM(o);
    ANGLE_SUM(o) = (uint8_t)sum;
    ANGLE(o) = (uint8_t)(step + ANGLE(o) + (sum > 0xFFu));
}

/*
 * @routine 051F:509 SetUpFlyingHead051B
 * WHAT IT DOES: State 0 of the two-slot flier: loads the record, starts the body's list in the next slot, sets the angle, swing
 * sizes and step, and makes the next slot kind $4A.
 * WAITS: no.
 */
static void set_up_flying_head(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_load_record(slot);
    (void)object_step_frames(slot + 1u, stage2_flier_list(0));
    ANGLE(o) = 0xC0;
    SIZE_X_LO(o) = 0x00;
    SIZE_X_HI(o) = 0x20;
    SIZE_Y_LO(o) = 0x00;
    SIZE_Y_HI(o) = 0x10;
    ANGLE_STEP(o) = 0x01;                       /* the original stored $40 and then $01 here: the second is what stays */
    object_clear(slot + 1u);
    g.objects[slot + 1u].kind = 0x4A;
}

/*
 * @routine 051F:547 AimFlyingHead051B
 * WHAT IT DOES: State 1: moves the parts unless the head is gone; with II newly pressed, copies the swing sizes to the next
 * slot, aims at the player from there, sets a velocity of $0140 that way, turns it back when it runs backward and starts a
 * count of $30. Then places the body.
 * WAITS: no.
 */
static void aim_flying_head(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *body = &g.objects[slot + 1u];
    AngleVelocity velocity;

    flying_head_parts(slot);
    if (o->substate == 0x02 || (g.pad_pressed & 0x02u) == 0) {
        place_flying_body(slot);
        return;
    }
    SIZE_X_LO(body) = SIZE_X_LO(o);
    SIZE_X_HI(body) = SIZE_X_HI(o);
    SIZE_Y_LO(body) = SIZE_Y_LO(o);
    SIZE_Y_HI(body) = SIZE_Y_HI(o);
    o->work_j = angle_to_player(slot + 1u);
    velocity = velocity_from_angle(o->work_j, 0x0140);
    o->vx_hi = (uint8_t)(velocity.x >> 8);
    o->vx_lo = (uint8_t)velocity.x;
    o->vy_hi = (uint8_t)(velocity.y >> 8);
    o->vy_lo = (uint8_t)velocity.y;
    if (o->vx_hi & 0x80u)
        object_negate_velocity_x(slot);
    if (o->vx_hi & 0x80u)                       /* the X speed again, as the original's bytes test it */
        object_negate_velocity_y(slot);
    COUNT(o) = 0x30;
    o->state++;
    place_flying_body(slot);
}

/*
 * @routine 051F:678 FlyingHeadSwell051B
 * WHAT IT DOES: State 2: moves the parts and the body; unless the head is gone, grows the swing sizes by the velocity and, its
 * count over, turns the velocity back and goes on.
 * WAITS: no.
 */
static void flying_head_swell(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned sum;

    flying_head_parts(slot);
    place_flying_body(slot);
    if (o->substate == 0x02)
        return;
    sum = o->vx_lo + SIZE_X_LO(o);
    SIZE_X_LO(o) = (uint8_t)sum;
    SIZE_X_HI(o) = (uint8_t)(o->vx_hi + SIZE_X_HI(o) + (sum > 0xFFu));
    sum = o->vx_lo + SIZE_Y_LO(o);
    SIZE_Y_LO(o) = (uint8_t)sum;
    SIZE_Y_HI(o) = (uint8_t)(o->vx_hi + SIZE_Y_HI(o) + (sum > 0xFFu));
    if (--COUNT(o) != 0)
        return;
    object_negate_velocity_x(slot);
    object_negate_velocity_y(slot);
    COUNT(o) = 0x30;
    o->state++;
}

/*
 * @routine 051F:6BF FlyingHeadShrink051B
 * WHAT IT DOES: State 3: as state 2 until the next, then back to state 1 with the swing sizes taken from the next slot.
 * WAITS: no.
 */
static void flying_head_shrink(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *body = &g.objects[slot + 1u];

    flying_head_swell(slot);
    if (o->state < 0x04)
        return;
    o->state = 0x01;
    SIZE_X_LO(o) = SIZE_X_LO(body);
    SIZE_X_HI(o) = SIZE_X_HI(body);
    SIZE_Y_LO(o) = SIZE_Y_LO(body);
    SIZE_Y_HI(o) = SIZE_Y_HI(body);
}

/*
 * @routine 051F:76F FlyingHeadFall051B
 * WHAT IT DOES: State 4: substate 0 starts the next slot falling at $0100 without loop flag bit 0. Then drips, splashes, steps
 * the next slot's list and moves it down, flickering; off the bottom both slots are cleared.
 * WAITS: no.
 */
static void flying_head_fall(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *body = &g.objects[slot + 1u];

    if (o->substate == 0) {
        restart_animation(body);
        body->vy_lo = 0x00;
        body->vy_hi = 0x01;
        o->substate++;
        body->loop_flags = (uint8_t)(body->loop_flags & 0xFE);
        return;
    }
    drip_from_body(slot);
    splash_beside_body(slot);
    (void)object_step_frames(slot + 1u, stage2_flier_list(2));
    object_apply_velocity_y(slot + 1u);
    body->sprite_attr |= FLICKER;
    if (body->y_hi != 0x01 && body->y_lo < 0xF0)
        return;
    object_clear(slot);
    object_clear(slot + 1u);
}

/*
 * @routine 051F:734 KillHeadWhenBodyHit051B
 * WHAT IT DOES: Under state 4, a hit on the next slot sounds $83, records the event and goes to state 4 with the next slot's hit
 * box off.
 * WAITS: no.
 */
static void kill_head_when_body_hit(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *body = &g.objects[slot + 1u];

    if (o->state >= 0x04 || (body->hit_status & 0x80u) == 0)
        return;
    sound_play(0x83);
    (void)record_object_event(slot);
    o->state = 0x04;
    o->substate = 0;
    body->hitbox_on = 0;
}

/*
 * @routine 051F:4EA ChainHeadByState051B
 * WHAT IT DOES: Checks the head for a hit and goes to the state's handler: 0 sets up, 1 aims, 2 swells, 3 shrinks, 4 falls (the
 * state table has no other).
 * WAITS: no.
 */
void stage2_kind_49(unsigned slot)
{
    kill_head_when_body_hit(slot);
    switch (g.objects[slot].state) {
    case 0: set_up_flying_head(slot); break;
    case 1: aim_flying_head(slot); break;
    case 2: flying_head_swell(slot); break;
    case 3: flying_head_shrink(slot); break;
    case 4: flying_head_fall(slot); break;
    default: break;                             /* the original would jump into what follows the table: never reached */
    }
}

/*
 * @routine 0520:01B ClearWhenSlotBelowGone051B
 * WHAT IT DOES: State 0 loads the record; later clears the object once the slot below holds no object.
 * WAITS: no.
 */
void stage2_kind_4a(unsigned slot)
{
    if (g.objects[slot].state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (g.objects[slot - 1u].kind == 0)
        object_clear(slot);
}

/*
 * @routine 0520:045 RiseAndClearAtListEnd051B
 * WHAT IT DOES: Rises one dot, steps the bubble list and clears the object at its end.
 * WAITS: no.
 */
static void rise_and_clear_at_list_end(unsigned slot)
{
    g.objects[slot].y_lo--;
    if (object_step_frames(slot, stage2_bubble_picture_list()) == FRAME_LIST_ENDED)
        object_clear(slot);
}

/*
 * @routine 0520:02C RisingBubblePicture051B
 * WHAT IT DOES: State 0 loads the record as sprite set 6, then steps the bubble list (@routine 0520:039 StepBubbleList051B); later rises.
 * WAITS: no.
 */
void stage2_kind_4b(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        rise_and_clear_at_list_end(slot);
        return;
    }
    (void)object_load_record(slot);
    o->sprite_set = 0x06;
    (void)object_step_frames(slot, stage2_bubble_picture_list());
}
