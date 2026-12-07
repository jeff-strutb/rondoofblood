/*
 * stage2_c_head.c: stage 2's flying head and its body (slice C: the record's stage02_objects_g.c, runs D4EA to D84F):
 * kind $49 (the head, with the body in the next slot, kind $4A, which clears itself when the slot below is gone), and
 * kind $4B (the rising bubble picture).
 *
 * The head's states: 0 sets it up, 1 aims it, 2 swells the swing, 3 shrinks it, 4 falls. The swing is two sizes
 * (head_size_x and head_size_y) the body is placed at, at the angle ANGLE.
 */
#include <stdio.h>
#include <stdlib.h>
#include "audio/audio.h"
#include "data/stage2_c_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage2_c.h"
#include "system/progress.h"

/* The head's own state. */
typedef OBJECT_OWN_VIEW {
    uint16_t turn;                      /* the body's angle on the swing, 8.8 (the step adds to the whole word, the carry running up) */
    uint16_t size_x;                    /* the swing's size along X, 8.8 */
    uint16_t size_y;                    /* the swing's size along Y, 8.8 */
    uint8_t aim_angle;                  /* the angle from the body to the player, when the head is aimed */
    uint8_t count;
    uint8_t saved_substate;
    uint8_t angle_step;                 /* how far the angle steps a frame */
} Stage2Head;
OBJECT_OWN_FITS(Stage2Head);
#define ANGLE(o) ((uint8_t)(OBJECT_OWN(Stage2Head, o)->turn >> 8))      /* the whole part of the turn: the angle */
#define AIM_ANGLE(o) (OBJECT_OWN(Stage2Head, o)->aim_angle)
#define SAVED_SUBSTATE(o) (OBJECT_OWN(Stage2Head, o)->saved_substate)
#define COUNT(o) (OBJECT_OWN(Stage2Head, o)->count)
#define ANGLE_STEP(o) (OBJECT_OWN(Stage2Head, o)->angle_step)
static inline uint16_t head_size_x(const Object *o) { return OBJECT_OWN(const Stage2Head, o)->size_x; }
static inline void head_set_size_x(Object *o, uint16_t size) { OBJECT_OWN(Stage2Head, o)->size_x = size; }
static inline uint16_t head_size_y(const Object *o) { return OBJECT_OWN(const Stage2Head, o)->size_y; }
static inline void head_set_size_y(Object *o, uint16_t size) { OBJECT_OWN(Stage2Head, o)->size_y = size; }
static inline uint16_t head_angle_turn(const Object *o) { return OBJECT_OWN(const Stage2Head, o)->turn; }
static inline void head_set_angle_turn(Object *o, uint16_t turn) { OBJECT_OWN(Stage2Head, o)->turn = turn; }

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

    return angle_between(object_px_x(o), object_px_y(o), object_px_x(player), object_px_y(player));
}

/*
 * @routine 051F:756 MoveWithScroll051B
 * WHAT IT DOES: Adds the camera's signed X speed to the object's X.
 * WAITS: no.
 */
