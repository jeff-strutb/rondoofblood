/*
 * stage11_flyer.c: stage 11's flyer (kind $25: it starts at a random place off the screen, swoops on a cosine, weaves, dives, lands,
 * walks, hops and spits kind $27, throws itself up and falls flashing when hit). The objects' overlay at sector 1179, its check at
 * $B99B ($BA19 to $BE09 its states). Written from the reference's typed C (src/rondo/object: checked_jump_b.c, stage0b_objects_c.c,
 * calls_b34.c, calls_b19.c, calls_b31.c, calls_b3.c, calls_b8.c). Stage 9's swooper (kind $3D) is a twin in
 * spirit only: this one is another object with its own states.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage11_more_tables.h"
#include "math/math.h"
#include "object/stage11.h"
#include "object/stage11_more.h"

/* The flyer's own state, at the original's places (work_d to work_k). */
typedef OBJECT_OWN_VIEW {
    uint8_t unused_0;                   /* place 0 (work_d): not used by this kind */
    uint8_t walk;                       /* place 1 (work_e): frames it turns for, then walks for */
    uint16_t timer;                     /* places 2 and 3 (work_f, work_g): frames it walks and hops in state 5 before it is thrown up (state 8) */
    uint8_t fade;                       /* place 4 (work_h): the frames its colour fades after its dive */
    uint8_t phase;                      /* place 5 (work_i): the angle of its weave on Y */
    uint8_t angle;                      /* place 6 (work_j): the angle of its sweep on X */
    uint8_t bounces;                    /* place 7 (work_k): the bounces it has made */
    uint8_t weave;                      /* frames it weaves for before it may dive: the original kept it in place 3 (work_g), where the timer takes
                                           over at the dive; the two never live at once (the timer is read in state 5 only), so each is its own field */
} Stage11Flyer;
OBJECT_OWN_FITS(Stage11Flyer);

enum FlyerState { FLYER_START, FLYER_SWOOP, FLYER_WEAVE, FLYER_LAND, FLYER_TURN, FLYER_WALK, FLYER_SPIT, FLYER_BOUNCE, FLYER_THROW, FLYER_FALL };

#define ATTR_FLASH_START 0x8Fu
#define ATTR_FADE_BASE 0x8Cu
#define ATTR_FLASH_FALL 0x8Bu
#define SPECIAL_SLOT 0x54u              /* the object in slot $54: while its frame is 4 the flyer does not move */
#define SPECIAL_FRAME 0x04u
#define SWEEP_SPEED 0x00A0u             /* the X speed (8.8) its sweep's cosine scales */
#define WEAVE_SPEED 0x0080u             /* the Y speed its weave's sine scales */
#define SWOOP_LOW_END 0xE0u             /* it goes on to weave when its Y is above this */
#define DIVE_FROM 0x38u                 /* it dives when the player is this far or more away along X */
#define DIVE_SOUND 0xE3u
#define DIVE_VY (-0x0980)
#define DIVE_FADE 0x40u
#define START_VY (-0x00C0)
#define LAND_HEIGHT 0x08u
#define LAND_ROW 0xD0u
#define LAND_SOUND 0x23u
#define TURN_WAIT 0x20u
#define WALK_WAIT 0x40u
#define TURN_HEIGHT 0x08u
#define HOP_HEIGHT 0x0Au
#define SLIDE_HEIGHT 0x0Au
#define SPIT_KIND 0x27u
#define SPIT_FIRST_SLOT 0x30u
#define SPIT_END_SLOT 0x40u
#define KNOCK_VY (-0x0102)
#define KNOCK_SPRITE_SET 0x03u
#define HIT_DEAD 0x80u
#define THROW_VY (-0x0400)
#define LEAP_VY (-0x0200)
#define SLIDE_END_VY (-0x0300)
#define FALLING_FRAME 0x1Bu
#define CLEAR_FAR_RIGHT 0x40u           /* when it stops off the screen: to the right from this X low byte on... */
#define CLEAR_FAR_LEFT 0xC0u            /* ...or to the left below this one, it is gone */
#define TERRAIN_REQUEST (PROBE_FLOOR | PROBE_WALL | PROBE_FLOOR_PUSH | PROBE_WALL_PUSH)

/* A state the routine has no handler for stops the run with a message. */
static void stop_unhandled(const char *routine, const char *what, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: %s: %s %u has no handler (the table has entries up to %u)\n", routine, what, value, limit);
    exit(1);
}

static Stage11Flyer *flyer_of(Object *o)
{
    return OBJECT_OWN(Stage11Flyer, o);
}

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/*
 * @routine 117C:1C7 SixteenBitTimerToState8
 * WHAT IT DOES: In state 5 counts its timer down by one a frame; at zero it enters state 8.
 * WAITS: no.
 */
