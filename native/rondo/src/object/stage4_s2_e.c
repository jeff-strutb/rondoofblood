/*
 * stage4_s2_e.c: stage 4's emitter, the part that enters, and the rider with its chain (the record's stage04_objects_e.c, runs
 * C586 to C828, and the states of kind $33 that stage04_objects_f.c holds at C829 to C933): kinds $30 (emits a kind $31 after a
 * wait), $31 (enters, then bobs) and $33 (loads with its rider, waits for its hit, raises six segments, homes on the player).
 *
 * The kinds' own bytes are named by use below (a segment's, kind $35's, SEGMENT_PARENT, SEGMENT_NUMBER and SEGMENT_DELAY, are in
 * stage4.h; its attack power is HIT_KIND).
 */
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage4_s2_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage4_s2.h"
#include "player/player.h"

/* Kind $30, the emitter: its wait. */
typedef OBJECT_OWN_VIEW { uint16_t wait; } Emitter;
OBJECT_OWN_FITS(Emitter);
static inline uint16_t object_emit_wait(Object *o) { return OBJECT_OWN(Emitter, o)->wait; }
static inline void object_set_emit_wait(Object *o, uint16_t wait) { OBJECT_OWN(Emitter, o)->wait = wait; }
/* Kind $31, the part that enters, and kind $33, the rider. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* the part: the angle whose cosine it bobs on; the rider: the angle it bobs on, then the angle
                                           it homes along (starts at $F0) */
    uint8_t wait;                       /* the rider: frames to its end (state 4) */
    uint8_t unused[2];
    uint8_t pulse;                      /* the rider: the angle of the cosine its homing speed pulses on, up by 2 a frame */
    uint8_t unused2;
    uint8_t bounces;                    /* the rider: the bounces it has taken, 0 to 3 */
} Rider;
OBJECT_OWN_FITS(Rider);
OBJECT_OWN_PLACE(Rider, pulse, 4);
OBJECT_OWN_PLACE(Rider, bounces, 6);
#define ENTER_ANGLE(o) (OBJECT_OWN(Rider, o)->angle)
#define RIDER_ANGLE(o) (OBJECT_OWN(Rider, o)->angle)
#define RIDER_WAIT(o) (OBJECT_OWN(Rider, o)->wait)
#define RIDER_PULSE(o) (OBJECT_OWN(Rider, o)->pulse)
#define RIDER_BOUNCES(o) (OBJECT_OWN(Rider, o)->bounces)
#define EMIT_SLOT_FIRST 0x43u           /* where a numbered emitter looks for a free slot: $43 to $4D */
#define EMIT_SLOT_END 0x4Eu
#define FIND_FIRST 0x30u                /* FindFreeSlotFrom30: slots $30 to $3F */
#define FIND_END 0x40u

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* ---- kind $30: the emitter ---- */

/*
 * @routine 07DD:586 EmitAfterWait07DD
 * WHAT IT DOES: State 0 loads the record with a wait of $40. When the 16-bit wait (object_emit_wait) is out, starts a kind $31
 * object (number 0 in a free slot, others in an empty one of $43 to $4D) and picks the next wait.
 * WAITS: no.
 */
void stage4_kind_30(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned to;
    int found;

    if (o->state == 0) {
        (void)object_load_record(slot);
        object_set_emit_wait(o, 0x0040);        /* whole: the emitter is started by the stream alone (an emptied slot) and the record load does not write the wait, so its high byte is 0 */
        return;
    }
    if (object_emit_wait(o) != 0) {
        object_set_emit_wait(o, (uint16_t)(object_emit_wait(o) - 1u));
        return;
    }
    if (o->start_arg != 0) {
        for (to = EMIT_SLOT_FIRST; to < EMIT_SLOT_END; to++)
            if (g.objects[to].kind == 0)
                break;
        if (to == EMIT_SLOT_END)
            return;
    } else {
        found = object_find_free(FIND_FIRST, FIND_END);
        if (found < 0)
            return;
        to = (unsigned)found;
    }
    object_clear(to);
    object_start_at_place(0x31, slot, to);
    g.objects[to].start_arg = o->start_arg;
    object_set_emit_wait(o, stage4_emit_wait(o->start_arg & 0x03u));
}

/* ---- kind $31: the part that enters ---- */

/* @routine 07DD:6AA PlaceAbovePlayer07DD: Y the player's less $10. */
static void place_above_player(Object *o)
{
    const Object *player = &g.objects[PLAYER_SLOT];

    object_set_px_y(o, (uint16_t)(object_px_y(player) - 0x10u));
}