static void move_with_scroll(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_set_px_x(o, (uint16_t)(object_px_x(o) + g.speed_x[0]));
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
    unsigned pick;

    if ((g.wave_counter & 0x03u) != 0)
        return;
    found = object_find_free(FIND_FIRST, FIND_END);
    if (found < 0)
        return;
    drop = &g.objects[found];
    pick = next_random(&g.random) & 0x07u;
    drop->kind = 0x4B;
    object_set_px_x(drop, (uint16_t)(object_px_x(body) + stage2_drip_offset(pick)));
    /* 12 above the body's place within its screen, as a signed whole pixel: the drop (just emptied) had screen 0, and the original
       gave it screen $FF when the 12 went below the body's screen row (lo + $F4 without carry), screen 0 when it did not. */
    object_set_px_y(drop, (uint16_t)((int)object_px_y_in_screen(body) - 12));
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
    int across, down;                           /* signed offsets, -8 to +7 */

    if ((g.wave_counter & 0x07u) != 0x06)
        return;
    found = object_find_free(FIND_FIRST, FIND_END);
    if (found < 0)
        return;
    splash = &g.objects[found];
    across = (int)(next_random(&g.random) & 0x0Fu) - 8;
    down = (int)(next_random(&g.random) & 0x0Fu) - 8;
    object_set_px_x(splash, (uint16_t)(object_px_x(body) + across));
    object_set_px_y(splash, (uint16_t)(object_px_y(body) + down));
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
        if (object_play_list(slot + 1u, stage2_flier_list(2)) != FRAME_LIST_ENDED)
            return;
        restart_animation(o);
        o->substate = SAVED_SUBSTATE(o);
        return;
    }
    (void)object_play_list(slot + 1u, stage2_flier_list(o->substate == 0 ? 0 : 1));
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
    int8_t across, down;
    uint8_t step;

    move_with_scroll(slot + 1u);
    across = step_whole(scale_by_cosine(ANGLE(o), head_size_x(o)));
    object_set_px_x(body, (uint16_t)(object_px_x(o) + across));
    down = step_whole(scale_by_sine(ANGLE(o), head_size_y(o)));
    object_set_px_y(body, (uint16_t)(object_px_y(o) + down));
    if (o->substate == 0x02)
        return;
    step = ANGLE_STEP(o);
    /* the original added the step byte to the turn's fraction and, with its carry, to the angle: one add of step + step/256 */
    head_set_angle_turn(o, (uint16_t)(head_angle_turn(o) + step * 0x0101u));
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
    (void)object_play_list(slot + 1u, stage2_flier_list(0));
    head_set_angle_turn(o, 0xC000);             /* whole: the slot was emptied (state 0), the turn's fraction is 0 (the original wrote the angle byte alone) */
    head_set_size_x(o, 0x2000);
    head_set_size_y(o, 0x1000);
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
    head_set_size_x(body, head_size_x(o));
    head_set_size_y(body, head_size_y(o));
    AIM_ANGLE(o) = angle_to_player(slot + 1u);
    velocity = velocity_from_angle(AIM_ANGLE(o), 0x0140);
    o->vx = (int16_t)velocity.x;
    o->vy = (int16_t)velocity.y;
    if (o->vx < 0)
        object_negate_velocity_x(slot);
    if (o->vx < 0)                              /* the X speed again, as the original tests it (it stays negative only at -$8000) */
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

    flying_head_parts(slot);
    place_flying_body(slot);
    if (o->substate == 0x02)
        return;
    /* both sizes grow by the X speed */
    head_set_size_x(o, (uint16_t)(head_size_x(o) + (uint16_t)o->vx));
    head_set_size_y(o, (uint16_t)(head_size_y(o) + (uint16_t)o->vx));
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
    head_set_size_x(o, head_size_x(body));
    head_set_size_y(o, head_size_y(body));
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
        body->vy = 0x0100;
        o->substate++;
        body->loop_flags = (uint8_t)(body->loop_flags & 0xFE);
        return;
    }
    drip_from_body(slot);
    splash_beside_body(slot);
    (void)object_play_list(slot + 1u, stage2_flier_list(2));
    object_apply_velocity_y(slot + 1u);
    body->sprite_attr |= FLICKER;
    if (object_y_screen(body) != 0x01 && object_px_y_in_screen(body) < 0xF0)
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
 * state table has no other). The state is always 0 to 4 here: it starts 0, the record's load makes it 1, and only aim (1 to 2),
 * swell (2 to 3, 3 to 4, which shrink sets back to 1) and the body's hit (to 4) change it.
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
    default:
        fprintf(stderr, "rondo: stage2_kind_49: state %u is past the last (4)\n", (unsigned)g.objects[slot].state);
        exit(1);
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
    Object *o = &g.objects[slot];

    object_add_px_y_in_screen(o, -1);           /* within its screen: the original's DEC of the Y low byte borrows nothing from the screen */
    if (object_play_list(slot, stage2_bubble_picture_list()) == FRAME_LIST_ENDED)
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
    (void)object_play_list(slot, stage2_bubble_picture_list());
}