static void timer_to_state_8(Object *o)
{
    Stage11Flyer *f = flyer_of(o);

    if (o->state != FLYER_WALK)
        return;
    f->timer = (uint16_t)(f->timer - 1u);
    if (f->timer == 0)
        o->state = FLYER_THROW;
}

/*
 * @routine 117C:1EA KnockedUpWhenHit
 * WHAT IT DOES: In a state below 9, with bit 7 of its hit status set, it stops its hit box and its animation, takes sprite set 3,
 * frame 0 and a Y speed of -$0102 and enters state 9.
 * WAITS: no.
 */
static void knocked_up_when_hit(Object *o)
{
    if ((o->hit_status & HIT_DEAD) == 0 || o->state >= FLYER_FALL)
        return;
    o->hitbox_on = 0;
    restart_animation(o);
    o->sprite_set = KNOCK_SPRITE_SET;
    o->frame = 0;
    o->vy = KNOCK_VY;
    o->state = FLYER_FALL;
}

/*
 * @routine 117C:3D8 LandOnRowThenDebris117C
 * WHAT IT DOES: When its Y low byte lies in the row $D0 to $DF: sound $23 and a debris burst (timer 0) at its place.
 * WAITS: no.
 */
void stage11_land_on_row_then_debris(unsigned slot)
{
    if ((object_px_y_in_screen(&g.objects[slot]) & 0xF0u) != LAND_ROW)
        return;
    sound_play(LAND_SOUND);
    start_debris_burst(slot, 0);
}

/*
 * @routine 117C:251 PlaceAtRandomOnEdge
 * WHAT IT DOES: Puts the object at a random place of the table at $BA8A: the row of eight words by the way the scroll moves (left,
 * still or right), the word by three random bits; its Y is a byte of the four at $BABA by two more, its Y screen 0.
 * WAITS: no.
 */
static void place_at_random_on_edge(Object *o)
{
    unsigned row = 1u;                  /* the scroll still (the original's row at byte $10) */

    if (g.speed_x[0] != 0)
        row = g.speed_x[0] < 0 ? 0u : 2u;
    object_set_px_x(o, stage11_flyer_edge_x(row, next_random(&g.random) & 7u));
    object_set_px_y(o, stage11_flyer_edge_y(next_random(&g.random) & 3u));
}

/*
 * @routine 117C:219 StartFlyerAtRandom
 * WHAT IT DOES: State 0. Its record, the colour $8F, a random place (PlaceAtRandomOnEdge), a random angle for its sweep and a weaving
 * count of the four at $BA49 by two random bits, facing the player, and a Y speed of -$00C0.
 * WAITS: no.
 */
static void start_at_random(unsigned slot, Object *o)
{
    Stage11Flyer *f = flyer_of(o);

    (void)object_load_record(slot);
    o->sprite_attr = ATTR_FLASH_START;
    place_at_random_on_edge(o);
    f->angle = next_random(&g.random);
    f->weave = stage11_flyer_wait(next_random(&g.random));
    o->facing_left = object_left_of_player(slot);
    o->vy = START_VY;
}

/* The X speed its sweep's angle gives (the original's cosine of the angle, scaled by $00A0). */
static int16_t sweep_speed(uint8_t angle)
{
    return scale_by_cosine(angle, SWEEP_SPEED);
}

/*
 * @routine 117C:2BE SwoopOnCosineC
 * WHAT IT DOES: State 1. Unless the object in slot $54 shows frame 4: its X speed is $00A0 scaled by the cosine of its angle and it
 * moves along X, the angle turns on by 1, it moves by its speeds, and when it is on the first screen down and above Y $E0 it goes on
 * to state 2.
 * WAITS: no.
 */
static void swoop_on_cosine(unsigned slot, Object *o)
{
    Stage11Flyer *f = flyer_of(o);

    if (g.objects[SPECIAL_SLOT].frame == SPECIAL_FRAME)
        return;
    o->vx = sweep_speed(f->angle);
    object_apply_velocity_x(slot);
    f->angle++;
    object_apply_velocity(slot);
    if (object_y_screen(o) != 0 || object_px_y_in_screen(o) >= SWOOP_LOW_END)
        return;
    o->state++;
}