/* @routine 07DD:696 PlaceRightWalkingLeft07DD: at X $0110 with X speed $FEC0, then Y from the player's. */
static void place_right_walking_left(Object *o)
{
    object_set_px_x(o, 0x0110);
    o->vx = (int16_t)0xFEC0;
    place_above_player(o);
}

/* @routine 07DD:619 ScrollShortOfRightEnd07DD: true when the camera is two screens or more short of the right end, or one short with its low byte under $E0. */
static bool scroll_short_of_right_end(void)
{
    uint8_t diff = (uint8_t)(scroll_limit_screen(g.scroll_x_max) - g.x_hi_screen[0]);

    if (diff >= 2)
        return true;
    if (diff == 0)
        return false;
    return scroll_px_in_screen(g.scroll_x[0]) < 0xE0;
}

/*
 * @routine 07DD:633 EnterBySideOrFloat07DD
 * WHAT IT DOES: With an argument: placed off the right, then hidden at a random height ($48 to $96) with loop flags $20. Without:
 * placed at the right or the left of the screen by the player's side.
 * WAITS: no.
 */
static void enter_by_side_or_float(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *player = &g.objects[PLAYER_SLOT];
    uint8_t base, offset;

    (void)object_load_record(slot);
    if (o->start_arg != 0) {
        place_right_walking_left(o);
        o->hitbox_on = 0;
        o->sprite_flip = 0x80;
        base = (uint8_t)((next_random(&g.random) & 0x3Fu) + 0x48u);
        offset = (uint8_t)(next_random(&g.random) & 0x0Fu);
        object_set_px_y(o, (uint8_t)(offset + base));    /* screen 0, at the height chosen */
        o->loop_flags = 0x20;
        o->hit_reaction = 0;
        return;
    }
    if (object_px_x_in_screen(player) < 0x40) {
        place_right_walking_left(o);
        return;
    }
    if (object_px_x_in_screen(player) < 0xC0 && scroll_short_of_right_end() && player->facing_left == 0) {
        place_right_walking_left(o);
        return;
    }
    o->facing_left = 0x01;
    object_set_px_x(o, 0xFFF0);
    o->vx = 0x0140;
    place_above_player(o);
}

/*
 * @routine 07DD:6BC BobOnCosine07DD
 * WHAT IT DOES: Y speed from the cosine of ENTER_ANGLE, magnitude 1.0; moves, and advances the angle by 2.
 * WAITS: no.
 */
static void bob_on_cosine(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->vy = scale_by_cosine(ENTER_ANGLE(o), 0x0100);
    object_apply_velocity(slot);
    ENTER_ANGLE(o) = (uint8_t)(ENTER_ANGLE(o) + 2u);
}

/*
 * @routine 07DD:5EB StepThenByState07DDC5EB
 * @routine 07DD:604 StepList07DDC610
 * WHAT IT DOES: Steps its list ($C610) and goes to the state's handler: 0 enters (by the side or floating), 1 bobs on the cosine
 * (the table has no more).
 * WAITS: no.
 */