/*
 * @routine 117C:2F6 WeaveThenDive117C
 * WHAT IT DOES: State 2. It steps the list at $BB83; its Y speed is $0080 scaled by the sine of its weave angle and it moves along Y;
 * its X speed is $00A0 scaled by the cosine of its sweep angle and it moves along X; both angles turn on by 1 and its weaving count
 * goes down. With the count left and the player $38 or more away along X it dives: Y speed -$0980, fade $40, a wait (16 bits) from
 * the pairs at $BB73 by a random byte (bits 1 to 3), sound $E3, state 3.
 * WAITS: no.
 */
static void weave_then_dive(unsigned slot, Object *o)
{
    Stage11Flyer *f = flyer_of(o);
    unsigned pick;

    (void)object_play_list(slot, stage11_flyer_weave_list());
    o->vy = scale_by_sine(f->phase, WEAVE_SPEED);
    object_apply_velocity_y(slot);
    o->vx = sweep_speed(f->angle);
    object_apply_velocity_x(slot);
    f->phase++;
    f->angle++;
    f->weave--;
    if (f->weave == 0)
        return;
    if (object_distance_x(slot).distance < DIVE_FROM)
        return;
    o->vy = DIVE_VY;
    f->fade = DIVE_FADE;
    pick = (next_random(&g.random) & 0x0Eu) >> 1;
    f->timer = stage11_flyer_weave_wait(pick);
    sound_play(DIVE_SOUND);
    o->state++;
}

/*
 * @routine 117C:3B1 FrameOneBWhenFallingElseAnimate
 * WHAT IT DOES: A flyer that is not rising (its Y speed not negative) takes frame $1B; one that is rising steps the list at $BBC7.
 * WAITS: no.
 */
static void frame_by_fall(unsigned slot, Object *o)
{
    if (o->vy >= 0) {
        o->frame = FALLING_FRAME;
        return;
    }
    (void)object_play_list(slot, stage11_flyer_rise_list());
}

/*
 * @routine 117C:38C LandAnimateByRise117C
 * WHAT IT DOES: State 3. While its fade lasts its colour is $8C plus a sixteenth of it and the fade counts down; it lands on the row
 * $D0 to $DF with sound and debris (LandOnRowThenDebris117C), then falls and stops dead on the floor (probe height 8): landed, its
 * substate is cleared and it enters state 4; whether it landed or not it goes on to FrameOneBWhenFallingElseAnimate.
 * WAITS: no.
 */
static void land_animate_by_rise(unsigned slot, Object *o)
{
    Stage11Flyer *f = flyer_of(o);

    if (f->fade != 0) {
        o->sprite_attr = (uint8_t)((f->fade >> 4) + ATTR_FADE_BASE);
        f->fade--;
    }
    stage11_land_on_row_then_debris(slot);
    if ((object_stop_on_landing(slot, LAND_HEIGHT, true, false) & PROBE_FLOOR) != 0) {
        o->substate = 0;
        o->state++;
    }
    frame_by_fall(slot, o);
}

/*
 * @routine 117C:450 ToState3WhenOffFloor117C
 * WHAT IT DOES: Probes the terrain with height 8 (floor and walls, lifted out and pushed out); with no floor under it, its speeds are
 * stopped dead and it enters state 3.
 * WAITS: no.
 */
static void to_state_3_when_off_floor(unsigned slot, Object *o)
{
    if ((object_probe_terrain(TERRAIN_REQUEST, slot, TURN_HEIGHT, PROBE_LOOK_PLAIN) & PROBE_FLOOR) != 0)
        return;
    o->vx = 0;
    o->vy = 0;
    o->state = FLYER_LAND;
}

/*
 * @routine 117C:3EB StopOffscreenThenTurn117C
 * WHAT IT DOES: State 4. Its first step: it stops its animation and its X speed, its wait is $20 and it goes on to substate 1; gone if
 * it stops far off the screen (X screen 1 or more and X low byte $40 or more, or X screen negative and X low byte below $C0). After
 * that it steps the list at $BC47 and counts its wait down; at zero it faces the player, its wait is $40 and it enters state 5. Then
 * (ToState3WhenOffFloor117C).
 * WAITS: no.
 */
static void stop_offscreen_then_turn(unsigned slot, Object *o)
{
    Stage11Flyer *f = flyer_of(o);

    if (o->substate == 0) {
        uint16_t x = object_px_x(o);

        restart_animation(o);
        o->vx = 0;
        f->walk = TURN_WAIT;
        o->substate++;
        if (x < 0x0100u)                /* on its X screen 0 */
            return;
        if ((int16_t)x < 0) {           /* on a screen before it */
            if (object_px_x_in_screen(o) < CLEAR_FAR_LEFT)
                object_clear(slot);
            return;
        }
        if (object_px_x_in_screen(o) >= CLEAR_FAR_RIGHT)
            object_clear(slot);
        return;
    }
    (void)object_play_list(slot, stage11_flyer_walk_list());
    if (--f->walk == 0) {
        o->facing_left = object_left_of_player(slot);
        f->walk = WALK_WAIT;
        o->state++;
        o->substate = 0;
    }
    to_state_3_when_off_floor(slot, o);
}