void stage4_kind_31(unsigned slot)
{
    (void)object_play_list(slot, stage4_step_list());
    switch (g.objects[slot].state) {
    case 0: enter_by_side_or_float(slot); break;
    case 1: bob_on_cosine(slot); break;
    /* The original's table has 2 entries (0 to 1), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4_kind_31: state %u is past its table of 2 entries\n", (unsigned)(g.objects[slot].state));
        exit(1);
    }
}

/* ---- kind $33: the rider and its chain ---- */

/*
 * @routine 07DD:7FF BobSlowlyOnCosine07DD
 * WHAT IT DOES: Y speed from the cosine of RIDER_ANGLE at $20, moves down it and advances the angle by 2; each turn resets Y to $CE.
 * WAITS: no.
 */
static void bob_slowly_on_cosine(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned angle = RIDER_ANGLE(o);

    o->vy = scale_by_cosine(RIDER_ANGLE(o), 0x0020);
    object_apply_velocity_y(slot);
    RIDER_ANGLE(o) = (uint8_t)(angle + 2u);
    if (angle + 2u <= 0xFFu)
        return;
    object_set_px_y_in_screen(o, 0xCE);
}

/*
 * @routine 07DD:702 BreakChainOnHit07DD
 * WHAT IT DOES: A hit outside state 4: the next slot becomes kind $9C, the six after it lose their hit boxes and pace bits and take
 * attack powers from the table; this one goes to state 4 without a hit box or picture.
 * WAITS: no.
 */
static void break_chain_on_hit(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((o->hit_status & 0x80u) == 0 || o->state == 0x04)
        return;
    g.objects[slot + 1u].kind = 0x9C;
    g.objects[slot + 1u].state = 0;
    for (unsigned i = 0; i < 6; i++) {
        Object *link = &g.objects[slot + 2u + i];

        HIT_KIND(link) = stage4_chain_power((uint8_t)i);
        link->hitbox_on = 0;
        link->pace = (uint8_t)(link->pace & 0x87);
    }
    o->hitbox_on = 0;
    o->frame = 0;
    o->state = 0x04;
}

/*
 * @routine 07DD:746 LoadWithRider07DD
 * WHAT IT DOES: Loads the record with a wait of $60 and starts a kind $34 object in the next slot; argument bit 7 goes to state 5, and
 * $FF to substate 2.
 * WAITS: no.
 */
static void load_with_rider(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_load_record(slot);
    RIDER_WAIT(o) = 0x60;
    object_clear(slot + 1u);
    object_start_at_place(0x34, slot, slot + 1u);
    if ((o->start_arg & 0x80u) == 0)
        return;
    o->state = 0x05;
    if (o->start_arg != 0xFF)
        return;
    o->substate = 0x02;
}

/*
 * @routine 07DE:03D FollowCarrier07DE
 * WHAT IT DOES: With an argument under $80, on the first screen: takes the place of the object it names and moves down 4.
 * WAITS: no.
 */
static void follow_carrier(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->start_arg & 0x80u)
        return;
    if ((object_px_x(o) | object_px_y(o)) >= 0x100)
        return;
    object_copy_place(o->start_arg, slot);
    object_set_vy_whole(o, 4);      /* the fraction stays: live (gravity's from the bounces, and bob_slowly_on_cosine's product in the frame before) */
    object_apply_velocity_y(slot);
}

/*
 * @routine 07DE:029 AdvanceWhenRiderHit07DE
 * WHAT IT DOES: On the first screen follows its rider; once the object its argument names is hit, goes on.
 * WAITS: no.
 */
static void advance_when_rider_hit(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_px_x(o) >= 0x100)
        return;
    follow_carrier(slot);
    if (g.objects[o->start_arg].hit_taken == 0)
        return;
    o->state++;
}

/*
 * @routine 07DE:059 RaiseSixSegments07DE
 * WHAT IT DOES: Follows its rider (argument $FF bobs first) and steps its list. At its end: next state with a wait of $F0, a hit box
 * and 3 health, and six kind $35 segments two slots on, with their numbers, waits $03 up by 8 and parent.
 * WAITS: no.
 */
static void raise_six_segments(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t wait = 0x03, number = 0;

    follow_carrier(slot);
    if (o->start_arg == 0xFF)
        bob_slowly_on_cosine(slot);
    if (object_play_list(slot, stage4_raise_list()) != FRAME_LIST_ENDED)
        return;
    restart_animation(o);
    o->state++;
    RIDER_ANGLE(o) = 0xF0;
    o->hitbox_on = 0x02;
    o->health = 0x03;
    for (unsigned segment = slot + 2u; segment < slot + 8u; segment++) {
        object_clear(segment);
        object_start_at_place(0x35, slot, segment);
        SEGMENT_PARENT(&g.objects[segment]) = (uint8_t)slot;
        SEGMENT_DELAY(&g.objects[segment]) = wait;
        wait = (uint8_t)(wait + 0x08u);
        SEGMENT_NUMBER(&g.objects[segment]) = number++;
    }
}

/*
 * @routine 07DE:0C9 HomingOnPlayer07DE
 * WHAT IT DOES: Steps its list, turns its angle toward the player 32 dots up by one, and moves at a speed that pulses on the
 * cosine of its fall counter ($0140 plus).
 * WAITS: no.
 */
static void homing_on_player(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *player = &g.objects[PLAYER_SLOT];
    AngleVelocity velocity;
    uint8_t aim;
    uint16_t speed;

    (void)object_play_list(slot, stage4_homing_list());
    aim = angle_between_offset(object_px_x(o), object_px_y(o), object_px_x(player), object_px_y(player), 0x0000, -0x20);
    RIDER_ANGLE(o) = turn_angle_toward(RIDER_ANGLE(o), aim, 0x01);
    speed = (uint16_t)(scale_by_cosine(RIDER_PULSE(o), 0x00C0) + 0x0140u);     /* $0140 and the pulse */
    RIDER_PULSE(o) = (uint8_t)(RIDER_PULSE(o) + 2u);
    velocity = velocity_from_angle(RIDER_ANGLE(o), speed);
    o->vx = (int16_t)velocity.x;
    o->vy = (int16_t)velocity.y;
    object_apply_velocity(slot);
}

/*
 * @routine 07DD:788 StopAtPlaceOfRider07DD
 * WHAT IT DOES: On the first screen, once left of the X the table gives for an argument, slows to $0020 and goes on. The original
 * reads the argument of the object its Y register names, which the substate table's dispatch leaves as the substate doubled.
 * WAITS: no.
 */
static void stop_at_place_of_rider(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t arg;

    if (object_px_x(o) >= 0x100)
        return;
    /* only substate 0 calls this, and the original's Y register, which its dispatch leaves as the substate doubled, is then 0: it
       reads the start argument of slot 0 (Richter's object) */
    arg = (uint8_t)(g.objects[PLAYER_SLOT].start_arg & 0x7Fu);
    if (object_px_x(o) >= stage4_rider_place(arg))
        return;
    o->vx = 0x0020;
    o->substate++;
}

/*
 * @routine 07DD:7AD BounceToRest07DD
 * WHAT IT DOES: Falls; landing at Y $B8 on the first screen, bounces up to three times by the table, then goes to state 2.
 * WAITS: no.
 */
static void bounce_to_rest(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t speed;

    object_apply_gravity(slot);
    object_apply_velocity(slot);
    if (object_px_y(o) >= 0x100 || object_px_y_in_screen(o) < 0xB8)
        return;
    object_set_px_y(o, 0xB8);           /* on the first screen (tested above): the whole pixel; the fraction is gravity's (live) */
    if (RIDER_BOUNCES(o) >= 0x03) {
        o->state = 0x02;                        /* @routine 07DD:7DD StartState2_07DD */
        return;
    }
    speed = stage4_bounce_speed(RIDER_BOUNCES(o));
    o->vy = (int16_t)speed;
    RIDER_BOUNCES(o)++;
}

/*
 * @routine 07DD:7EB DriftAwayWhenFar07DD
 * WHAT IT DOES: Within $30 of the player, state 2; else drifts left at $FFC0 and bobs slowly.
 * WAITS: no.
 */
static void drift_away_when_far(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_distance_x(slot).distance < 0x30) {
        o->state = 0x02;
        return;
    }
    o->vx = (int16_t)0xFFC0;
    object_apply_velocity_x(slot);
    bob_slowly_on_cosine(slot);
}

/*
 * @routine 07DD:770 BySubstate07DDC770
 * WHAT IT DOES: Goes to the substate's handler: 0 stops at the rider's place, 1 bounces to rest, 2 drifts away when far (the table
 * has no more).
 * WAITS: no.
 */
static void by_substate(unsigned slot)
{
    switch (g.objects[slot].substate) {
    case 0: stop_at_place_of_rider(slot); break;
    case 1: bounce_to_rest(slot); break;
    case 2: drift_away_when_far(slot); break;
    /* The original's table has 3 entries (0 to 2), each named by a case above; a substate past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: by_substate: substate %u is past its table of 3 entries\n", (unsigned)(g.objects[slot].substate));
        exit(1);
    }
}

/*
 * @routine 07DD:6E1 HitThenByState07DDC6E1
 * WHAT IT DOES: Breaks the chain on a hit and goes to the state's handler: 0 loads with its rider, 1 waits for the rider's hit, 2
 * raises six segments, 3 homes on the player, 4 counts out and clears (@routine 07DE:12B CountThenClear07DE), 5 by substate (the
 * table has no more).
 * WAITS: no.
 */
void stage4_kind_33(unsigned slot)
{
    Object *o = &g.objects[slot];

    break_chain_on_hit(slot);
    switch (o->state) {
    case 0: load_with_rider(slot); break;
    case 1: advance_when_rider_hit(slot); break;
    case 2: raise_six_segments(slot); break;
    case 3: homing_on_player(slot); break;
    case 4:
        if (--RIDER_WAIT(o) == 0)
            object_clear(slot);
        break;
    case 5: by_substate(slot); break;
    /* The original's table has 6 entries (0 to 5), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4_kind_33: state %u is past its table of 6 entries\n", (unsigned)(o->state));
        exit(1);
    }
}