/* The X speed the table at $BD0F gives by its facing (SetXSpeedFromFacing, $BCED). */
static void set_x_speed_from_facing(Object *o)
{
    o->vx = stage11_flyer_facing_speed(o->facing_left);
}

enum FlyerChoice { CHOICE_SPIT, CHOICE_TURN };

/*
 * @routine 117C:49A PickNextMoveByRandom117C
 * @routine 117C:4ED SetXSpeedFromFacing
 * WHAT IT DOES: It faces the player and stops along X, then picks from the table at $BCFF by the high nibble of a random byte: 0
 * enters state 6; 1 enters state 4, substate 0; anything else (the table holds 2, four times) hops: Y speed -$0200, hit box $16 by 8,
 * frame $16, no bounces, state 7, substate 0, and the X speed the table at $BD0F gives by its facing.
 * WAITS: no.
 */
static void pick_next_move(unsigned slot, Object *o)
{
    Stage11Flyer *f = flyer_of(o);
    unsigned choice;

    o->facing_left = object_left_of_player(slot);
    o->vx = 0;
    choice = stage11_flyer_choice(next_random(&g.random) >> 4);
    if (choice == CHOICE_SPIT) {
        o->state = FLYER_SPIT;
        return;
    }
    if (choice == CHOICE_TURN) {
        o->state = FLYER_TURN;
        o->substate = 0;
        return;
    }
    o->vy = LEAP_VY;
    o->hitbox_half_w = 0x16;
    o->hitbox_half_h = 0x08;
    o->frame = 0x16;
    f->bounces = 0;
    o->state = FLYER_BOUNCE;
    o->substate = 0;
    set_x_speed_from_facing(o);
}

/*
 * @routine 117C:46F StepAlongXUntilWorkE117C
 * @routine 117C:46E NoOpStateA
 * WHAT IT DOES: State 5. It steps the list at $BC47 and counts its walk down; at zero it picks its next move (PickNextMoveByRandom117C);
 * otherwise its X speed is the word the table at $BC96 gives by its facing and it moves along X, then ToState3WhenOffFloor117C.
 * WAITS: no.
 */
static void step_along_x_until_walk_ends(unsigned slot, Object *o)
{
    Stage11Flyer *f = flyer_of(o);

    (void)object_play_list(slot, stage11_flyer_walk_list());
    if (--f->walk == 0) {
        pick_next_move(slot, o);
        return;
    }
    o->vx = stage11_flyer_walk_speed(o->facing_left);
    object_apply_velocity_x(slot);
    to_state_3_when_off_floor(slot, o);
}

/*
 * @routine 117C:513 ListSpitState4_117C
 * WHAT IT DOES: State 6. It steps the list at $BD3B; at the list's end it spits a kind $27 object at its place (in a free slot from $30,
 * facing as it does) and enters state 4, substate 0. Then ToState3WhenOffFloor117C.
 * WAITS: no.
 */
static void list_spit_state_4(unsigned slot, Object *o)
{
    if (object_play_list(slot, stage11_flyer_spit_list()) == FRAME_LIST_ENDED) {
        int spit = object_find_free(SPIT_FIRST_SLOT, SPIT_END_SLOT);

        if (spit >= 0) {
            object_start_at_place(SPIT_KIND, slot, (unsigned)spit);
            g.objects[spit].facing_left = o->facing_left;
        }
        o->state = FLYER_TURN;
        o->substate = 0;
    }
    to_state_3_when_off_floor(slot, o);
}

/*
 * @routine 117C:57B SlowSlideThenState3_117C
 * WHAT IT DOES: Adds the step the table at $BDDD gives by its facing to its X speed; while the speed is not 0 it moves and lands (probe
 * height $0A): off the floor, it is stopped dead in state 3, substate 0; on the floor it goes on sliding. At speed 0, or against a wall,
 * it restarts its animation, stops along X, gets Y speed -3, hit box half sizes $0C by $10 and state 3.
 * WAITS: no.
 */
static void slow_slide_then_state_3(unsigned slot, Object *o)
{
    o->vx = (int16_t)(o->vx + stage11_flyer_slide_step(o->facing_left));
    if (o->vx != 0) {
        unsigned hits = object_move_and_land(slot, SLIDE_HEIGHT);

        if ((hits & PROBE_WALL) == 0) {
            if ((hits & PROBE_FLOOR) == 0) {
                o->vx = 0;
                o->vy = 0;
                o->state = FLYER_LAND;
                o->substate = 0;
            }
            return;
        }
    }
    restart_animation(o);
    o->vx = 0;
    o->vy = SLIDE_END_VY;
    o->hitbox_half_w = 0x0C;
    o->hitbox_half_h = 0x10;
    o->state = FLYER_LAND;
}

/*
 * @routine 117C:548 BounceTwiceOnLanding117C
 * WHAT IT DOES: State 7. In substate 0 it falls and stops dead on landing (probe height $0A); landed, its X speed is set by its facing
 * and, for its first two landings, its Y speed is the word the table at $BD77 gives by the bounces so far (which count on); after
 * that its substate goes on. In any other substate it slides (SlowSlideThenState3_117C).
 * WAITS: no.
 */
static void bounce_twice_on_landing(unsigned slot, Object *o)
{
    Stage11Flyer *f = flyer_of(o);

    if (o->substate != 0) {
        slow_slide_then_state_3(slot, o);
        return;
    }
    if ((object_stop_on_landing(slot, HOP_HEIGHT, true, false) & PROBE_FLOOR) == 0)
        return;
    set_x_speed_from_facing(o);
    if (f->bounces >= 2) {
        o->substate++;
        return;
    }
    o->vy = stage11_flyer_bounce_speed(f->bounces);
    f->bounces++;
}

/*
 * @routine 117C:5E1 ThrowThenLandRow117C
 * WHAT IT DOES: State 8. Its first step throws it up (Y speed -$0400). After that, on the row $D0 to $DF it lands with sound and debris
 * (LandOnRowThenDebris117C); it falls under gravity with no limit, moves, and takes its frame by its fall (FrameOneBWhenFallingElseAnimate).
 * WAITS: no.
 */
static void throw_then_land_row(unsigned slot, Object *o)
{
    if (o->substate == 0) {
        o->vy = THROW_VY;
        o->substate++;
        return;
    }
    if ((object_px_y_in_screen(o) & 0xF0u) == LAND_ROW)
        stage11_land_on_row_then_debris(slot);
    object_apply_gravity_unlimited(slot);
    object_apply_velocity(slot);
    frame_by_fall(slot, o);
}

/*
 * @routine 117C:609 FlashFallAnimateThenRemove
 * WHAT IT DOES: Its colour is $8B; it moves along Y and steps the list at $BE22; when the list has ended the object is gone.
 * WAITS: no.
 */
void stage11_flash_fall_then_remove(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->sprite_attr = ATTR_FLASH_FALL;
    object_apply_velocity_y(slot);
    if (object_play_list(slot, stage11_flyer_fall_list()) == FRAME_LIST_ENDED)
        object_clear(slot);
}

/*
 * @routine 117C:19B CheckedJump117C19B (the table at $B9B3: states 0 to 9)
 * WHAT IT DOES: Kind $25. Runs its timer's check (SixteenBitTimerToState8) and its hit check (KnockedUpWhenHit), then the handler of its
 * state: 0 starts at random, 1 swoops on a cosine, 2 weaves then dives, 3 lands animating by its rise, 4 stops off screen then turns,
 * 5 walks until its count ends, 6 spits, 7 bounces twice on landing, 8 is thrown then lands on the row, 9 flashes, falls and is removed.
 * WAITS: no.
 */
void stage11_kind_25(unsigned slot)
{
    Object *o = &g.objects[slot];

    timer_to_state_8(o);
    knocked_up_when_hit(o);
    switch (o->state) {
    case FLYER_START: start_at_random(slot, o); break;
    case FLYER_SWOOP: swoop_on_cosine(slot, o); break;
    case FLYER_WEAVE: weave_then_dive(slot, o); break;
    case FLYER_LAND: land_animate_by_rise(slot, o); break;
    case FLYER_TURN: stop_offscreen_then_turn(slot, o); break;
    case FLYER_WALK: step_along_x_until_walk_ends(slot, o); break;
    case FLYER_SPIT: list_spit_state_4(slot, o); break;
    case FLYER_BOUNCE: bounce_twice_on_landing(slot, o); break;
    case FLYER_THROW: throw_then_land_row(slot, o); break;
    case FLYER_FALL: stage11_flash_fall_then_remove(slot); break;
    default:
        /* CheckedJump117C19B's table at $B9B3 on the disc (sector $1179): ten words ($BA19 .. $BE09), then the check's code */
        stop_unhandled("stage11_kind_25", "state", o->state, FLYER_FALL);
    }
}
